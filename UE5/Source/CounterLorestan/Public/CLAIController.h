#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "CLTypes.h"
#include "CLAIController.generated.h"

UCLASS()
class COUNTERLORESTAN_API ACLAIController : public AAIController
{
    GENERATED_BODY()
public:
    ACLAIController();

    virtual void OnPossess(APawn* InPawn) override;
    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable) void Configure(ECLDifficulty InDifficulty, const TArray<FVector>& InWaypoints, const TArray<FVector>& InCoverPoints);

private:
    enum class EBotState : uint8 { Patrol, Engage, SeekCover, PushObjective };

    EBotState State = EBotState::Patrol;
    ECLDifficulty Difficulty = ECLDifficulty::Normal;
    TArray<FVector> Waypoints;
    TArray<FVector> CoverPoints;
    int32 CurrentWaypoint = 0;
    FVector Goal = FVector::ZeroVector;
    FVector StrafeDir = FVector::RightVector;
    float ReactionTimer = 0.f;
    float AimError = 2.5f;
    float FireCooldown = 0.f;
    float CoverTimer = 0.f;
    float StrafeTimer = 0.f;
    float ThinkTimer = 0.f;
    TWeakObjectPtr<AActor> CurrentTarget;

    void Think();
    void SteerToward(const FVector& Target, float DeltaTime, bool bStrafe = false);
    bool HasLineOfSight(AActor* Target) const;
    AActor* FindBestTarget() const;
    FVector ChooseCover(const FVector& Threat) const;
    void EngageTarget(AActor* Target, float DeltaTime);
};
