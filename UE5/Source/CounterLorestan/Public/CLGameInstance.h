#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "CLTypes.h"
#include "CLGameInstance.generated.h"

class UCLSaveGame;

UCLASS()
class COUNTERLORESTAN_API UCLGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;

    UFUNCTION(BlueprintCallable) void SetSelectedMap(ECLMapId InMap);
    UFUNCTION(BlueprintCallable) void SetSelectedMode(ECLGameMode InMode);
    UFUNCTION(BlueprintCallable) void ApplyGraphicsQuality(ECLGraphicsQuality InQuality);
    UFUNCTION(BlueprintCallable) void SetDifficulty(ECLDifficulty InDifficulty);
    UFUNCTION(BlueprintCallable) void SetSensitivity(float InValue);
    UFUNCTION(BlueprintCallable) void SetVolume(float InValue);
    UFUNCTION(BlueprintCallable) void SetCallsign(const FString& InName);
    UFUNCTION(BlueprintCallable) void RecordMatchResult(bool bVictory, int32 Kills, int32 Deaths);
    UFUNCTION(BlueprintCallable) void SaveProfile();
    UFUNCTION(BlueprintCallable) UCLSaveGame* GetProfile() const { return Profile; }

    UPROPERTY(BlueprintReadOnly) ECLMapId SelectedMap = ECLMapId::Khorramabad;
    UPROPERTY(BlueprintReadOnly) ECLGameMode SelectedMode = ECLGameMode::TeamDeathmatch;

private:
    UPROPERTY() TObjectPtr<UCLSaveGame> Profile;
};
