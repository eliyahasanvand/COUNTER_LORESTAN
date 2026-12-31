#include "CLAIController.h"
#include "CLCharacter.h"
#include "CLHealthComponent.h"
#include "CLWeaponComponent.h"
#include "CLGameMode.h"
#include "CLGameState.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

ACLAIController::ACLAIController()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ACLAIController::Configure(ECLDifficulty InDifficulty, const TArray<FVector>& InWaypoints, const TArray<FVector>& InCoverPoints)
{
    Difficulty = InDifficulty;
    Waypoints = InWaypoints;
    CoverPoints = InCoverPoints;
    switch (Difficulty)
    {
    case ECLDifficulty::Easy:    AimError = 5.5f; ReactionTimer = 0.65f; break;
    case ECLDifficulty::Normal:  AimError = 3.2f; ReactionTimer = 0.38f; break;
    case ECLDifficulty::Hard:    AimError = 1.6f; ReactionTimer = 0.22f; break;
    case ECLDifficulty::Veteran: AimError = 0.8f; ReactionTimer = 0.12f; break;
    }
}

void ACLAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    CurrentWaypoint = FMath::RandRange(0, FMath::Max(0, Waypoints.Num() - 1));
}

AActor* ACLAIController::FindBestTarget() const
{
    const ACLCharacter* Self = Cast<ACLCharacter>(GetPawn());
    if (!Self) return nullptr;

    const float MaxRange = (Difficulty == ECLDifficulty::Veteran) ? 9000.f : 6500.f;
    AActor* Best = nullptr;
    float BestScore = -FLT_MAX;
    for (TActorIterator<ACLCharacter> It(GetWorld()); It; ++It)
    {
        ACLCharacter* Other = *It;
        if (!Other || Other == Self || !Other->GetHealthComponent()->IsAlive()) continue;
        if (Other->GetTeam() == Self->GetTeam() && Self->GetTeam() != ECLTeam::None) continue;
        const float Dist = FVector::Distance(Self->GetActorLocation(), Other->GetActorLocation());
        if (Dist > MaxRange || !HasLineOfSight(Other)) continue;
        const float Score = MaxRange - Dist + (Other->IsSprinting() ? 250.f : 0.f);
        if (Score > BestScore) { BestScore = Score; Best = Other; }
    }
    return Best;
}

bool ACLAIController::HasLineOfSight(AActor* Target) const
{
    if (!Target || !GetPawn()) return false;
    const FVector From = GetPawn()->GetActorLocation() + FVector(0, 0, 64.f);
    const FVector To = Target->GetActorLocation() + FVector(0, 0, 40.f);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(CLAISight), true, GetPawn());
    return !GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params) || Hit.GetActor() == Target;
}

FVector ACLAIController::ChooseCover(const FVector& Threat) const
{
    if (!GetPawn() || CoverPoints.Num() == 0) return GetPawn()->GetActorLocation();
    FVector Best = CoverPoints[0];
    float BestScore = -FLT_MAX;
    for (const FVector& Point : CoverPoints)
    {
        const float ThreatDist = FVector::Distance(Point, Threat);
        const float SelfDist = FVector::Distance(Point, GetPawn()->GetActorLocation());
        if (ThreatDist < 450.f) continue;
        const float Score = ThreatDist - SelfDist * 0.45f + FMath::FRandRange(0, 220.f);
        if (Score > BestScore) { BestScore = Score; Best = Point; }
    }
    return Best;
}

void ACLAIController::Think()
{
    ACLCharacter* Self = Cast<ACLCharacter>(GetPawn());
    if (!Self || !Self->GetHealthComponent()->IsAlive()) return;

    AActor* Seen = FindBestTarget();
    CurrentTarget = Seen;

    if (Seen)
    {
        if (Self->GetHealthComponent()->GetHealth() < 45.f && CoverTimer <= 0.f)
        {
            State = EBotState::SeekCover;
            Goal = ChooseCover(Seen->GetActorLocation());
            CoverTimer = 4.5f;
        }
        else
        {
            State = EBotState::Engage;
        }
    }
    else if (CoverTimer > 0.f)
    {
        State = EBotState::SeekCover;
    }
    else
    {
        State = EBotState::Patrol;
        if (Waypoints.Num() > 0)
        {
            CurrentWaypoint = (CurrentWaypoint + 1) % Waypoints.Num();
            Goal = Waypoints[CurrentWaypoint];
        }
    }
}

