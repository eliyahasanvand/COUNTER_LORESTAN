#include "CLHUD.h"
#include "CLPlayerController.h"
#include "CLGameState.h"
#include "CLPlayerState.h"
#include "CLCharacter.h"
#include "CLWeaponComponent.h"
#include "CLWeapon.h"
#include "CLGameMode.h"
#include "CLGameInstance.h"
#include "CLMapCatalog.h"
#include "CLSaveGame.h"
#include "CLAudioManager.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
    const FLinearColor Gold(0.78f, 0.64f, 0.36f, 1.f);
    const FLinearColor Dark(0.05f, 0.07f, 0.06f, 0.88f);
    const FLinearColor Panel(0.10f, 0.12f, 0.10f, 0.92f);
    const FLinearColor Text(0.93f, 0.94f, 0.90f, 1.f);
    const FLinearColor Muted(0.62f, 0.65f, 0.60f, 1.f);
    const FLinearColor CTBlue(0.32f, 0.56f, 0.78f, 1.f);
    const FLinearColor TRSand(0.76f, 0.56f, 0.34f, 1.f);
}

ACLHUD::ACLHUD()
{
}

bool ACLHUD::DrawButton(float X, float Y, float W, float H, const FString& Label, bool bActive, const FString& Sub)
{
    float MX = -1.f, MY = -1.f;
    if (PlayerOwner) PlayerOwner->GetMousePosition(MX, MY);
    const bool bInside = MX >= X && MX <= X + W && MY >= Y && MY <= Y + H;

    DrawRect(bActive ? FLinearColor(0.42f, 0.34f, 0.20f, 0.95f)
            : (bInside ? FLinearColor(0.22f, 0.25f, 0.21f, 0.95f) : Dark), X, Y, W, H);
    DrawRect(bActive || bInside ? Gold : FLinearColor(0.35f, 0.38f, 0.33f, 0.8f), X, Y, 4.f, H);
    DrawText(Label, bActive || bInside ? FLinearColor::White : Text, X + 18.f, Y + H * 0.24f,
             GEngine->GetMediumFont(), 1.15f, false);
    if (!Sub.IsEmpty())
    {
        DrawText(Sub, Muted, X + 18.f, Y + H * 0.62f, GEngine->GetSmallFont(), 1.f, false);
    }
    return bInside && PlayerOwner && PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
}

void ACLHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine) return;

    ACLPlayerController* PC = Cast<ACLPlayerController>(PlayerOwner);
    ACLGameState* GS = GetWorld() ? GetWorld()->GetGameState<ACLGameState>() : nullptr;
    if (GS && GS->Phase == ECLMatchPhase::MatchEnd)
    {
        DrawGameHud();
        // Victory / match end banner
        const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f;
        DrawRect(FLinearColor(0.02f, 0.03f, 0.02f, 0.82f), 0, 0, Canvas->ClipX, Canvas->ClipY);
        DrawRect(Panel, CX - 300.f, CY - 160.f, 600.f, 320.f);
        DrawRect(Gold, CX - 300.f, CY - 160.f, 600.f, 5.f);
        DrawText(TEXT("COUNTER LORESTAN"), Gold, CX - 250.f, CY - 130.f, GEngine->GetLargeFont(), 1.3f, false);
        DrawText(GS->WinnerBanner, FLinearColor::White, CX - 250.f, CY - 55.f, GEngine->GetMediumFont(), 1.4f, false);
        if (ACLPlayerState* PS = PC ? PC->GetPlayerState<ACLPlayerState>() : nullptr)
        {
            DrawText(FString::Printf(TEXT("KILLS %d   |   DEATHS %d   |   SCORE %d"), PS->Kills, PS->Deaths, PS->Score),
                     Muted, CX - 250.f, CY + 10.f, GEngine->GetMediumFont(), 1.f, false);
        }
        if (DrawButton(CX - 250.f, CY + 70.f, 230.f, 52.f, TEXT("REMATCH"), true))
        {
            if (ACLGameMode* GM = GetWorld()->GetAuthGameMode())
            {
                GM->StartSelectedMatch(PreviewMap, GS->ActiveMode);
            }
        }
        if (DrawButton(CX + 20.f, CY + 70.f, 230.f, 52.f, TEXT("MAIN MENU")))
        {
            if (ACLGameMode* GM = GetWorld()->GetAuthGameMode()) GM->ReturnToMenu();
        }
        return;
    }

    if (PC && PC->bMenuOpen)
    {
        switch (Page)
        {
        case EPage::Main:        DrawMainMenu(); break;
        case EPage::MapSelect:   DrawMapSelect(); break;
        case EPage::Settings:    DrawSettings(); break;
        case EPage::Loadout:     DrawLoadout(); break;
        case EPage::Profile:     DrawProfile(); break;
        case EPage::Multiplayer: DrawMultiplayer(); break;
        }
        return;
    }

    DrawGameHud();
