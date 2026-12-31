#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CLTypes.h"
#include "CLWeaponComponent.generated.h"

class ACLWeapon;
class UCameraComponent;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class COUNTERLORESTAN_API UCLWeaponComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCLWeaponComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable) void SetLoadout(const TArray<FCLWeaponStats>& LoadoutStats);
    UFUNCTION(BlueprintCallable) void SwitchSlot(ECLWeaponSlot Slot);
    UFUNCTION(BlueprintCallable) void TryFire();
    UFUNCTION(BlueprintCallable) void StartReload();
    UFUNCTION(BlueprintCallable) void SetAiming(bool bNewAiming);
    UFUNCTION(BlueprintCallable) void AddRecoil(float Pitch, float Yaw);

    UFUNCTION(BlueprintPure) ACLWeapon* GetActiveWeapon() const { return ActiveWeapon; }
    UFUNCTION(BlueprintPure) bool IsAiming() const { return bAiming; }
    UFUNCTION(BlueprintPure) int32 GetActiveSlotIndex() const { return static_cast<int32>(ActiveSlot); }

    UPROPERTY(EditAnywhere, BlueprintReadWrite) float DefaultFov = 78.f;

private:
    void RebuildViewModels();

    UPROPERTY() TArray<TObjectPtr<ACLWeapon>> Weapons;
    UPROPERTY() TObjectPtr<ACLWeapon> ActiveWeapon;
    UPROPERTY() ECLWeaponSlot ActiveSlot = ECLWeaponSlot::Primary;
    bool bTriggerHeld = false;
    bool bAiming = false;
    float RecoilPitch = 0.f;
    float RecoilYaw = 0.f;
    float CurrentFov = 78.f;
};
