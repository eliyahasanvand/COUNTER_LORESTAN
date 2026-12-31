#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CLAudioManager.generated.h"

class USoundBase;

/** Procedural + asset-backed audio subsystem. No Blueprint assets required. */
UCLASS()
class COUNTERLORESTAN_API UCLAudioManager : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintCallable) void PlayWeaponFire(FName WeaponId, const FVector& Location, float Volume = 1.f);
    UFUNCTION(BlueprintCallable) void PlayReload(FName WeaponId, const FVector& Location);
    UFUNCTION(BlueprintCallable) void PlayImpact(const FVector& Location, bool bFlesh);
    UFUNCTION(BlueprintCallable) void PlayFootstep(const FVector& Location, bool bSprinting);
    UFUNCTION(BlueprintCallable) void PlayExplosion(const FVector& Location);
    UFUNCTION(BlueprintCallable) void PlayUiClick();
    UFUNCTION(BlueprintCallable) void PlayRoundStart();

private:
    USoundBase* GetOrCreateSound(FName Key);
    USoundBase* Synthesize(FName Key);
    UPROPERTY() TMap<FName, TObjectPtr<USoundBase>> Cache;
    UFUNCTION() void RegisterImportedSounds();
};
