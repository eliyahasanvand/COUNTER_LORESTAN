#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CLTypes.h"
#include "CLSaveGame.generated.h"

UCLASS()
class COUNTERLORESTAN_API UCLSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() FString Callsign = TEXT("OPERATOR");
    UPROPERTY() int32 TotalKills = 0;
    UPROPERTY() int32 TotalDeaths = 0;
    UPROPERTY() int32 Wins = 0;
    UPROPERTY() int32 Matches = 0;
    UPROPERTY() int32 RankXP = 0;
    UPROPERTY() ECLDifficulty Difficulty = ECLDifficulty::Normal;
    UPROPERTY() ECLGraphicsQuality Quality = ECLGraphicsQuality::High;
    UPROPERTY() ECLGameMode PreferredMode = ECLGameMode::TeamDeathmatch;
    UPROPERTY() ECLMapId PreferredMap = ECLMapId::Khorramabad;
    UPROPERTY() float MouseSensitivity = 1.f;
    UPROPERTY() float MasterVolume = 0.8f;
};
