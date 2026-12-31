#include "CLGameState.h"
#include "Net/UnrealNetwork.h"

ACLGameState::ACLGameState()
{
    bReplicates = true;
}

void ACLGameState::PushKillFeed(const FString& Line)
{
    if (!HasAuthority()) return;
    KillFeed.Insert(Line, 0);
    if (KillFeed.Num() > 5) KillFeed.SetNum(5);
}

void ACLGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ACLGameState, Phase);
    DOREPLIFETIME(ACLGameState, ActiveMode);
    DOREPLIFETIME(ACLGameState, CTPoints);
    DOREPLIFETIME(ACLGameState, TRPoints);
    DOREPLIFETIME(ACLGameState, TargetPoints);
    DOREPLIFETIME(ACLGameState, MatchTimeRemaining);
    DOREPLIFETIME(ACLGameState, BombTimeRemaining);
    DOREPLIFETIME(ACLGameState, bBombPlanted);
    DOREPLIFETIME(ACLGameState, BombSiteIndex);
    DOREPLIFETIME(ACLGameState, WinnerBanner);
    DOREPLIFETIME(ACLGameState, KillFeed);
}
