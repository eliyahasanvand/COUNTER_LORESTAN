#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CLTypes.h"
#include "CLGameMode.generated.h"

class ACLCharacter;
class ACLWeapon;
class ACLMapBuilder;

UCLASS()
class COUNTERLORESTAN_API ACLGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACLGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

    UFUNCTION(BlueprintCallable) void HandleElimination(ACLCharacter* Victim, AController* Killer, ACLWeapon* Weapon);
    UFUNCTION(BlueprintCallable) void HandleUseObjective(ACLCharacter* User);
    UFUNCTION(BlueprintCallable) void StartSelectedMatch(ECLMapId Map, ECLGameMode Mode);
    UFUNCTION(BlueprintCallable) void RequestRespawn(ACLCharacter* Character);
    UFUNCTION(BlueprintCallable) void ProcessRespawns();
    UFUNCTION(BlueprintCallable) void EndMatch(const FString& Banner);
    UFUNCTION(BlueprintCallable) void ReturnToMenu();

    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 BotCount = 8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RespawnDelay = 2.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BombFuse = 40.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MatchDuration = 300.f;

private:
    void SpawnBots();
    FVector PickSpawn(ECLTeam Team) const;
    FTransform PickSpawnTransform(ECLTeam Team) const;
    void CheckVictory();

    FCLMapDefinition MapDef;
    TArray<TWeakObjectPtr<ACLCharacter>> PendingRespawns;
    float RespawnTimer = 0.f;
};
