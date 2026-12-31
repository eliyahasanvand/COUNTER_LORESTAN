#include "CLGameMode.h"
#include "CLGameState.h"
#include "CLPlayerState.h"
#include "CLCharacter.h"
#include "CLAICharacter.h"
#include "CLAIController.h"
#include "CLPlayerController.h"
#include "CLWeapon.h"
#include "CLGameInstance.h"
#include "CLMapCatalog.h"
#include "CLMapBuilder.h"
#include "CLHUD.h"
#include "CLAudioManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACLGameMode::ACLGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = ACLCharacter::StaticClass();
    PlayerControllerClass = ACLPlayerController::StaticClass();
    PlayerStateClass = ACLPlayerState::StaticClass();
    GameStateClass = ACLGameState::StaticClass();
    HUDClass = ACLHUD::StaticClass();
}

void ACLGameMode::BeginPlay()
{
    Super::BeginPlay();

    UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance());
    const ECLMapId MapId = GI ? GI->SelectedMap : ECLMapId::Khorramabad;
    const ECLGameMode Mode = GI ? GI->SelectedMode : ECLGameMode::TeamDeathmatch;
    MapDef = UCLMapCatalog::GetMap(MapId);

    ACLGameState* GS = GetGameState<ACLGameState>();
    if (GS)
    {
        GS->ActiveMode = Mode;
        GS->Phase = ECLMatchPhase::Warmup;
        GS->MatchTimeRemaining = MatchDuration;
        GS->TargetPoints = (Mode == ECLGameMode::TeamDeathmatch) ? 30 : 1;
        GS->CTPoints = 0;
        GS->TRPoints = 0;
        GS->bBombPlanted = false;
        GS->WinnerBanner.Empty();
    }

    // Ensure map geometry is present even when level was opened directly.
    bool bHasBuilder = false;
    for (TActorIterator<ACLMapBuilder> It(GetWorld()); It; ++It) { bHasBuilder = true; break; }
    if (!bHasBuilder)
    {
        GetWorld()->SpawnActor<ACLMapBuilder>(ACLMapBuilder::StaticClass(), FTransform::Identity);
    }

    SpawnBots();

    GetWorldTimerManager().SetTimerForNextTick([this]()
    {
        if (ACLGameState* S = GetGameState<ACLGameState>()) S->Phase = ECLMatchPhase::Live;
        if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
        {
            Audio->PlayRoundStart();
        }
    });
}

FTransform ACLGameMode::PickSpawnTransform(ECLTeam Team) const
{
    const TArray<FVector>& Points = (Team == ECLTeam::CT) ? MapDef.CTSpawns : MapDef.TRSpawns;
    if (Points.Num() == 0) return FTransform(FVector(0, 0, 150));
    const FVector Pos = Points[FMath::RandRange(0, Points.Num() - 1)];
    const FRotator Face = (FVector(0, 0, Pos.Z) - Pos).Rotation();
    return FTransform(FRotator(0, Face.Yaw, 0), Pos + FVector(0, 0, 95));
}

FVector ACLGameMode::PickSpawn(ECLTeam Team) const
{
    return PickSpawnTransform(Team).GetLocation();
}

AActor* ACLGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    // Spawn is handled directly by RestartPlayer using tactical spawn points.
    return Super::ChoosePlayerStart_Implementation(Player);
}

