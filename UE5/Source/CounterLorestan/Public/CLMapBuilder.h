#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CLTypes.h"
#include "CLMapBuilder.generated.h"

class UProceduralMeshComponent;

/** Assembles a complete Lorestan theater from imported high-poly PBR assets + dense terrain. */
UCLASS()
class COUNTERLORESTAN_API ACLMapBuilder : public AActor
{
    GENERATED_BODY()
public:
    ACLMapBuilder();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite) ECLMapId MapId = ECLMapId::Khorramabad;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TerrainSegments = 128;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float TerrainSize = 16000.f;

private:
    void BuildTerrain();
    void PlaceAsset(FName AssetKey, const FVector& Location, const FRotator& Rotation, const FVector& Scale, bool bCollision = true);
    void SetupLighting();

    UPROPERTY() TObjectPtr<UProceduralMeshComponent> TerrainMesh;
    UPROPERTY() TArray<TObjectPtr<AActor>> SpawnedActors;
};
