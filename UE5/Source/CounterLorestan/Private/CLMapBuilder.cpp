#include "CLMapBuilder.h"
#include "CLContentRegistry.h"
#include "CLMapCatalog.h"
#include "Components/ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ACLMapBuilder::ACLMapBuilder()
{
    PrimaryActorTick.bCanEverTick = false;
    TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("DenseTerrain"));
    SetRootComponent(TerrainMesh);
    TerrainMesh->bUseAsyncCooking = true;
    TerrainMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    TerrainMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void ACLMapBuilder::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    BuildTerrain();
}

void ACLMapBuilder::BeginPlay()
{
    Super::BeginPlay();
    BuildTerrain();
    SetupLighting();

    const FCLMapDefinition Def = UCLMapCatalog::GetMap(MapId);
    const bool bMountain = (MapId == ECLMapId::Zagros || MapId == ECLMapId::BisheWaterfall);

    // Primary landmark from licensed high-poly GLB asset.
    PlaceAsset(UCLMapCatalog::GetPrimaryAssetKey(MapId), FVector(0, 0, 40), FRotator::ZeroRotator, FVector(1.5f));

    // Secondary architectural / environmental kit pieces around strategic lanes.
    PlaceAsset(TEXT("SM_PersianColumn"), Def.BombSiteA + FVector(-180, 120, 0), FRotator(0, 20, 0), FVector(1.2f));
    PlaceAsset(TEXT("SM_PersianColumn"), Def.BombSiteB + FVector(180, -120, 0), FRotator(0, -35, 0), FVector(1.2f));
    PlaceAsset(TEXT("SM_RockCliff"), FVector(-2600, 1400, 0), FRotator(0, 15, 0), FVector(2.2f));
    PlaceAsset(TEXT("SM_RockCliff"), FVector(2600, -1400, 0), FRotator(0, 160, 0), FVector(2.4f));
    PlaceAsset(TEXT("SM_OakTree"), FVector(-1100, 1200, 0), FRotator::ZeroRotator, FVector(1.4f));
    PlaceAsset(TEXT("SM_OakTree"), FVector(1200, -1200, 0), FRotator(0, 90, 0), FVector(1.3f));
    PlaceAsset(TEXT("SM_CityCar"), FVector(-700, -200, 30), FRotator(0, 12, 0), FVector(1.f));
    PlaceAsset(TEXT("SM_Jeep"), FVector(900, 300, 30), FRotator(0, -25, 0), FVector(1.f));

    if (MapId == ECLMapId::BisheWaterfall)
    {
        PlaceAsset(TEXT("SM_BisheWaterfall"), FVector(0, 0, 60), FRotator::ZeroRotator, FVector(1.8f));
        PlaceAsset(TEXT("SM_StoneBridge"), FVector(0, 0, 0), FRotator(0, 90, 0), FVector(1.3f));
    }
    if (bMountain)
    {
        PlaceAsset(TEXT("SM_ZagrosMountains"), FVector(-3500, 0, -200), FRotator::ZeroRotator, FVector(2.f));
        PlaceAsset(TEXT("SM_ZagrosMountains"), FVector(3500, 0, -200), FRotator(0, 180, 0), FVector(2.f));
    }
    if (MapId == ECLMapId::FalakOlAflak)
    {
        PlaceAsset(TEXT("SM_FalakCastle"), FVector(0, 0, 20), FRotator::ZeroRotator, FVector(2.2f));
    }

    // Environmental distribution with deterministic pseudo-random scatter.
    FRandomStream Rand(static_cast<int32>(MapId) * 7919 + 13);
    for (int32 i = 0; i < (bMountain ? 28 : 14); ++i)
    {
        const FVector Pos(Rand.FRandRange(-4200, 4200), Rand.FRandRange(-2800, 2800), -20.f);
        const FVector Scale(Rand.FRandRange(0.8f, 2.6f));
        PlaceAsset(i % 3 == 0 ? TEXT("SM_RockCliff") : TEXT("SM_OakTree"), Pos,
                   FRotator(0, Rand.FRandRange(0, 360), 0), Scale, false);
    }
}