void ACLGameMode::RestartPlayer(AController* NewPlayer)
{
    if (!NewPlayer) return;
    ACLPlayerState* PS = NewPlayer->GetPlayerState<ACLPlayerState>();
    const ECLTeam Team = PS ? PS->Team : ECLTeam::CT;
    const FTransform Spawn = PickSpawnTransform(Team);

    if (APawn* Existing = NewPlayer->GetPawn())
    {
        Existing->SetActorLocationAndRotation(Spawn.GetLocation(), Spawn.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
        if (ACLCharacter* C = Cast<ACLCharacter>(Existing)) C->RespawnAt(Spawn.GetLocation(), Spawn.Rotator());
        return;
    }
    RestartPlayerAtTransform(NewPlayer, Spawn);
    if (ACLCharacter* C = Cast<ACLCharacter>(NewPlayer->GetPawn()))
    {
        C->SetTeam(Team);
        C->RespawnAt(Spawn.GetLocation(), Spawn.Rotator());
    }
}

void ACLGameMode::SpawnBots()
{
    ACLGameState* GS = GetGameState<ACLGameState>();
    if (!GS || GS->ActiveMode == ECLGameMode::OfflinePractice) return;
    UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance());
    const ECLDifficulty Diff = (GI && GI->GetProfile()) ? GI->GetProfile()->Difficulty : ECLDifficulty::Normal;

    for (int32 i = 0; i < BotCount; ++i)
    {
        const ECLTeam Team = (i % 2 == 0) ? ECLTeam::CT : ECLTeam::TR;
        const FTransform Spawn = PickSpawnTransform(Team);
        ACLAICharacter* Bot = GetWorld()->SpawnActor<ACLAICharacter>(Spawn.GetLocation(), Spawn.Rotator());
        if (!Bot) continue;
        Bot->BotCallsign = FString::Printf(TEXT("لر_%02d"), i + 1);
        Bot->SetTeam(Team);
        ACLPlayerState* PS = Bot->GetPlayerState<ACLPlayerState>();
        if (!PS)
        {
            PS = NewObject<ACLPlayerState>(Bot);
            Bot->SetPlayerState(PS);
        }
        PS->bIsBot = true;
        PS->SetPlayerName(Bot->BotCallsign);
        PS->Team = Team;
        ACLAIController* AI = GetWorld()->SpawnActor<ACLAIController>();
        if (AI)
        {
            AI->Configure(Diff, MapDef.Waypoints, MapDef.CoverPoints);
            AI->Possess(Bot);
        }
    }
}

void ACLGameMode::HandleElimination(ACLCharacter* Victim, AController* Killer, ACLWeapon* Weapon)
{
    if (!Victim || !GetGameState<ACLGameState>()) return;
    ACLGameState* GS = GetGameState<ACLGameState>();
    ACLPlayerState* VictimPS = Victim->GetPlayerState<ACLPlayerState>();
    ACLPlayerState* KillerPS = Killer ? Killer->GetPlayerState<ACLPlayerState>() : nullptr;

    if (VictimPS) VictimPS->AddDeath();
    if (KillerPS && KillerPS != VictimPS) KillerPS->AddKill();

    const FString KillerName = KillerPS ? KillerPS->GetPlayerName() : TEXT("ENVIRONMENT");
    const FString WeaponName = Weapon ? Weapon->GetStats().DisplayName : TEXT("محیط");
    GS->PushKillFeed(FString::Printf(TEXT("%s  [%s]  %s"), *KillerName, *WeaponName,
        *Victim->GetName()));

    if (GS->ActiveMode == ECLGameMode::TeamDeathmatch)
    {
        if (KillerPS && KillerPS->Team == ECLTeam::CT) GS->CTPoints++;
        else if (KillerPS && KillerPS->Team == ECLTeam::TR) GS->TRPoints++;
    }
    else if (GS->ActiveMode == ECLGameMode::FreeForAll && KillerPS)
    {
        if (KillerPS->Score >= GS->TargetPoints) EndMatch(KillerPS->GetPlayerName() + TEXT(" برنده شد"));
    }

    // Spectate-free quick respawn (Call of Duty style).
    PendingRespawns.Add(Victim);
    if (PendingRespawns.Num() == 1)
    {
        GetWorldTimerManager().SetTimer(RespawnTimer, this, &ACLGameMode::ProcessRespawns, RespawnDelay, true);
    }
    CheckVictory();
}

void ACLGameMode::RequestRespawn(ACLCharacter* Character)
{
    if (!Character) return;
    if (AController* Ctrl = Character->GetController())
    {
        RestartPlayer(Ctrl);
    }
    else
    {
        const FTransform Spawn = PickSpawnTransform(Character->GetTeam());
        Character->RespawnAt(Spawn.GetLocation(), Spawn.Rotator());
    }
}

void ACLGameMode::ProcessRespawns()
{
    if (PendingRespawns.Num() == 0)
    {
        GetWorldTimerManager().ClearTimer(RespawnTimer);
        return;
    }
    TArray<TWeakObjectPtr<ACLCharacter>> Copy = PendingRespawns;
    PendingRespawns.Reset();
    for (const TWeakObjectPtr<ACLCharacter>& Weak : Copy)
    {
        if (Weak.IsValid()) RequestRespawn(Weak.Get());
    }
    if (PendingRespawns.Num() == 0)
    {
        GetWorldTimerManager().ClearTimer(RespawnTimer);
    }
}

