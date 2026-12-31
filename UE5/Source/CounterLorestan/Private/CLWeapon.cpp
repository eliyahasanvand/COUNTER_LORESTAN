#include "CLWeapon.h"
#include "CLHealthComponent.h"
#include "CLAudioManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "DrawDebugHelpers.h"

ACLWeapon::ACLWeapon()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;

    WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(WeaponMesh);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WeaponMesh->SetCastShadow(false);

    MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
    MuzzleFlash->SetupAttachment(WeaponMesh);
    MuzzleFlash->SetIntensity(0.f);
    MuzzleFlash->SetAttenuationRadius(320.f);
    MuzzleFlash->SetLightColor(FLinearColor(1.f, 0.72f, 0.32f));
}

void ACLWeapon::BeginPlay()
{
    Super::BeginPlay();
    MagazineAmmo = Stats.MagazineSize;
    ReserveAmmo = Stats.ReserveAmmo;
}

bool ACLWeapon::CanFire() const
{
    return !bReloading && MagazineAmmo > 0 &&
           GetWorld() && (GetWorld()->GetTimeSeconds() - LastFireTime) >= (60.f / FMath::Max(60.f, Stats.FireRate));
}

void ACLWeapon::Fire(const FVector& Origin, const FRotator& AimRotation, AController* OwnerController)
{
    if (!CanFire() || !GetWorld()) return;

    --MagazineAmmo;
    LastFireTime = GetWorld()->GetTimeSeconds();

    // Spread: tighter while aiming (given by caller via AimRotation) and reduced when crouched.
    const float Spread = Stats.SpreadAds;
    const FRotator ShotRot = AimRotation + FRotator(FMath::FRandRange(-Spread, Spread),
                                                   FMath::FRandRange(-Spread, Spread), 0.f);
    const FVector Direction = ShotRot.Vector();
    const FVector End = Origin + Direction * Stats.Range;

    FCollisionQueryParams Params(SCENE_QUERY_STAT(CLWeaponTrace), true, OwnerController ? OwnerController->GetPawn() : nullptr);
    FHitResult Hit;
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Params);
    const FVector TraceEnd = bHit ? Hit.ImpactPoint : End;

    DrawDebugLine(GetWorld(), Origin, TraceEnd, FColor(255, 220, 140), false, 0.06f, 0, 1.2f);

    if (bHit)
    {
        if (APawn* Victim = Cast<APawn>(Hit.GetActor()))
        {
            if (UCLHealthComponent* Health = Victim->FindComponentByClass<UCLHealthComponent>())
            {
                float Damage = Stats.BaseDamage;
                if (Hit.BoneName == FName(TEXT("head")) || Hit.GetComponent()->GetFName() == FName(TEXT("Head")))
                {
                    Damage *= Stats.HeadshotMultiplier;
                }
                const float Distance = FVector::Distance(Origin, Hit.ImpactPoint);
                Damage *= FMath::Lerp(1.f, 0.65f, FMath::Clamp(Distance / 9000.f, 0.f, 1.f));
                Health->ApplyDamage(Damage, OwnerController, this);
            }
        }
        if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
        {
            Audio->PlayImpact(Hit.ImpactPoint, Cast<APawn>(Hit.GetActor()) != nullptr);
        }
    }

    if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
    {
        Audio->PlayWeaponFire(Stats.Id, Origin);
    }

    MuzzleFlash->SetIntensity(2200.f);
    FTimerHandle FlashHandle;
    GetWorldTimerManager().SetTimer(FlashHandle, [WeakThis = TWeakObjectPtr<ACLWeapon>(this)]()
    {
        if (WeakThis.IsValid()) WeakThis->MuzzleFlash->SetIntensity(0.f);
    }, 0.045f, false);
}

void ACLWeapon::StartReload()
{
    if (bReloading || MagazineAmmo >= Stats.MagazineSize || ReserveAmmo <= 0 || !GetWorld()) return;
    bReloading = true;
    if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
    {
        Audio->PlayReload(Stats.Id, GetActorLocation());
    }
    GetWorldTimerManager().SetTimer(ReloadTimer, this, &ACLWeapon::FinishReload, Stats.ReloadTime, false);
}

void ACLWeapon::FinishReload()
{
    const int32 Needed = Stats.MagazineSize - MagazineAmmo;
    const int32 Taken = FMath::Min(Needed, ReserveAmmo);
    MagazineAmmo += Taken;
    ReserveAmmo -= Taken;
    bReloading = false;
}

void ACLWeapon::AddReserveAmmo(int32 Amount)
{
    ReserveAmmo = FMath::Min(Stats.ReserveAmmo, ReserveAmmo + Amount);
}

void ACLWeapon::AttachViewMesh(USceneComponent* Parent, const FVector& Offset, const FRotator& Rotation)
{
    if (!Parent) return;
    WeaponMesh->AttachToComponent(Parent, FAttachmentTransformRules::KeepRelativeTransform);
    WeaponMesh->SetRelativeLocation(Offset);
    WeaponMesh->SetRelativeRotation(Rotation);
    MuzzleFlash->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
}

void ACLWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ACLWeapon, MagazineAmmo);
    DOREPLIFETIME(ACLWeapon, ReserveAmmo);
    DOREPLIFETIME(ACLWeapon, bReloading);
}
