#pragma once

#include "CoreMinimal.h"
#include "CLCharacter.h"
#include "CLAICharacter.generated.h"

UCLASS()
class COUNTERLORESTAN_API ACLAICharacter : public ACLCharacter
{
    GENERATED_BODY()
public:
    ACLAICharacter();
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString BotCallsign = TEXT("لر_۰۱");
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseLorestanAttire = true;
};
