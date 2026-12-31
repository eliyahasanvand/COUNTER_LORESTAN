#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CLPlayerController.generated.h"

UCLASS()
class COUNTERLORESTAN_API ACLPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    ACLPlayerController();

    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;

    /** Called by C++ mobile HUD touch sticks/buttons. */
    UFUNCTION(BlueprintCallable) void AddTouchLook(float DeltaX, float DeltaY);
    UFUNCTION(BlueprintCallable) void AddTouchMove(float Forward, float Right);
    UFUNCTION(BlueprintCallable) void SetTouchFiring(bool bFiring);
    UFUNCTION(BlueprintCallable) void TriggerReload();
    UFUNCTION(BlueprintCallable) void TriggerJump();
    UFUNCTION(BlueprintCallable) void TriggerCrouch(bool bOn);
    UFUNCTION(BlueprintCallable) void TriggerUse();
    UFUNCTION(BlueprintCallable) void ToggleMenu();

    UPROPERTY(BlueprintReadOnly) bool bMenuOpen = false;
    UPROPERTY(BlueprintReadOnly) bool bScoreboardOpen = false;
    UPROPERTY(BlueprintReadOnly) float TouchForward = 0.f;
    UPROPERTY(BlueprintReadOnly) float TouchRight = 0.f;

private:
    bool bTouchFiring = false;
    void OnScoreboardPressed();
    void OnScoreboardReleased();
};