#if CL_MOBILE
    HandleTouchInput();
    DrawTouchControls();
#endif
}

void ACLHUD::DrawMainMenu()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    DrawRect(FLinearColor(0.02f, 0.03f, 0.025f, 0.62f), 0, 0, W, H);
    DrawRect(Gold, 40.f, 40.f, 6.f, 70.f);
    DrawText(TEXT("COUNTER LORESTAN"), Gold, 62.f, 40.f, GEngine->GetLargeFont(), 1.9f, false);
    DrawText(TEXT("کانتر لرستان  •  JAVARYX STUDIOS"), Muted, 64.f, 95.f, GEngine->GetSmallFont(), 1.2f, false);

    const float BX = 70.f, BY = H * 0.27f, BW = 310.f, BH = 52.f;
    struct FMenuItem { const TCHAR* Label; EPage Target; const TCHAR* Sub; };
    static const FMenuItem Items[] =
    {
        { TEXT("PLAY"),          EPage::MapSelect,   TEXT("انتخاب نقشه و آغاز نبرد") },
        { TEXT("MULTIPLAYER"),   EPage::Multiplayer, TEXT("سرورهای منطقه‌ای") },
        { TEXT("OFFLINE"),       EPage::MapSelect,   TEXT("نبرد تک‌نفره با هوش مصنوعی") },
        { TEXT("MAP SELECT"),    EPage::MapSelect,   TEXT("۶ نقشه از لرستان") },
        { TEXT("SETTINGS"),      EPage::Settings,    TEXT("گرافیک • اندروید • صدا") },
        { TEXT("WEAPON LOADOUT"),EPage::Loadout,     TEXT("سلاح‌ها و تجهیزات") },
        { TEXT("PROFILE"),       EPage::Profile,     TEXT("آمار و درجه") }
    };
    for (int32 i = 0; i < UE_ARRAY_COUNT(Items); ++i)
    {
        if (DrawButton(BX, BY + i * (BH + 8.f), BW, BH, Items[i].Label, i == 0, Items[i].Sub))
        {
            Page = Items[i].Target;
            if (UCLAudioManager* A = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr) A->PlayUiClick();
        }
    }
    DrawText(TEXT("REGION: IRAN  |  UE5 C++  |  v1.0.0"), Muted, 70.f, H - 60.f, GEngine->GetSmallFont(), 1.f, false);
}

