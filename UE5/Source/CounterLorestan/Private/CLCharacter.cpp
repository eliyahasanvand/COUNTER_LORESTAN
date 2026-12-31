#include "CLCharacter.h"
#include "CLHealthComponent.h"
#include "CLWeaponComponent.h"
#include "CLAudioManager.h"
#include "CLContentRegistry.h"
#include "CLGameMode.h"
#include "CLGameInstance.h"
#include "CLWeapon.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

ACLCharacter::ACLCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;

    GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);
    GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 74.f));
    FirstPersonCamera->bUsePawnControlRotation = true;
    FirstPersonCamera->SetFieldOfView(78.f);

    GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
    GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    Health = CreateDefaultSubobject<UCLHealthComponent>(TEXT("Health"));
    Weapons = CreateDefaultSubobject<UCLWeaponComponent>(TEXT("Weapons"));

    UCharacterMovementComponent* Move = GetCharacterMovement();
    Move->MaxWalkSpeed = 380.f;
    Move->MaxWalkSpeedCrouched = 200.f;
    Move->JumpZVelocity = 460.f;
    Move->AirControl = 0.28f;
    Move->NavAgentProps.bCanCrouch = true;
    Move->bCanWalkOffLedgesWhenCrouching = true;
    Move->SetCrouchedHalfHeight(62.f);
    Move->bUseFlatBaseForFloorChecks = true;
}

void ACLCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (UCLContentRegistry* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLContentRegistry>() : nullptr)
    {
        if (USkeletalMesh* Body = Registry->LoadSkeletalMesh(TEXT("SK_Soldier_Rigged")))
        {
            GetMesh()->SetSkeletalMesh(Body);
        }
    }
}

void ACLCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!IsLocallyControlled() || !Health->IsAlive()) return;

    const float Speed = GetVelocity().Size2D();
    if (Speed > 60.f && GetCharacterMovement()->IsMovingOnGround())
    {
        FootstepAccum += Speed * DeltaTime;
        if (FootstepAccum > (bSprinting ? 210.f : 260.f))
        {
            FootstepAccum = 0.f;
            if (UCLAudioManager* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLAudioManager>() : nullptr)
            {
                Audio->PlayFootstep(GetActorLocation(), bSprinting);
            }
        }
    }
}

float ACLCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (!Health->IsAlive()) return 0.f;
    const float Applied = Health->ApplyDamage(DamageAmount, EventInstigator, DamageCauser);
    if (!Health->IsAlive())
    {
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (ACLGameMode* GM = GetWorld() ? Cast<ACLGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
        {
            GM->HandleElimination(this, EventInstigator, Cast<ACLWeapon>(DamageCauser));
        }
    }
    return Applied;
}

void ACLCharacter::RespawnAt(const FVector& Location, const FRotator& Rotation)
{
    Health->ResetVitals();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
    if (Controller) Controller->SetControlRotation(Rotation);
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
    }
    SetActorHiddenInGame(false);
}

void ACLCharacter::SetTeam(ECLTeam InTeam)
{
    Team = InTeam;
    OnRep_Team();
}

void ACLCharacter::OnRep_Team()
{
    // Team-colored insignia / material tint can be applied here from CLContentRegistry.
}

void ACLCharacter::MoveForward(float Value)
{
    if (!FMath::IsNearlyZero(Value) && Health->IsAlive())
        AddMovementInput(GetActorForwardVector(), Value);
}

void ACLCharacter::MoveRight(float Value)
{
    if (!FMath::IsNearlyZero(Value) && Health->IsAlive())
        AddMovementInput(GetActorRightVector(), Value);
}

void ACLCharacter::Turn(float Value)
{
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        const UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance());
        AddControllerYawInput(Value * (GI && GI->GetProfile() ? GI->GetProfile()->MouseSensitivity : 1.f));
    }
}

