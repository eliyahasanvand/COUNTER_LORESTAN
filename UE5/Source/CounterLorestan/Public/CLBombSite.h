#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CLBombSite.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class COUNTERLORESTAN_API ACLBombSite : public AActor
{
    GENERATED_BODY()
public:
    ACLBombSite();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SiteIndex = 0;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USphereComponent> Trigger;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Marker;

    UFUNCTION(BlueprintCallable) bool Plant(class ACLCharacter* Planter);
    UFUNCTION(BlueprintCallable) bool Defuse(class ACLCharacter* Defuser);
    UFUNCTION(BlueprintPure) bool IsPlanted() const { return bPlanted; }

private:
    bool bPlanted = false;
    float DefuseProgress = 0.f;
};
