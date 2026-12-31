#include "CLAICharacter.h"
#include "CLContentRegistry.h"
#include "CLHealthComponent.h"
#include "CLWeaponComponent.h"

ACLAICharacter::ACLAICharacter()
{
    bReplicates = true;
    GetCharacterMovement()->MaxWalkSpeed = 330.f;
}

void ACLAICharacter::BeginPlay()
{
    Super::BeginPlay();
    if (bUseLorestanAttire)
    {
        if (UCLContentRegistry* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCLContentRegistry>() : nullptr)
        {
            // High-poly tactical character variant; attire tint comes from imported PBR material.
            if (USkeletalMesh* Mesh = Registry->LoadSkeletalMesh(TEXT("SK_Soldier_Enemy")))
            {
                GetMesh()->SetSkeletalMesh(Mesh);
            }
        }
    }
}
