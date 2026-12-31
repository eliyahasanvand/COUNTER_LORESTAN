#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "CLTypes.h"
#include "CLPlayerState.generated.h"

UCLASS()
class COUNTERLORESTAN_API ACLPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    ACLPlayerState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    UPROPERTY(Replicated, BlueprintReadOnly) ECLTeam Team = ECLTeam::None;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 Kills = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 Deaths = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 Score = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) bool bIsBot = false;

    UFUNCTION(BlueprintCallable) void AddKill(int32 Points = 100);
    UFUNCTION(BlueprintCallable) void AddDeath();
    UFUNCTION(BlueprintCallable) void ResetRoundStats();
};