void ACLCharacter::LookUp(float Value)
{
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        const UCLGameInstance* GI = Cast<UCLGameInstance>(GetGameInstance());
        AddControllerPitchInput(Value * (GI && GI->GetProfile() ? GI->GetProfile()->MouseSensitivity : 1.f));
    }
}

void ACLCharacter::StartCrouch() { bCrouched = true; Crouch(); }
void ACLCharacter::StopCrouch() { bCrouched = false; UnCrouch(); }
void ACLCharacter::StartSprint() { bSprinting = true; GetCharacterMovement()->MaxWalkSpeed = 620.f; }
void ACLCharacter::StopSprint() { bSprinting = false; GetCharacterMovement()->MaxWalkSpeed = 380.f; }
void ACLCharacter::OnJumpPressed() { if (Health->IsAlive()) Jump(); }
void ACLCharacter::OnFirePressed() { if (Health->IsAlive()) Weapons->TryFire(); }
void ACLCharacter::OnFireReleased() {}
void ACLCharacter::OnAimPressed() { Weapons->SetAiming(true); }
void ACLCharacter::OnAimReleased() { Weapons->SetAiming(false); }
void ACLCharacter::OnReloadPressed() { Weapons->StartReload(); }
void ACLCharacter::OnPrimary() { Weapons->SwitchSlot(ECLWeaponSlot::Primary); }
void ACLCharacter::OnSecondary() { Weapons->SwitchSlot(ECLWeaponSlot::Secondary); }
void ACLCharacter::OnPistol() { Weapons->SwitchSlot(ECLWeaponSlot::Pistol); }

void ACLCharacter::OnUsePressed()
{
    // Interact with planted bomb / objective via GameMode.
    if (ACLGameMode* GM = GetWorld() ? Cast<ACLGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
    {
        GM->HandleUseObjective(this);
    }
}

void ACLCharacter::SetupPlayerInputComponent(UInputComponent* IC)
{
    Super::SetupPlayerInputComponent(IC);
    IC->BindAxis(TEXT("MoveForward"), this, &ACLCharacter::MoveForward);
    IC->BindAxis(TEXT("MoveRight"), this, &ACLCharacter::MoveRight);
    IC->BindAxis(TEXT("Turn"), this, &ACLCharacter::Turn);
    IC->BindAxis(TEXT("LookUp"), this, &ACLCharacter::LookUp);
    IC->BindAction(TEXT("Jump"), IE_Pressed, this, &ACLCharacter::OnJumpPressed);
    IC->BindAction(TEXT("Crouch"), IE_Pressed, this, &ACLCharacter::StartCrouch);
    IC->BindAction(TEXT("Crouch"), IE_Released, this, &ACLCharacter::StopCrouch);
    IC->BindAction(TEXT("Sprint"), IE_Pressed, this, &ACLCharacter::StartSprint);
    IC->BindAction(TEXT("Sprint"), IE_Released, this, &ACLCharacter::StopSprint);
    IC->BindAction(TEXT("Fire"), IE_Pressed, this, &ACLCharacter::OnFirePressed);
    IC->BindAction(TEXT("Fire"), IE_Released, this, &ACLCharacter::OnFireReleased);
    IC->BindAction(TEXT("Aim"), IE_Pressed, this, &ACLCharacter::OnAimPressed);
    IC->BindAction(TEXT("Aim"), IE_Released, this, &ACLCharacter::OnAimReleased);
    IC->BindAction(TEXT("Reload"), IE_Pressed, this, &ACLCharacter::OnReloadPressed);
    IC->BindAction(TEXT("SwitchPrimary"), IE_Pressed, this, &ACLCharacter::OnPrimary);
    IC->BindAction(TEXT("SwitchSecondary"), IE_Pressed, this, &ACLCharacter::OnSecondary);
    IC->BindAction(TEXT("SwitchPistol"), IE_Pressed, this, &ACLCharacter::OnPistol);
    IC->BindAction(TEXT("Use"), IE_Pressed, this, &ACLCharacter::OnUsePressed);
}

void ACLCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ACLCharacter, Team);
}