void ACLHUD::DrawMapSelect()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    DrawRect(FLinearColor(0.02f, 0.03f, 0.025f, 0.88f), 0, 0, W, H);
    DrawText(TEXT("MAP SELECTION"), Gold, 60.f, 34.f, GEngine->GetLargeFont(), 1.5f, false);
    if (DrawButton(60.f, 92.f, 120.f, 42.f, TEXT("← BACK"))) Page = EPage::Main;

    const TArray<ECLMapId> All = UCLMapCatalog::GetAllMaps();
    const float CardW = 200.f, CardH = 170.f;
    for (int32 i = 0; i < All.Num(); ++i)
    {
        const float X = 60.f + i * (CardW + 14.f);
        const float Y = 160.f;
        const FCLMapDefinition Def = UCLMapCatalog::GetMap(All[i]);
        const bool bSel = PreviewMap == All[i];
        DrawRect(bSel ? FLinearColor(0.38f, 0.30f, 0.18f, 0.96f) : Panel, X, Y, CardW, CardH);
        DrawRect(bSel ? Gold : FLinearColor(0.3f, 0.34f, 0.3f, 1.f), X, Y, CardW, 4.f);
        // Thematic color band for each Lorestan theater.
        const FLinearColor Band = (i == 2) ? FLinearColor(0.35f, 0.42f, 0.34f)
                                : (i == 3) ? FLinearColor(0.22f, 0.42f, 0.52f)
                                : (i == 1) ? FLinearColor(0.55f, 0.46f, 0.34f)
                                : FLinearColor(0.42f, 0.39f, 0.32f);
        DrawRect(Band, X + 8.f, Y + 14.f, CardW - 16.f, 84.f);
        DrawText(Def.DisplayName.ToString(), FLinearColor::White, X + 12.f, Y + 106.f, GEngine->GetMediumFont(), 1.f, false);
        DrawText(Def.Subtitle.ToString(), Muted, X + 12.f, Y + 135.f, GEngine->GetSmallFont(), 0.9f, false);
        float MX = -1, MY = -1; if (PlayerOwner) PlayerOwner->GetMousePosition(MX, MY);
        if (MX >= X && MX <= X + CardW && MY >= Y && MY <= Y + CardH &&
            PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        {
            PreviewMap = All[i];
            if (UCLAudioManager* A = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr) A->PlayUiClick();
        }
    }

    const TCHAR* ModeNames[] = { TEXT("TEAM DEATHMATCH"), TEXT("BOMB DEFUSAL"), TEXT("FREE FOR ALL"), TEXT("PRACTICE") };
    const ECLGameMode Modes[] = { ECLGameMode::TeamDeathmatch, ECLGameMode::BombDefusal, ECLGameMode::FreeForAll, ECLGameMode::OfflinePractice };
    for (int32 i = 0; i < 4; ++i)
    {
        if (DrawButton(60.f + i * 215.f, 370.f, 200.f, 48.f, ModeNames[i], PreviewMode == Modes[i]))
        {
            PreviewMode = Modes[i];
        }
    }

    if (DrawButton(W - 280.f, H - 90.f, 220.f, 56.f, TEXT("DEPLOY  »"), true))
    {
        if (ACLGameMode* GM = GetWorld()->GetAuthGameMode()) GM->StartSelectedMatch(PreviewMap, PreviewMode);
        if (PC) PC->ToggleMenu();
    }
}

void ACLHUD::DrawSettings()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    DrawRect(FLinearColor(0.02f, 0.03f, 0.025f, 0.9f), 0, 0, W, H);
    DrawText(TEXT("SETTINGS  /  ANDROID OPTIMIZATION"), Gold, 60.f, 40.f, GEngine->GetLargeFont(), 1.4f, false);
    if (DrawButton(60.f, 100.f, 120.f, 42.f, TEXT("← BACK"))) Page = EPage::Main;

    UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance());
    UCLSaveGame* Profile = GI ? GI->GetProfile() : nullptr;
    const TCHAR* Qualities[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("EPIC") };
    DrawText(TEXT("GRAPHICS QUALITY (LOD / TEXTURE POOL / LUMEN)"), Text, 80.f, 180.f, GEngine->GetMediumFont(), 1.f, false);
    for (int32 i = 0; i < 4; ++i)
    {
        if (DrawButton(80.f + i * 180.f, 220.f, 165.f, 46.f, Qualities[i],
            Profile && Profile->Quality == static_cast<ECLGraphicsQuality>(i)))
        {
            if (GI) GI->ApplyGraphicsQuality(static_cast<ECLGraphicsQuality>(i));
        }
    }
    const TCHAR* Diffs[] = { TEXT("EASY"), TEXT("NORMAL"), TEXT("HARD"), TEXT("VETERAN") };
    DrawText(TEXT("AI DIFFICULTY"), Text, 80.f, 310.f, GEngine->GetMediumFont(), 1.f, false);
    for (int32 i = 0; i < 4; ++i)
    {
        if (DrawButton(80.f + i * 180.f, 350.f, 165.f, 46.f, Diffs[i],
            Profile && Profile->Difficulty == static_cast<ECLDifficulty>(i)))
        {
            if (GI) GI->SetDifficulty(static_cast<ECLDifficulty>(i));
        }
    }
    DrawText(TEXT("SENSITIVITY  [- / +]"), Text, 80.f, 440.f, GEngine->GetMediumFont(), 1.f, false);
    if (DrawButton(340.f, 435.f, 60.f, 44.f, TEXT("-")) && GI && Profile) GI->SetSensitivity(Profile->MouseSensitivity - 0.2f);
    if (DrawButton(410.f, 435.f, 60.f, 44.f, TEXT("+")) && GI && Profile) GI->SetSensitivity(Profile->MouseSensitivity + 0.2f);
    if (Profile) DrawText(FString::Printf(TEXT("%.1f"), Profile->MouseSensitivity), Gold, 490.f, 445.f, GEngine->GetMediumFont(), 1.f, false);
    DrawText(TEXT("VOLUME  [- / +]"), Text, 80.f, 510.f, GEngine->GetMediumFont(), 1.f, false);
    if (DrawButton(340.f, 505.f, 60.f, 44.f, TEXT("-")) && GI && Profile) GI->SetVolume(Profile->MasterVolume - 0.1f);
    if (DrawButton(410.f, 505.f, 60.f, 44.f, TEXT("+")) && GI && Profile) GI->SetVolume(Profile->MasterVolume + 0.1f);
}

