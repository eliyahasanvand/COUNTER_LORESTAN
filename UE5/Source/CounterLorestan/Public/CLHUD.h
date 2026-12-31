#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CLTypes.h"
#include "CLHUD.generated.h"

UCLASS()
class COUNTERLORESTAN_API ACLHUD : public AHUD
{
    GENERATED_BODY()
public:
    ACLHUD();

    virtual void DrawHUD() override;

private:
    enum class EPage : uint8 { Main, MapSelect, Settings, Loadout, Profile, Multiplayer, Match };

    EPage Page = EPage::Main;
    ECLMapId PreviewMap = ECLMapId::Khorramabad;
    ECLGameMode PreviewMode = ECLGameMode::TeamDeathmatch;
    int32 LoadoutIndex = 0;
    FString StatusLine;
    bool bTouchLeftActive = false;
    FVector2D TouchLeftOrigin = FVector2D::ZeroVector;
    FVector2D TouchLeftDelta = FVector2D::ZeroVector;
    bool bTouchLookActive = false;
    FVector2D TouchLookLast = FVector2D::ZeroVector;

    bool DrawButton(float X, float Y, float W, float H, const FString& Label, bool bActive = false, const FString& Sub = TEXT(""));
    void DrawMainMenu();
    void DrawMapSelect();
    void DrawSettings();
    void DrawLoadout();
    void DrawProfile();
    void DrawMultiplayer();
    void DrawGameHud();
    void DrawMinimap(float X, float Y, float Size);
    void DrawTouchControls();
    void HandleTouchInput();
};
