#include "Core/RQPlayerState.h"

#include "Core/RQGameState.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

void ARQPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ARQPlayerState, PlayerSlot);
	DOREPLIFETIME(ARQPlayerState, RoundsWon);
	DOREPLIFETIME(ARQPlayerState, Kills);
}

void ARQPlayerState::SetPlayerSlot(int32 NewSlot)
{
	PlayerSlot = NewSlot;
}

void ARQPlayerState::AddRoundWin()
{
	++RoundsWon;
	OnRep_MatchStats();
}

void ARQPlayerState::AddKill()
{
	++Kills;
	OnRep_MatchStats();
}

void ARQPlayerState::OnRep_MatchStats()
{
	NotifyMatchStatsChanged();
}

void ARQPlayerState::NotifyMatchStatsChanged() const
{
	if (ARQGameState* RQGameState = GetWorld() ? GetWorld()->GetGameState<ARQGameState>() : nullptr)
	{
		RQGameState->BroadcastScoreChanged();
	}
}
