#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CLTypes.h"
#include "CLMapCatalog.generated.h"

UCLASS()
class COUNTERLORESTAN_API UCLMapCatalog : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure) static FCLMapDefinition GetMap(ECLMapId Id);
    UFUNCTION(BlueprintPure) static FString GetLevelName(ECLMapId Id);
    UFUNCTION(BlueprintPure) static TArray<ECLMapId> GetAllMaps();
    UFUNCTION(BlueprintPure) static FName GetPrimaryAssetKey(ECLMapId Id);
};
