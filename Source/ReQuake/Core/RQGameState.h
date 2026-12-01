#pragma once

#include "CoreMinimal.h"
#include "Core/RQRoundTypes.h"
#include "GameFramework/GameState.h"
#include "RQGameState.generated.h"

class ARQPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRQRoundPhaseChangedSignature, ERQRoundPhase, NewPhase, int32, RoundNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRQScoreChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRQMatchEndedSignature, ARQPlayerState*, Winner);

/**
 * Public, replicated view of the match: what every player is allowed to know.
 * The GameMode (server only) decides, the GameState publishes.
 */
UCLASS()
class REQUAKE_API ARQGameState : public AGameState
{
	GENERATED_BODY()

public:
	void SetRoundPhase(ERQRoundPhase NewPhase, int32 NewRoundNumber, double NewPhaseEndServerTime, ARQPlayerState* NewRoundWinner);
	void SetMatchWinner(ARQPlayerState* NewMatchWinner);

	void BroadcastScoreChanged();

	UFUNCTION(BlueprintPure, Category = "ReQuake|Round")
	ERQRoundPhase GetRoundPhase() const { return RoundPhase; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Round")
	int32 GetRoundNumber() const { return RoundNumber; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Round")
	ARQPlayerState* GetRoundWinner() const { return RoundWinner; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Match")
	ARQPlayerState* GetMatchWinner() const { return MatchWinner; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Round")
	float GetPhaseTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "ReQuake|Match")
	ARQPlayerState* FindOpponentOf(const APlayerState* PlayerState) const;

	// --- Events ---
	UPROPERTY(BlueprintAssignable, Category = "ReQuake|Events")
	FRQRoundPhaseChangedSignature OnRoundPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "ReQuake|Events")
	FRQScoreChangedSignature OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "ReQuake|Events")
	FRQMatchEndedSignature OnMatchEnded;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void HandleMatchHasEnded() override;

	UFUNCTION()
	void OnRep_RoundPhase();

	UPROPERTY(ReplicatedUsing = OnRep_RoundPhase)
	ERQRoundPhase RoundPhase = ERQRoundPhase::None;

	UPROPERTY(Replicated)
	int32 RoundNumber = 0;

	UPROPERTY(Replicated)
	double PhaseEndServerTime = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<ARQPlayerState> RoundWinner;

	UPROPERTY(Replicated)
	TObjectPtr<ARQPlayerState> MatchWinner;
};
