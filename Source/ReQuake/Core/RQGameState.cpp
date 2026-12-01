#include "Core/RQGameState.h"

#include "Core/RQPlayerState.h"
#include "Net/UnrealNetwork.h"

void ARQGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ARQGameState, RoundPhase);
	DOREPLIFETIME(ARQGameState, RoundNumber);
	DOREPLIFETIME(ARQGameState, PhaseEndServerTime);
	DOREPLIFETIME(ARQGameState, RoundWinner);
	DOREPLIFETIME(ARQGameState, MatchWinner);
}

void ARQGameState::SetRoundPhase(ERQRoundPhase NewPhase, int32 NewRoundNumber, double NewPhaseEndServerTime, ARQPlayerState* NewRoundWinner)
{
	RoundNumber = NewRoundNumber;
	PhaseEndServerTime = NewPhaseEndServerTime;
	RoundWinner = NewRoundWinner;
	RoundPhase = NewPhase;

	OnRep_RoundPhase();
}

void ARQGameState::SetMatchWinner(ARQPlayerState* NewMatchWinner)
{
	MatchWinner = NewMatchWinner;
}

void ARQGameState::BroadcastScoreChanged()
{
	OnScoreChanged.Broadcast();
}

float ARQGameState::GetPhaseTimeRemaining() const
{
	return static_cast<float>(FMath::Max(0.0, PhaseEndServerTime - GetServerWorldTimeSeconds()));
}

ARQPlayerState* ARQGameState::FindOpponentOf(const APlayerState* PlayerState) const
{
	for (APlayerState* Candidate : PlayerArray)
	{
		if (Candidate && Candidate != PlayerState)
		{
			if (ARQPlayerState* RQCandidate = Cast<ARQPlayerState>(Candidate))
			{
				return RQCandidate;
			}
		}
	}
	return nullptr;
}

void ARQGameState::HandleMatchHasEnded()
{
	Super::HandleMatchHasEnded();
	OnMatchEnded.Broadcast(MatchWinner);
}

void ARQGameState::OnRep_RoundPhase()
{
	OnRoundPhaseChanged.Broadcast(RoundPhase, RoundNumber);
}
