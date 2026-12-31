#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "CLTypes.h"
#include "CLGameState.generated.h"

UCLASS()
class COUNTERLORESTAN_API ACLGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    ACLGameState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    UPROPERTY(Replicated, BlueprintReadOnly) ECLMatchPhase Phase = ECLMatchPhase::Warmup;
    UPROPERTY(Replicated, BlueprintReadOnly) ECLGameMode ActiveMode = ECLGameMode::TeamDeathmatch;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 CTPoints = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 TRPoints = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 TargetPoints = 30;
    UPROPERTY(Replicated, BlueprintReadOnly) float MatchTimeRemaining = 300.f;
    UPROPERTY(Replicated, BlueprintReadOnly) float BombTimeRemaining = 40.f;
    UPROPERTY(Replicated, BlueprintReadOnly) bool bBombPlanted = false;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 BombSiteIndex = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) FString WinnerBanner;
    UPROPERTY(Replicated, BlueprintReadOnly) TArray<FString> KillFeed;

    UFUNCTION(BlueprintPure) int32 GetRemainingSeconds() const { return FMath::Max(0, FMath::CeilToInt(MatchTimeRemaining)); }
    UFUNCTION(BlueprintCallable) void PushKillFeed(const FString& Line);
};
