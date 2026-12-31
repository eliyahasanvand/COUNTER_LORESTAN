#include "CLMapCatalog.h"

FCLMapDefinition UCLMapCatalog::GetMap(ECLMapId Id)
{
    FCLMapDefinition M;
    M.Id = Id;
    switch (Id)
    {
    case ECLMapId::Khorramabad:
        M.LevelName = TEXT("L_Khorramabad");
        M.DisplayName = NSLOCTEXT("CL", "Map_Khorramabad", "خرم‌آباد");
        M.Subtitle = NSLOCTEXT("CL", "Sub_Khorramabad", "خیابان‌های شهری و محله‌های قدیمی");
        M.CTSpawns = { FVector(-1800, -600, 120), FVector(-1800, 0, 120), FVector(-1800, 600, 120) };
        M.TRSpawns = { FVector(1800, -600, 120), FVector(1800, 0, 120), FVector(1800, 600, 120) };
        M.BombSiteA = FVector(-450, 700, 60);
        M.BombSiteB = FVector(550, -700, 60);
        break;
    case ECLMapId::FalakOlAflak:
        M.LevelName = TEXT("L_FalakOlAflak");
        M.DisplayName = NSLOCTEXT("CL", "Map_Falak", "قلعه فلک‌الافلاک");
        M.Subtitle = NSLOCTEXT("CL", "Sub_Falak", "حوزه تاریخی و باروهای سنگی");
        M.CTSpawns = { FVector(-1200, -400, 140), FVector(-1200, 400, 140) };
        M.TRSpawns = { FVector(1200, -400, 140), FVector(1200, 400, 140) };
        M.BombSiteA = FVector(-300, 0, 120);
        M.BombSiteB = FVector(350, 200, 120);
        break;
    case ECLMapId::Zagros:
        M.LevelName = TEXT("L_Zagros");
        M.DisplayName = NSLOCTEXT("CL", "Map_Zagros", "کوهستان‌های زاگرس");
        M.Subtitle = NSLOCTEXT("CL", "Sub_Zagros", "صخره‌ها، دره‌ها و مسیرهای کوهستانی");
        M.CTSpawns = { FVector(-2200, -1100, 260), FVector(-2200, 900, 240) };
        M.TRSpawns = { FVector(2200, 1000, 260), FVector(2200, -900, 240) };
        M.BombSiteA = FVector(-600, -200, 180);
        M.BombSiteB = FVector(600, 300, 180);
        break;
    case ECLMapId::BisheWaterfall:
        M.LevelName = TEXT("L_BisheWaterfall");
        M.DisplayName = NSLOCTEXT("CL", "Map_Bishe", "آبشار بیشه");
        M.Subtitle = NSLOCTEXT("CL", "Sub_Bishe", "آبشار، پل سنگی و جنگل");
        M.CTSpawns = { FVector(-1600, -500, 130), FVector(-1600, 500, 130) };
        M.TRSpawns = { FVector(1600, -500, 130), FVector(1600, 500, 130) };
        M.BombSiteA = FVector(0, -650, 100);
        M.BombSiteB = FVector(0, 650, 100);
        break;
    case ECLMapId::LorestanVillage:
        M.LevelName = TEXT("L_LorestanVillage");
        M.DisplayName = NSLOCTEXT("CL", "Map_Village", "روستاهای لرستان");
        M.Subtitle = NSLOCTEXT("CL", "Sub_Village", "خانه‌های سنگی و کوچه‌های باریک");
        M.CTSpawns = { FVector(-1400, -350, 110), FVector(-1400, 350, 110) };
        M.TRSpawns = { FVector(1400, -350, 110), FVector(1400, 350, 110) };
        M.BombSiteA = FVector(-250, 350, 70);
        M.BombSiteB = FVector(250, -350, 70);
        break;
    case ECLMapId::IndustrialZone:
        M.LevelName = TEXT("L_IndustrialZone");
        M.DisplayName = NSLOCTEXT("CL", "Map_Industrial", "منطقه صنعتی");
        M.Subtitle = NSLOCTEXT("CL", "Sub_Industrial", "انبارها و کارخانه‌های نیمه‌کاره");
        M.CTSpawns = { FVector(-1900, -700, 100), FVector(-1900, 700, 100) };
        M.TRSpawns = { FVector(1900, -700, 100), FVector(1900, 700, 100) };
        M.BombSiteA = FVector(-500, -500, 60);
        M.BombSiteB = FVector(500, 500, 60);
        break;
    }

    // Shared tactical navigation graph: central lane, flanks, and cover pockets.
    for (int32 X = -2000; X <= 2000; X += 500)
    {
        for (int32 Y = -1000; Y <= 1000; Y += 500)
        {
            M.Waypoints.Add(FVector(X, Y, 60));
        }
        M.CoverPoints.Add(FVector(X, 250, 60));
        M.CoverPoints.Add(FVector(X, -250, 60));
    }
    return M;
}

FString UCLMapCatalog::GetLevelName(ECLMapId Id)
{
    return GetMap(Id).LevelName.ToString();
}

TArray<ECLMapId> UCLMapCatalog::GetAllMaps()
{
    return { ECLMapId::Khorramabad, ECLMapId::FalakOlAflak, ECLMapId::Zagros,
             ECLMapId::BisheWaterfall, ECLMapId::LorestanVillage, ECLMapId::IndustrialZone };
}

FName UCLMapCatalog::GetPrimaryAssetKey(ECLMapId Id)
{
    switch (Id)
    {
    case ECLMapId::Khorramabad:     return TEXT("SM_KhorramabadSt");
    case ECLMapId::FalakOlAflak:    return TEXT("SM_FalakCastle");
    case ECLMapId::Zagros:          return TEXT("SM_ZagrosMountains");
    case ECLMapId::BisheWaterfall:  return TEXT("SM_BisheWaterfall");
    case ECLMapId::LorestanVillage: return TEXT("SM_VillageKit");
    case ECLMapId::IndustrialZone:  return TEXT("SM_CityCar");
    }
    return NAME_None;
}