void ACLHUD::DrawLoadout()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    DrawRect(FLinearColor(0.02f, 0.03f, 0.025f, 0.9f), 0, 0, W, H);
    DrawText(TEXT("WEAPON LOADOUT"), Gold, 60.f, 40.f, GEngine->GetLargeFont(), 1.5f, false);
    if (DrawButton(60.f, 100.f, 120.f, 42.f, TEXT("← BACK"))) Page = EPage::Main;
    const TCHAR* Guns[] = { TEXT("AK-47 LORESTAN"), TEXT("M762 ZAGROS"), TEXT("GLOCK-18"), TEXT("TACTICAL KNIFE") };
    for (int32 i = 0; i < 4; ++i)
    {
        if (DrawButton(80.f, 180.f + i * 72.f, 360.f, 58.f, Guns[i], LoadoutIndex == i)) LoadoutIndex = i;
    }
    DrawText(TEXT("Real PBR geometry imported from licensed high-poly GLB assets"), Muted, 480.f, 195.f, GEngine->GetMediumFont(), 1.f, false);
}

void ACLHUD::DrawProfile()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    DrawRect(FLinearColor(0.02f, 0.03f, 0.025f, 0.9f), 0, 0, W, H);
    DrawText(TEXT("PROFILE  •  JAVARYX STUDIOS"), Gold, 60.f, 40.f, GEngine->GetLargeFont(), 1.5f, false);
    if (DrawButton(60.f, 100.f, 120.f, 42.f, TEXT("← BACK"))) Page = EPage::Main;
    UCLSaveGame* P = Cast<UCLGameInstance>(GetGameInstance()) ? Cast<UCLGameInstance>(GetGameInstance())->GetProfile() : nullptr;
    if (P)
    {
        DrawText(P->Callsign, FLinearColor::White, 80.f, 180.f, GEngine->GetLargeFont(), 1.4f, false);
        DrawText(FString::Printf(TEXT("KILLS %d   DEATHS %d   WINS %d / %d MATCHES   XP %d"),
            P->TotalKills, P->TotalDeaths, P->Wins, P->Matches, P->RankXP), Text, 80.f, 250.f, GEngine->GetMediumFont(), 1.1f, false);
    }
}

void ACLHUD::DrawMultiplayer()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    DrawRect(FLinearColor(0.02f, 0.03f, 0.025f, 0.9f), 0, 0, W, H);
    DrawText(TEXT("MULTIPLAYER"), Gold, 60.f, 40.f, GEngine->GetLargeFont(), 1.5f, false);
    if (DrawButton(60.f, 100.f, 120.f, 42.f, TEXT("← BACK"))) Page = EPage::Main;
    DrawText(TEXT("IRAN / MIDDLE EAST REGION  •  DEDICATED SESSION READY"), Text, 80.f, 190.f, GEngine->GetMediumFont(), 1.1f, false);
    DrawText(StatusLine.IsEmpty() ? TEXT("Use LAN / Steam / Android server host for multiplayer sessions.") : StatusLine,
             Muted, 80.f, 235.f, GEngine->GetMediumFont(), 1.f, false);
}