void ACLAIController::SteerToward(const FVector& Target, float DeltaTime, bool bStrafe)
{
    ACLCharacter* Self = Cast<ACLCharacter>(GetPawn());
    if (!Self) return;
    const FVector Delta = Target - Self->GetActorLocation();
    const FVector Flat(Delta.X, Delta.Y, 0.f);
    if (Flat.SizeSquared() < 90.f * 90.f && !bStrafe) return;

    FVector Dir = Flat.GetSafeNormal();
    if (bStrafe)
    {
        StrafeTimer -= DeltaTime;
        if (StrafeTimer <= 0.f)
        {
            StrafeTimer = FMath::FRandRange(0.6f, 1.4f);
            StrafeDir = (FMath::RandBool() ? 1.f : -1.f) * FVector(-Dir.Y, Dir.X, 0.f);
        }
        Dir = StrafeDir;
    }
    Self->AddMovementInput(Dir, 1.f);

    // Face goal or active target smoothly.
    FRotator Desired = CurrentTarget.IsValid() && bStrafe
        ? (CurrentTarget->GetActorLocation() - Self->GetActorLocation()).Rotation()
        : Dir.Rotation();
    Desired.Pitch = 0.f;
    SetControlRotation(FMath::RInterpTo(GetControlRotation(), Desired, DeltaTime, 7.f));
}

void ACLAIController::EngageTarget(AActor* Target, float DeltaTime)
{
    ACLCharacter* Self = Cast<ACLCharacter>(GetPawn());
    if (!Self || !Target) return;

    const FVector Eye = Self->GetActorLocation() + FVector(0, 0, 74.f);
    const FVector AimPoint = Target->GetActorLocation() + FVector(0, 0, 50.f);
    const FRotator Desired = (AimPoint - Eye).Rotation();
    const float Jitter = AimError * ((Difficulty == ECLDifficulty::Veteran) ? 0.4f : 1.f);
    const FRotator AimWithError = Desired + FRotator(FMath::FRandRange(-Jitter, Jitter), FMath::FRandRange(-Jitter, Jitter), 0.f);
    SetControlRotation(FMath::RInterpTo(GetControlRotation(), AimWithError, DeltaTime, 9.f));

    const float Dist = FVector::Distance(Self->GetActorLocation(), Target->GetActorLocation());
    if (Dist > 1400.f) SteerToward(Target->GetActorLocation(), DeltaTime, false);
    else if (Dist < 420.f) SteerToward(Self->GetActorLocation() + (Self->GetActorLocation() - Target->GetActorLocation()), DeltaTime, false);
    else SteerToward(Target->GetActorLocation(), DeltaTime, true);

    FireCooldown -= DeltaTime;
    if (FireCooldown <= 0.f && HasLineOfSight(Target))
    {
        UCLWeaponComponent* W = Self->GetWeaponComponent();
        if (W && W->GetActiveWeapon())
        {
            const float RateScale = (Difficulty == ECLDifficulty::Easy) ? 2.2f :
                                    (Difficulty == ECLDifficulty::Normal) ? 1.5f :
                                    (Difficulty == ECLDifficulty::Hard) ? 1.15f : 0.95f;
            FireCooldown = (60.f / W->GetActiveWeapon()->GetStats().FireRate) * RateScale;
            SetControlRotation(AimWithError);
            W->TryFire();
        }
    }
}

void ACLAIController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    ACLCharacter* Self = Cast<ACLCharacter>(GetPawn());
    if (!Self || !Self->GetHealthComponent()->IsAlive()) return;
    if (const ACLGameState* GS = GetWorld()->GetGameState<ACLGameState>())
    {
        if (GS->Phase == ECLMatchPhase::MatchEnd) return;
    }

    ThinkTimer -= DeltaTime;
    if (ThinkTimer <= 0.f)
    {
        ThinkTimer = FMath::FRandRange(0.25f, 0.55f);
        Think();
    }
    CoverTimer = FMath::Max(0.f, CoverTimer - DeltaTime);
    ReactionTimer = FMath::Max(0.f, ReactionTimer - DeltaTime);

    if (State == EBotState::Engage && CurrentTarget.IsValid())
    {
        EngageTarget(CurrentTarget.Get(), DeltaTime);
    }
    else
    {
        SteerToward(Goal, DeltaTime, false);
    }
}
