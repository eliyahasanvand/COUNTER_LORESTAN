#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CLHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCLOnDamageTaken, float, Damage, AController*, InstigatorController);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCLOnDeath);

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class COUNTERLORESTAN_API UCLHealthComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCLHealthComponent();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable) float ApplyDamage(float Amount, AController* Attacker, AActor* DamageCauser);
    UFUNCTION(BlueprintCallable) void ResetVitals();
    UFUNCTION(BlueprintPure) bool IsAlive() const { return Health > 0.f; }
    UFUNCTION(BlueprintPure) float GetHealth() const { return Health; }
    UFUNCTION(BlueprintPure) float GetArmor() const { return Armor; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxHealth = 100.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxArmor = 100.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float ArmorAbsorption = 0.55f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RegenDelay = 5.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RegenRate = 18.f;

    UPROPERTY(BlueprintAssignable) FCLOnDamageTaken OnDamageTaken;
    UPROPERTY(BlueprintAssignable) FCLOnDeath OnDeath;

protected:
    UPROPERTY(ReplicatedUsing=OnRep_Health) float Health = 100.f;
    UPROPERTY(ReplicatedUsing=OnRep_Armor) float Armor = 65.f;
    UFUNCTION() void OnRep_Health();
    UFUNCTION() void OnRep_Armor();

private:
    float LastDamageTime = -100.f;
};
