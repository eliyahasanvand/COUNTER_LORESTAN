#include "CLPlayerState.h"
#include "Net/UnrealNetwork.h"

ACLPlayerState::ACLPlayerState()
{
    bReplicates = true;
}

void ACLPlayerState::AddKill(int32 Points)
{
    if (!HasAuthority()) return;
    Kills++;
    Score += Points;
}

void ACLPlayerState::AddDeath()
{
    if (!HasAuthority()) return;
    Deaths++;
}

void ACLPlayerState::ResetRoundStats()
{
    if (!HasAuthority()) return;
    Kills = 0;
    Deaths = 0;
    Score = 0;
}

void ACLPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ACLPlayerState, Team);
    DOREPLIFETIME(ACLPlayerState, Kills);
    DOREPLIFETIME(ACLPlayerState, Deaths);
    DOREPLIFETIME(ACLPlayerState, Score);
    DOREPLIFETIME(ACLPlayerState, bIsBot);
}
