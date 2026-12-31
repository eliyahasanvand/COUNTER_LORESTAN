#include "CLGameInstance.h"
#include "CLSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

namespace
{
    constexpr const TCHAR* ProfileSlot = TEXT("CL_Profile_v1");
}

void UCLGameInstance::Init()
{
    Super::Init();
    if (UGameplayStatics::DoesSaveGameExist(ProfileSlot, 0))
    {
        Profile = Cast<UCLSaveGame>(UGameplayStatics::LoadGameFromSlot(ProfileSlot, 0));
    }
    if (!Profile)
    {
        Profile = Cast<UCLSaveGame>(UGameplayStatics::CreateSaveGameObject(UCLSaveGame::StaticClass()));
    }
    SelectedMap = Profile->PreferredMap;
    SelectedMode = Profile->PreferredMode;
    ApplyGraphicsQuality(Profile->Quality);
}

void UCLGameInstance::SetSelectedMap(ECLMapId InMap)
{
    SelectedMap = InMap;
    if (Profile) { Profile->PreferredMap = InMap; SaveProfile(); }
}

void UCLGameInstance::SetSelectedMode(ECLGameMode InMode)
{
    SelectedMode = InMode;
    if (Profile) { Profile->PreferredMode = InMode; SaveProfile(); }
}

void UCLGameInstance::ApplyGraphicsQuality(ECLGraphicsQuality InQuality)
{
    if (Profile) { Profile->Quality = InQuality; SaveProfile(); }
    if (!GEngine) return;

    const int32 Level = static_cast<int32>(InQuality);
    const FString Cmd = FString::Printf(TEXT("sg.Quality %d"), Level);
    GEngine->Exec(GetWorld(), *Cmd);

    // Android / low-end memory guards: texture streaming pool + LOD bias + frame cap.
    const int32 PoolMB = (InQuality == ECLGraphicsQuality::Low) ? 160
                       : (InQuality == ECLGraphicsQuality::Medium) ? 256
                       : (InQuality == ECLGraphicsQuality::High) ? 384 : 640;
    GEngine->Exec(GetWorld(), *FString::Printf(TEXT("r.Streaming.PoolSize %d"), PoolMB));
    GEngine->Exec(GetWorld(), *FString::Printf(TEXT("r.StaticMeshLODDistanceScale %.2f"),
        Level == 0 ? 2.0f : (Level == 1 ? 1.4f : 1.0f)));
    GEngine->Exec(GetWorld(), TEXT("r.MobileContentScaleFactor 1.0"));
    GEngine->Exec(GetWorld(), TEXT("t.MaxFPS 90"));
}

void UCLGameInstance::SetDifficulty(ECLDifficulty InDifficulty)
{
    if (Profile) { Profile->Difficulty = InDifficulty; SaveProfile(); }
}

void UCLGameInstance::SetSensitivity(float InValue)
{
    if (Profile) { Profile->MouseSensitivity = FMath::Clamp(InValue, 0.1f, 4.f); SaveProfile(); }
}

void UCLGameInstance::SetVolume(float InValue)
{
    if (Profile) { Profile->MasterVolume = FMath::Clamp(InValue, 0.f, 1.f); SaveProfile(); }
    if (GEngine && GetWorld())
    {
        GEngine->Exec(GetWorld(), *FString::Printf(TEXT("au.MasterVolume %.2f"), Profile->MasterVolume));
    }
}

void UCLGameInstance::SetCallsign(const FString& InName)
{
    if (Profile) { Profile->Callsign = InName.Left(18); SaveProfile(); }
}

void UCLGameInstance::RecordMatchResult(bool bVictory, int32 Kills, int32 Deaths)
{
    if (!Profile) return;
    Profile->Matches++;
    if (bVictory) Profile->Wins++;
    Profile->TotalKills += Kills;
    Profile->TotalDeaths += Deaths;
    Profile->RankXP += Kills * 100 + (bVictory ? 500 : 100);
    SaveProfile();
}

void UCLGameInstance::SaveProfile()
{
    if (Profile)
    {
        UGameplayStatics::SaveGameToSlot(Profile, ProfileSlot, 0);
    }
}