void ACLGameMode::HandleUseObjective(ACLCharacter* User)
{
    ACLGameState* GS = GetGameState<ACLGameState>();
    if (!User || !GS || GS->ActiveMode != ECLGameMode::BombDefusal) return;
    const FVector Pos = User->GetActorLocation();
    const float DistA = FVector::Distance(Pos, MapDef.BombSiteA);
    const float DistB = FVector::Distance(Pos, MapDef.BombSiteB);
    const int32 Site = (DistA < DistB) ? 0 : 1;
    const float Dist = FMath::Min(DistA, DistB);
    if (Dist > 320.f) return;

    if (!GS->bBombPlanted && User->GetTeam() == ECLTeam::TR)
    {
        GS->bBombPlanted = true;
        GS->BombSiteIndex = Site;
        GS->BombTimeRemaining = BombFuse;
        GS->Phase = ECLMatchPhase::BombPlanted;
        GS->PushKillFeed(TEXT("بمب در نقطه ") + (Site == 0 ? TEXT("A") : TEXT("B")) + TEXT(" کارگذاشته شد"));
        if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
        {
            Audio->PlayRoundStart();
        }
    }
    else if (GS->bBombPlanted && User->GetTeam() == ECLTeam::CT)
    {
        EndMatch(TEXT("تیم CT بمب را خنثی کرد"));
    }
}

void ACLGameMode::CheckVictory()
{
    ACLGameState* GS = GetGameState<ACLGameState>();
    if (!GS || GS->Phase == ECLMatchPhase::MatchEnd) return;
    if (GS->ActiveMode == ECLGameMode::TeamDeathmatch)
    {
        if (GS->CTPoints >= GS->TargetPoints) EndMatch(TEXT("پیروزی تیم CT"));
        else if (GS->TRPoints >= GS->TargetPoints) EndMatch(TEXT("پیروزی تیم TR"));
    }
}

void ACLGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    ACLGameState* GS = GetGameState<ACLGameState>();
    if (!GS || GS->Phase == ECLMatchPhase::MatchEnd) return;

    GS->MatchTimeRemaining = FMath::Max(0.f, GS->MatchTimeRemaining - DeltaTime);
    if (GS->bBombPlanted)
    {
        GS->BombTimeRemaining = FMath::Max(0.f, GS->BombTimeRemaining - DeltaTime);
        if (GS->BombTimeRemaining <= 0.f)
        {
            if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
            {
                Audio->PlayExplosion(FVector::ZeroVector);
            }
            EndMatch(TEXT("انفجار بمب • پیروزی تیم TR"));
        }
    }
    if (GS->MatchTimeRemaining <= 0.f)
    {
        const FString Result = (GS->CTPoints >= GS->TRPoints) ? TEXT("زمان به پایان رسید • پیروزی CT") : TEXT("زمان به پایان رسید • پیروزی TR");
        EndMatch(Result);
    }
}

void ACLGameMode::EndMatch(const FString& Banner)
{
    ACLGameState* GS = GetGameState<ACLGameState>();
    if (!GS || GS->Phase == ECLMatchPhase::MatchEnd) return;
    GS->Phase = ECLMatchPhase::MatchEnd;
    GS->WinnerBanner = Banner;

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        if (ACLPlayerState* PS = PC->GetPlayerState<ACLPlayerState>())
        {
            if (UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance()))
            {
                GI->RecordMatchResult(PS->Team == ECLTeam::CT, PS->Kills, PS->Deaths);
            }
        }
        if (ACLPlayerController* CLPC = Cast<ACLPlayerController>(PC))
        {
            CLPC->bShowMouseCursor = true;
            CLPC->SetInputMode(FInputModeGameAndUI());
        }
    }
}

void ACLGameMode::StartSelectedMatch(ECLMapId Map, ECLGameMode Mode)
{
    if (UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance()))
    {
        GI->SetSelectedMap(Map);
        GI->SetSelectedMode(Mode);
    }
    UGameplayStatics::OpenLevel(this, FName(*UCLMapCatalog::GetLevelName(Map)));
}

void ACLGameMode::ReturnToMenu()
{
    UGameplayStatics::OpenLevel(this, FName(TEXT("L_MainMenu")));
}
