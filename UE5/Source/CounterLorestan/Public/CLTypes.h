#pragma once

#include "CoreMinimal.h"
#include "CLTypes.generated.h"

UENUM(BlueprintType)
enum class ECLGameMode : uint8
{
    TeamDeathmatch UMETA(DisplayName="Team Deathmatch"),
    BombDefusal    UMETA(DisplayName="Bomb Defusal"),
    FreeForAll     UMETA(DisplayName="Free For All"),
    OfflinePractice UMETA(DisplayName="Offline Practice")
};

UENUM(BlueprintType)
enum class ECLTeam : uint8
{
    None = 0,
    CT   = 1,
    TR   = 2
};

UENUM(BlueprintType)
enum class ECLWeaponSlot : uint8
{
    Primary = 0,
    Secondary,
    Pistol,
    Knife,
    Count
};

UENUM(BlueprintType)
enum class ECLDifficulty : uint8
{
    Easy,
    Normal,
    Hard,
    Veteran
};

UENUM(BlueprintType)
enum class ECLGraphicsQuality : uint8
{
    Low,
    Medium,
    High,
    Epic
};

UENUM(BlueprintType)
enum class ECLMatchPhase : uint8
{
    Warmup,
    Live,
    BombPlanted,
    RoundEnd,
    MatchEnd
};

UENUM(BlueprintType)
enum class ECLMapId : uint8
{
    Khorramabad,
    FalakOlAflak,
    Zagros,
    BisheWaterfall,
    LorestanVillage,
    IndustrialZone
};

USTRUCT(BlueprintType)
struct FCLWeaponStats
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MagazineSize = 30;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ReserveAmmo = 90;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireRate = 600.f; // rounds/min
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReloadTime = 2.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BaseDamage = 30.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeadshotMultiplier = 3.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpreadHip = 1.8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpreadAds = 0.18f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RecoilPitch = 0.85f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RecoilYaw = 0.35f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Range = 12000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float AdsFov = 58.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAutomatic = true;
};

USTRUCT(BlueprintType)
struct FCLMapDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) ECLMapId Id = ECLMapId::Khorramabad;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName LevelName = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Subtitle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> CTSpawns;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> TRSpawns;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> Waypoints;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> CoverPoints;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BombSiteA = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BombSiteB = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FCLScoreboardRow
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FString PlayerName;
    UPROPERTY(BlueprintReadOnly) ECLTeam Team = ECLTeam::None;
    UPROPERTY(BlueprintReadOnly) int32 Kills = 0;
    UPROPERTY(BlueprintReadOnly) int32 Deaths = 0;
    UPROPERTY(BlueprintReadOnly) int32 Score = 0;
    UPROPERTY(BlueprintReadOnly) bool bAlive = true;
    UPROPERTY(BlueprintReadOnly) bool bIsBot = false;
};
