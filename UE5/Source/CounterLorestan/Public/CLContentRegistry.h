#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CLContentRegistry.generated.h"

/** Resolves logical asset IDs to imported /Game/... objects from ASSET_MANIFEST.json. */
UCLASS()
class COUNTERLORESTAN_API UCLContentRegistry : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintCallable) FSoftObjectPath GetModelPath(FName LogicalName) const;
    UFUNCTION(BlueprintCallable) UStaticMesh* LoadStaticMesh(FName LogicalName) const;
    UFUNCTION(BlueprintCallable) USkeletalMesh* LoadSkeletalMesh(FName LogicalName) const;
    UFUNCTION(BlueprintCallable) UTexture2D* LoadTexture(FName SetName, FName MapName) const;
    UFUNCTION(BlueprintCallable) TArray<FName> GetModelNames() const;

private:
    UPROPERTY() TMap<FName, FSoftObjectPath> Models;
    UPROPERTY() TMap<FName, FSoftObjectPath> Textures;
};
