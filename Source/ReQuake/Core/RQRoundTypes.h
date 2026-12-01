#pragma once

#include "CoreMinimal.h"
#include "RQRoundTypes.generated.h"

/**
 * Round sub-state machine, only meaningful while the match (AGameMode::MatchState) is InProgress.
 * Kept separate from the engine MatchState so HasMatchStarted() / IsMatchInProgress() keep their native meaning.
 */
UENUM(BlueprintType)
enum class ERQRoundPhase : uint8
{
	None,
	Countdown,	// Players spawned, movement locked.
	Playing,	// Fight.
	RoundOver	// Winner announced, waiting for the next round.
};
