#include "CLHealthComponent.h"
#include "Net/UnrealNetwork.h"

UCLHealthComponent::UCLHealthComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetIsReplicatedByDefault(true);
}

void UCLHealthComponent::BeginPlay()
{
    Super::BeginPlay();
    ResetVitals();
}

void UCLHealthComponent::ResetVitals()
{
    Health = MaxHealth;
    Armor = FMath::Min(65.f, MaxArmor);
    LastDamageTime = -100.f;
}

float UCLHealthComponent::ApplyDamage(float Amount, AController* Attacker, AActor* DamageCauser)
{
    if (Amount <= 0.f || !IsAlive()) return 0.f;
    const float Absorbed = Armor > 0.f ? FMath::Min(Armor, Amount * ArmorAbsorption) : 0.f;
    Armor -= Absorbed;
    const float ToHealth = Amount - Absorbed;
    Health = FMath::Max(0.f, Health - ToHealth);
    LastDamageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    OnDamageTaken.Broadcast(Amount, Attacker);
    if (Health <= 0.f)
    {
        OnDeath.Broadcast();
    }
    return Amount;
}

void UCLHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!GetOwner() || !GetOwner()->HasAuthority() || !IsAlive() || !GetWorld()) return;
    const float Now = GetWorld()->GetTimeSeconds();
    if (Now - LastDamageTime > RegenDelay && Health < MaxHealth)
    {
        Health = FMath::Min(MaxHealth, Health + RegenRate * DeltaTime);
    }
}

void UCLHealthComponent::OnRep_Health() {}
void UCLHealthComponent::OnRep_Armor() {}

void UCLHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(UCLHealthComponent, Health);
    DOREPLIFETIME(UCLHealthComponent, Armor);
}