void ACLHUD::DrawMinimap(float X, float Y, float Size)
{
    DrawRect(FLinearColor(0.04f, 0.08f, 0.05f, 0.72f), X, Y, Size, Size);
    DrawRect(Gold, X, Y, Size, 2.f);
    DrawRect(Gold, X, Y + Size - 2.f, Size, 2.f);
    DrawRect(Gold, X, Y, 2.f, Size);
    DrawRect(Gold, X + Size - 2.f, Y, 2.f, Size);
    ACLCharacter* Self = Cast<ACLCharacter>(PlayerOwner ? PlayerOwner->GetPawn() : nullptr);
    const FVector Center = Self ? Self->GetActorLocation() : FVector::ZeroVector;
    const float Scale = Size / 8000.f;
    for (TActorIterator<ACLCharacter> It(GetWorld()); It; ++It)
    {
        ACLCharacter* Other = *It;
        if (!Other || !Other->GetHealthComponent()->IsAlive() || Other == Self) continue;
        const FVector D = (Other->GetActorLocation() - Center) * Scale;
        if (FMath::Abs(D.X) > Size * 0.46f || FMath::Abs(D.Y) > Size * 0.46f) continue;
        const bool bFriendly = Self && Other->GetTeam() == Self->GetTeam();
        const FLinearColor C = bFriendly ? CTBlue : TRSand;
        DrawRect(C, X + Size * 0.5f + D.X - 3.f, Y + Size * 0.5f - D.Y - 3.f, 6.f, 6.f);
    }
    DrawRect(FLinearColor::White, X + Size * 0.5f - 3.f, Y + Size * 0.5f - 3.f, 6.f, 6.f);
}

void ACLHUD::DrawGameHud()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    ACLGameState* GS = GetWorld() ? GetWorld()->GetGameState<ACLGameState>() : nullptr;
    ACLCharacter* Self = Cast<ACLCharacter>(PlayerOwner ? PlayerOwner->GetPawn() : nullptr);

    // Crosshair
    const float CX = W * 0.5f, CY = H * 0.5f;
    DrawRect(FLinearColor(0.95f, 0.95f, 0.9f, 0.9f), CX - 10.f, CY - 1.f, 7.f, 2.f);
    DrawRect(FLinearColor(0.95f, 0.95f, 0.9f, 0.9f), CX + 3.f, CY - 1.f, 7.f, 2.f);
    DrawRect(FLinearColor(0.95f, 0.95f, 0.9f, 0.9f), CX - 1.f, CY - 10.f, 2.f, 7.f);
    DrawRect(FLinearColor(0.95f, 0.95f, 0.9f, 0.9f), CX - 1.f, CY + 3.f, 2.f, 7.f);

    // Top scoreboard & timer
    if (GS)
    {
        DrawRect(Dark, CX - 210.f, 14.f, 420.f, 46.f);
        DrawText(FString::Printf(TEXT("CT  %d"), GS->CTPoints), CTBlue, CX - 190.f, 22.f, GEngine->GetMediumFont(), 1.25f, false);
        const int32 Secs = GS->GetRemainingSeconds();
        DrawText(FString::Printf(TEXT("%02d:%02d"), Secs / 60, Secs % 60), FLinearColor::White, CX - 44.f, 22.f, GEngine->GetMediumFont(), 1.25f, false);
        DrawText(FString::Printf(TEXT("%d  TR"), GS->TRPoints), TRSand, CX + 110.f, 22.f, GEngine->GetMediumFont(), 1.25f, false);
        if (GS->bBombPlanted)
        {
            DrawText(FString::Printf(TEXT("BOMB PLANTED  %.0fs"), GS->BombTimeRemaining),
                     FLinearColor(1.f, 0.35f, 0.2f), CX - 130.f, 70.f, GEngine->GetMediumFont(), 1.1f, false);
        }
        for (int32 i = 0; i < GS->KillFeed.Num(); ++i)
        {
            DrawText(GS->KillFeed[i], Muted, W - 370.f, 70.f + i * 22.f, GEngine->GetSmallFont(), 1.f, false);
        }
    }

    // Bottom left vitals / bottom right ammo
    if (Self)
    {
        const float HP = Self->GetHealthComponent()->GetHealth();
        const float Armor = Self->GetHealthComponent()->GetArmor();
        DrawRect(Dark, 24.f, H - 92.f, 230.f, 68.f);
        DrawText(FString::Printf(TEXT("%d"), FMath::CeilToInt(HP)), FLinearColor::White, 38.f, H - 84.f, GEngine->GetLargeFont(), 1.2f, false);
        DrawRect(FLinearColor(0.3f, 0.32f, 0.3f, 1.f), 110.f, H - 68.f, 130.f, 8.f);
        DrawRect(FLinearColor(0.55f, 0.85f, 0.55f, 1.f), 110.f, H - 68.f, 130.f * FMath::Clamp(HP / 100.f, 0.f, 1.f), 8.f);
        DrawRect(FLinearColor(0.3f, 0.32f, 0.3f, 1.f), 110.f, H - 48.f, 130.f, 8.f);
        DrawRect(CTBlue, 110.f, H - 48.f, 130.f * FMath::Clamp(Armor / 100.f, 0.f, 1.f), 8.f);

        if (UCLWeapon* Wp = Self->GetWeaponComponent()->GetActiveWeapon())
        {
            DrawRect(Dark, W - 240.f, H - 92.f, 216.f, 68.f);
            DrawText(Wp->GetStats().DisplayName, Gold, W - 226.f, H - 86.f, GEngine->GetSmallFont(), 1.f, false);
            DrawText(FString::Printf(TEXT("%d / %d"), Wp->GetMagazineAmmo(), Wp->GetReserveAmmo()),
                     FLinearColor::White, W - 226.f, H - 66.f, GEngine->GetLargeFont(), 1.1f, false);
        }
    }
    DrawMinimap(W - 176.f, H - 176.f, 150.f);
    DrawText(TEXT("COUNTER LORESTAN  •  JAVARYX STUDIOS"), Muted, 24.f, 18.f, GEngine->GetSmallFont(), 0.9f, false);
}

