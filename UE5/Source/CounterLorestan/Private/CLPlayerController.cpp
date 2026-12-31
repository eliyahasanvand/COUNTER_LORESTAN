#include "CLPlayerController.h"
#include "CLCharacter.h"
#include "CLWeaponComponent.h"
#include "CLGameMode.h"
#include "CLGameInstance.h"
#include "CLPlayerCameraManager.h"
#include "Engine/World.h"

ACLPlayerController::ACLPlayerController()
{
    bShowMouseCursor = true;
    bEnableClickEvents = false;
    PlayerCameraManagerClass = ACLPlayerCameraManager::StaticClass();
}

void ACLPlayerController::BeginPlay()
{
    Super::BeginPlay();
    bMenuOpen = true;
    SetInputMode(FInputModeGameAndUI());
    bShowMouseCursor = true;
}

void ACLPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction(TEXT("Menu"), IE_Pressed, this, &ACLPlayerController::ToggleMenu);
    InputComponent->BindAction(TEXT("Scoreboard"), IE_Pressed, this, &ACLPlayerController::OnScoreboardPressed);
    InputComponent->BindAction(TEXT("Scoreboard"), IE_Released, this, &ACLPlayerController::OnScoreboardReleased);
}

void ACLPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (ACLCharacter* C = Cast<ACLCharacter>(GetPawn()))
    {
        if (!FMath::IsNearlyZero(TouchForward)) C->AddMovementInput(C->GetActorForwardVector(), TouchForward);
        if (!FMath::IsNearlyZero(TouchRight)) C->AddMovementInput(C->GetActorRightVector(), TouchRight);
        if (bTouchFiring) C->GetWeaponComponent()->TryFire();
    }
}

void ACLPlayerController::ToggleMenu()
{
    bMenuOpen = !bMenuOpen;
    bShowMouseCursor = bMenuOpen;
    if (bMenuOpen) SetInputMode(FInputModeGameAndUI());
    else SetInputMode(FInputModeGameOnly());
}

void ACLPlayerController::OnScoreboardPressed() { bScoreboardOpen = true; }
void ACLPlayerController::OnScoreboardReleased() { bScoreboardOpen = false; }

void ACLPlayerController::AddTouchLook(float DeltaX, float DeltaY)
{
    const UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance());
    const float Sens = (GI && GI->GetProfile()) ? GI->GetProfile()->MouseSensitivity : 1.f;
    AddYawInput(DeltaX * 0.32f * Sens);
    AddPitchInput(-DeltaY * 0.32f * Sens);
}

void ACLPlayerController::AddTouchMove(float Forward, float Right)
{
    TouchForward = FMath::Clamp(Forward, -1.f, 1.f);
    TouchRight = FMath::Clamp(Right, -1.f, 1.f);
}

void ACLPlayerController::SetTouchFiring(bool bFiring)
{
    bTouchFiring = bFiring;
    if (bFiring)
    {
        if (ACLCharacter* C = Cast<ACLCharacter>(GetPawn())) C->GetWeaponComponent()->TryFire();
    }
}

void ACLPlayerController::TriggerReload()
{
    if (ACLCharacter* C = Cast<ACLCharacter>(GetPawn())) C->GetWeaponComponent()->StartReload();
}

void ACLPlayerController::TriggerJump()
{
    if (ACLCharacter* C = Cast<ACLCharacter>(GetPawn())) C->Jump();
}

void ACLPlayerController::TriggerCrouch(bool bOn)
{
    if (ACLCharacter* C = Cast<ACLCharacter>(GetPawn()))
    {
        if (bOn) C->Crouch(); else C->UnCrouch();
    }
}

void ACLPlayerController::TriggerUse()
{
    if (ACLGameMode* GM = GetWorld() ? Cast<ACLGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
    {
        GM->HandleUseObjective(Cast<ACLCharacter>(GetPawn()));
    }
}
