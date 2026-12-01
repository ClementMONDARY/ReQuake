#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "RQPlayerState.generated.h"

/**
 * Per-player match data. Survives the Pawn (destroyed every round) and is replicated to every client,
 * so both players can display each other's score.
 */
UCLASS()
class REQUAKE_API ARQPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "ReQuake|Match")
	int32 GetPlayerSlot() const { return PlayerSlot; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Match")
	int32 GetRoundsWon() const { return RoundsWon; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Match")
	int32 GetKills() const { return Kills; }

	void SetPlayerSlot(int32 NewSlot);
	void AddRoundWin();
	void AddKill();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION()
	void OnRep_MatchStats();

	UPROPERTY(Replicated)
	int32 PlayerSlot = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_MatchStats)
	int32 RoundsWon = 0;

	UPROPERTY(ReplicatedUsing = OnRep_MatchStats)
	int32 Kills = 0;

private:
	void NotifyMatchStatsChanged() const;
};
