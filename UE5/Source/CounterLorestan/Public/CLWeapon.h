#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CLTypes.h"
#include "CLWeapon.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UCLHealthComponent;

UCLASS()
class COUNTERLORESTAN_API ACLWeapon : public AActor
{
    GENERATED_BODY()
public:
    ACLWeapon();

    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    UFUNCTION(BlueprintCallable) bool CanFire() const;
    UFUNCTION(BlueprintCallable) void Fire(const FVector& Origin, const FRotator& AimRotation, AController* OwnerController);
    UFUNCTION(BlueprintCallable) void StartReload();
    UFUNCTION(BlueprintCallable) void FinishReload();
    UFUNCTION(BlueprintCallable) void AddReserveAmmo(int32 Amount);
    UFUNCTION(BlueprintCallable) const FCLWeaponStats& GetStats() const { return Stats; }
    UFUNCTION(BlueprintCallable) int32 GetMagazineAmmo() const { return MagazineAmmo; }
    UFUNCTION(BlueprintCallable) int32 GetReserveAmmo() const { return ReserveAmmo; }
    UFUNCTION(BlueprintCallable) bool IsReloading() const { return bReloading; }
    UFUNCTION(BlueprintCallable) void AttachViewMesh(USceneComponent* Parent, const FVector& Offset, const FRotator& Rotation);

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FCLWeaponStats Stats;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> WeaponMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UPointLightComponent> MuzzleFlash;

protected:
    UPROPERTY(Replicated) int32 MagazineAmmo = 30;
    UPROPERTY(Replicated) int32 ReserveAmmo = 90;
    UPROPERTY(Replicated) bool bReloading = false;
    float LastFireTime = -100.f;
    FTimerHandle ReloadTimer;
};
