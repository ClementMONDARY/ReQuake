#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "RQGameInstance.generated.h"

/**
 * Lives for the whole program: the only place where data survives RestartGame(),
 * which recreates the GameMode, the GameState and every PlayerState.
 * Holds the session score (matches won by each player across rematches).
 */
UCLASS()
class REQUAKE_API URQGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Records a match victory. INDEX_NONE still counts the match as played. */
	void RecordMatchWin(int32 PlayerSlot);

	UFUNCTION(BlueprintPure, Category = "ReQuake|Session")
	int32 GetMatchesWon(int32 PlayerSlot) const;

	UFUNCTION(BlueprintPure, Category = "ReQuake|Session")
	int32 GetMatchesPlayed() const { return MatchesPlayed; }

private:
	TArray<int32> MatchesWonBySlot;
	int32 MatchesPlayed = 0;
};
