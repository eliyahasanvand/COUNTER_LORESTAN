#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CLTypes.h"
#include "CLCharacter.generated.h"

class UCameraComponent;
class UCLHealthComponent;
class UCLWeaponComponent;
class UAnimInstance;

UCLASS()
class COUNTERLORESTAN_API ACLCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ACLCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintCallable) void RespawnAt(const FVector& Location, const FRotator& Rotation);
    UFUNCTION(BlueprintCallable) void SetTeam(ECLTeam InTeam);
    UFUNCTION(BlueprintPure) ECLTeam GetTeam() const { return Team; }
    UFUNCTION(BlueprintPure) UCLHealthComponent* GetHealthComponent() const { return Health; }
    UFUNCTION(BlueprintPure) UCLWeaponComponent* GetWeaponComponent() const { return Weapons; }
    UFUNCTION(BlueprintPure) UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }
    UFUNCTION(BlueprintPure) bool IsSprinting() const { return bSprinting; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCameraComponent> FirstPersonCamera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCLHealthComponent> Health;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCLWeaponComponent> Weapons;

protected:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void StartCrouch();
    void StopCrouch();
    void StartSprint();
    void StopSprint();
    void OnJumpPressed();
    void OnFirePressed();
    void OnFireReleased();
    void OnAimPressed();
    void OnAimReleased();
    void OnReloadPressed();
    void OnPrimary();
    void OnSecondary();
    void OnPistol();
    void OnUsePressed();

    UPROPERTY(ReplicatedUsing=OnRep_Team) ECLTeam Team = ECLTeam::None;
    UFUNCTION() void OnRep_Team();

private:
    bool bSprinting = false;
    bool bCrouched = false;
    float FootstepAccum = 0.f;
};
