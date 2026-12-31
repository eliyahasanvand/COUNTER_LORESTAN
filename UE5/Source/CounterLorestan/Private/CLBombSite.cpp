#include "CLBombSite.h"
#include "CLCharacter.h"
#include "CLGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

ACLBombSite::ACLBombSite()
{
    PrimaryActorTick.bCanEverTick = true;
    Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("SiteTrigger"));
    SetRootComponent(Trigger);
    Trigger->InitSphereRadius(320.f);
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SiteMarker"));
    Marker->SetupAttachment(Trigger);
    Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACLBombSite::BeginPlay()
{
    Super::BeginPlay();
}

bool ACLBombSite::Plant(ACLCharacter* Planter)
{
    if (bPlanted || !Planter || Planter->GetTeam() != ECLTeam::TR) return false;
    bPlanted = true;
    DefuseProgress = 0.f;
    if (ACLGameMode* GM = GetWorld() ? Cast<ACLGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
    {
        GM->HandleUseObjective(Planter);
    }
    return true;
}

bool ACLBombSite::Defuse(ACLCharacter* Defuser)
{
    if (!bPlanted || !Defuser || Defuser->GetTeam() != ECLTeam::CT) return false;
    DefuseProgress += GetWorld()->GetDeltaSeconds();
    if (DefuseProgress >= 4.f)
    {
        bPlanted = false;
        if (ACLGameMode* GM = GetWorld() ? Cast<ACLGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
        {
            GM->EndMatch(TEXT("تیم CT بمب را خنثی کرد"));
        }
        return true;
    }
    return false;
}

void ACLBombSite::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!bPlanted) return;
    TArray<AActor*> Overlapping;
    Trigger->GetOverlappingActors(Overlapping, ACLCharacter::StaticClass());
    for (AActor* A : Overlapping)
    {
        if (ACLCharacter* C = Cast<ACLCharacter>(A))
        {
            if (C->GetTeam() == ECLTeam::CT) Defuse(C);
        }
    }
}
