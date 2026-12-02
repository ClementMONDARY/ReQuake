#include "Core/RQGameInstance.h"

#include "ReQuake.h"

void URQGameInstance::RecordMatchWin(int32 PlayerSlot)
{
	++MatchesPlayed;

	if (PlayerSlot >= 0)
	{
		if (!MatchesWonBySlot.IsValidIndex(PlayerSlot))
		{
			MatchesWonBySlot.SetNumZeroed(PlayerSlot + 1);
		}
		++MatchesWonBySlot[PlayerSlot];
	}

	UE_LOG(LogReQuake, Log, TEXT("Session: match %d won by player %d."), MatchesPlayed, PlayerSlot);
}

int32 URQGameInstance::GetMatchesWon(int32 PlayerSlot) const
{
	return MatchesWonBySlot.IsValidIndex(PlayerSlot) ? MatchesWonBySlot[PlayerSlot] : 0;
}
