#include "CLWeaponComponent.h"
#include "CLWeapon.h"
#include "CLContentRegistry.h"
#include "CLPlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

UCLWeaponComponent::UCLWeaponComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetIsReplicatedByDefault(true);
}

namespace
{
    FCLWeaponStats MakeDefaultStats(const TCHAR* Id, const TCHAR* Name, int32 Mag, float Rate, float Damage)
    {
        FCLWeaponStats S;
        S.Id = FName(Id);
        S.DisplayName = Name;
        S.MagazineSize = Mag;
        S.ReserveAmmo = Mag * 3;
        S.FireRate = Rate;
        S.BaseDamage = Damage;
        return S;
    }
}

void UCLWeaponComponent::BeginPlay()
{
    Super::BeginPlay();
    if (Weapons.Num() == 0)
    {
        TArray<FCLWeaponStats> Defaults;
        Defaults.Add(MakeDefaultStats(TEXT("AK47"), TEXT("AK-47 لرستان"), 30, 600.f, 32.f));
        Defaults.Add(MakeDefaultStats(TEXT("M762"), TEXT("M762 زاگرس"), 30, 750.f, 27.f));
        Defaults.Add(MakeDefaultStats(TEXT("Pistol"), TEXT("GLOCK-18"), 20, 400.f, 24.f));
        Defaults.Add(MakeDefaultStats(TEXT("Knife"), TEXT("چاقو"), 1, 120.f, 55.f));
        Defaults.Last().SpreadAds = 0.f;
        Defaults.Last().Range = 220.f;
        SetLoadout(Defaults);
    }
}

void UCLWeaponComponent::SetLoadout(const TArray<FCLWeaponStats>& LoadoutStats)
{
    for (ACLWeapon* W : Weapons) if (IsValid(W)) W->Destroy();
    Weapons.Reset();

    UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    UCLContentRegistry* Registry = GI ? GI->GetSubsystem<UCLContentRegistry>() : nullptr;
    static const FName MeshKeys[] = { TEXT("SK_AK47"), TEXT("SK_M762"), TEXT("SK_AK12"), TEXT("SK_AK47") };

    ACharacter* Owner = Cast<ACharacter>(GetOwner());
    for (int32 i = 0; i < LoadoutStats.Num(); ++i)
    {
        ACLWeapon* W = GetWorld()->SpawnActor<ACLWeapon>(ACLWeapon::StaticClass());
        if (!W) continue;
        W->Stats = LoadoutStats[i];
        W->SetOwner(GetOwner());
        W->SetInstigator(Cast<APawn>(GetOwner()));
        if (UStaticMesh* Mesh = Registry ? Registry->LoadStaticMesh(MeshKeys[i % UE_ARRAY_COUNT(MeshKeys)]) : nullptr)
        {
            W->WeaponMesh->SetStaticMesh(Mesh);
        }
        W->AttachViewMesh(Owner ? Owner->GetMesh() : nullptr, FVector(24.f, 14.f, -10.f), FRotator(0.f, -8.f, 0.f));
        W->SetActorHiddenInGame(true);
        W->SetActorEnableCollision(false);
        Weapons.Add(W);
    }
    SwitchSlot(ECLWeaponSlot::Primary);
}

void UCLWeaponComponent::SwitchSlot(ECLWeaponSlot Slot)
{
    const int32 Index = static_cast<int32>(Slot);
    if (!Weapons.IsValidIndex(Index)) return;
    for (ACLWeapon* W : Weapons) if (W) W->SetActorHiddenInGame(true);
    ActiveSlot = Slot;
    ActiveWeapon = Weapons[Index];
    if (ActiveWeapon) ActiveWeapon->SetActorHiddenInGame(false);
    bAiming = false;
}

void UCLWeaponComponent::TryFire()
{
    if (!ActiveWeapon || !GetOwner()) return;
    if (!ActiveWeapon->CanFire()) return;
    AController* Controller = Cast<APawn>(GetOwner()) ? Cast<APawn>(GetOwner())->GetController() : nullptr;
    UCameraComponent* Camera = GetOwner()->FindComponentByClass<UCameraComponent>();
    const FVector Origin = Camera ? Camera->GetComponentLocation() : GetOwner()->GetActorLocation();
    const FRotator Aim = Controller ? Controller->GetControlRotation() : GetOwner()->GetActorRotation();
    ActiveWeapon->Fire(Origin, Aim, Controller);

    if (Controller && Controller->IsLocalController())
    {
        AddRecoil(ActiveWeapon->GetStats().RecoilPitch, ActiveWeapon->GetStats().RecoilYaw);
    }
}

void UCLWeaponComponent::StartReload()
{
    if (ActiveWeapon) ActiveWeapon->StartReload();
}

void UCLWeaponComponent::SetAiming(bool bNewAiming)
{
    bAiming = bNewAiming;
}

void UCLWeaponComponent::AddRecoil(float Pitch, float Yaw)
{
    RecoilPitch = FMath::Clamp(RecoilPitch + Pitch, 0.f, 8.f);
    RecoilYaw = FMath::Clamp(RecoilYaw + FMath::FRandRange(-Yaw, Yaw), -4.f, 4.f);
}

void UCLWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (APawn* Pawn = Cast<APawn>(GetOwner()))
    {
        if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
        {
            if (PC->IsLocalController())
            {
                if (PC->IsInputKeyDown(EKeys::LeftMouseButton) && ActiveWeapon && ActiveWeapon->GetStats().bAutomatic)
                {
                    TryFire();
                }
                if (RecoilPitch > 0.f || RecoilYaw != 0.f)
                {
                    if (ACLPlayerCameraManager* Cam = Cast<ACLPlayerCameraManager>(PC->PlayerCameraManager))
                    {
                        Cam->Kick(ActiveWeapon ? ActiveWeapon->GetStats().RecoilPitch * 0.35f : 0.f);
                    }
                    FRotator Control = PC->GetControlRotation();
                    Control.Pitch = FMath::ClampAngle(Control.Pitch + RecoilPitch * 0.35f, -85.f, 85.f);
                    Control.Yaw += RecoilYaw * 0.25f;
                    PC->SetControlRotation(Control);
                    RecoilPitch = FMath::FInterpTo(RecoilPitch, 0.f, DeltaTime, 11.f);
                    RecoilYaw = FMath::FInterpTo(RecoilYaw, 0.f, DeltaTime, 11.f);
                }
                if (UCameraComponent* Camera = Pawn->FindComponentByClass<UCameraComponent>())
                {
                    const float TargetFov = (bAiming && ActiveWeapon) ? ActiveWeapon->GetStats().AdsFov : DefaultFov;
                    CurrentFov = FMath::FInterpTo(CurrentFov, TargetFov, DeltaTime, 12.f);
                    Camera->SetFieldOfView(CurrentFov);
                }
            }
        }
    }
}