void ACLHUD::HandleTouchInput()
{
    ACLPlayerController* PC = Cast<ACLPlayerController>(PlayerOwner);
    if (!PC || !PC->IsLocalController()) return;

    float MX = -1.f, MY = -1.f;
    PC->GetMousePosition(MX, MY);
    // Touch/click look: any drag outside virtual stick zone turns the camera.
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && MX > Canvas->ClipX * 0.35f)
    {
        bTouchLookActive = true;
        TouchLookLast = FVector2D(MX, MY);
    }
    if (PC->IsInputKeyDown(EKeys::LeftMouseButton) && bTouchLookActive)
    {
        PC->AddTouchLook(MX - TouchLookLast.X, MY - TouchLookLast.Y);
        TouchLookLast = FVector2D(MX, MY);
    }
    if (PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)) bTouchLookActive = false;
}

void ACLHUD::DrawTouchControls()
{
#if CL_MOBILE
    ACLPlayerController* PC = Cast<ACLPlayerController>(PlayerOwner);
    if (!PC) return;
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    const float MX = 120.f, MY = H - 140.f;
    DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), MX - 55.f, MY - 55.f, 110.f, 110.f);
    float CursorX = -1.f, CursorY = -1.f;
    PC->GetMousePosition(CursorX, CursorY);
    if (PC->IsInputKeyDown(EKeys::LeftMouseButton) && CursorX < W * 0.35f)
    {
        TouchLeftDelta = FVector2D(CursorX - MX, CursorY - MY).GetClampedToMaxSize(55.f);
        PC->AddTouchMove(-TouchLeftDelta.Y / 55.f, TouchLeftDelta.X / 55.f);
    }
    else
    {
        TouchLeftDelta = FVector2D::ZeroVector;
        PC->AddTouchMove(0.f, 0.f);
    }
    DrawRect(Gold, MX + TouchLeftDelta.X - 18.f, MY + TouchLeftDelta.Y - 18.f, 36.f, 36.f);

    // Fire / Aim / Reload / Jump buttons
    if (DrawButton(W - 150.f, H - 200.f, 100.f, 60.f, TEXT("FIRE"))) PC->SetTouchFiring(true);
    if (PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)) PC->SetTouchFiring(false);
    if (DrawButton(W - 260.f, H - 160.f, 90.f, 50.f, TEXT("ADS")))
    {
        if (ACLCharacter* C = Cast<ACLCharacter>(PC->GetPawn())) C->GetWeaponComponent()->SetAiming(true);
    }
    if (DrawButton(W - 150.f, H - 120.f, 100.f, 44.f, TEXT("RELOAD"))) PC->TriggerReload();
    if (DrawButton(240.f, H - 110.f, 80.f, 44.f, TEXT("JUMP"))) PC->TriggerJump();
#endif
}