void ACLMapBuilder::BuildTerrain()
{
    if (!TerrainMesh || TerrainSegments < 2) return;
    const int32 N = FMath::Clamp(TerrainSegments, 16, 192);
    const float Half = TerrainSize * 0.5f;
    const bool bMountain = (MapId == ECLMapId::Zagros || MapId == ECLMapId::BisheWaterfall);

    TArray<FVector> Vertices, Normals;
    TArray<FVector2D> UVs;
    TArray<int32> Triangles;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;

    Vertices.Reserve((N + 1) * (N + 1));
    for (int32 Y = 0; Y <= N; ++Y)
    {
        for (int32 X = 0; X <= N; ++X)
        {
            const float WX = (static_cast<float>(X) / N - 0.5f) * TerrainSize;
            const float WY = (static_cast<float>(Y) / N - 0.5f) * TerrainSize;
            // Keep playable center flat; rise into Zagros ridges toward the edges.
            const float Edge = FMath::Clamp((FVector2D(WX, WY).Size() - 2600.f) / 4200.f, 0.f, 1.f);
            float Z = FMath::Sin(WX * 0.0012f) * FMath::Cos(WY * 0.0011f) * (bMountain ? 180.f : 30.f);
            Z += FMath::Sin(WX * 0.0031f + WY * 0.0022f) * (bMountain ? 55.f : 10.f);
            Z += Edge * Edge * (bMountain ? 1200.f : 180.f);
            Vertices.Add(FVector(WX, WY, Z - 25.f));
            Normals.Add(FVector::UpVector);
            UVs.Add(FVector2D(static_cast<float>(X) / N * 24.f, static_cast<float>(Y) / N * 24.f));
            Colors.Add(FColor::White);
            Tangents.Add(FProcMeshTangent(1.f, 0.f, 0.f));
        }
    }
    for (int32 Y = 0; Y < N; ++Y)
    {
        for (int32 X = 0; X < N; ++X)
        {
            const int32 A = Y * (N + 1) + X;
            const int32 B = A + 1;
            const int32 C = A + N + 1;
            const int32 D = C + 1;
            Triangles.Append({ A, C, B, B, C, D });
        }
    }
    TerrainMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
    if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_CL_Terrain.M_CL_Terrain")))
    {
        TerrainMesh->SetMaterial(0, Mat);
    }
}

void ACLMapBuilder::PlaceAsset(FName AssetKey, const FVector& Location, const FRotator& Rotation, const FVector& Scale, bool bCollision)
{
    if (AssetKey.IsNone()) return;
    UCLContentRegistry* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLContentRegistry>() : nullptr;
    UStaticMesh* Mesh = Registry ? Registry->LoadStaticMesh(AssetKey) : nullptr;
    if (!Mesh) return;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Location, Rotation, Params);
    if (!Actor) return;
    Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
    Actor->SetActorScale3D(Scale);
    Actor->GetStaticMeshComponent()->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
    SpawnedActors.Add(Actor);
}

void ACLMapBuilder::SetupLighting()
{
    // Realistic directional sunlight with dynamic shadows + skylight + atmospheric fog.
    FActorSpawnParameters P;
    P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0, 0, 4000), FRotator(-42.f, -35.f, 0.f), P);
    if (Sun)
    {
        Sun->GetLightComponent()->SetIntensity(8.f);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.91f, 0.78f));
        Sun->GetLightComponent()->SetCastShadows(true);
        Sun->GetLightComponent()->SetDynamicShadowDistanceMovableLight(12000.f);
    }
    ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector(0, 0, 2000), FRotator::ZeroRotator, P);
    if (Sky)
    {
        Sky->GetLightComponent()->SetRealTimeCapture(true);
        Sky->GetLightComponent()->SetIntensity(1.1f);
    }
    AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator, P);
    if (Fog)
    {
        Fog->GetComponent()->SetFogDensity(0.0025f);
        Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(0.62f, 0.66f, 0.62f));
        Fog->GetComponent()->SetStartDistance(1500.f);
    }
}
