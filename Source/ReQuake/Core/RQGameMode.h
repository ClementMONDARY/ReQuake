#pragma once

#include "CoreMinimal.h"
#include "Core/RQRoundTypes.h"
#include "GameFramework/GameMode.h"
#include "RQGameMode.generated.h"

class ARQGameState;
class ARQPlayerState;
class URQHealthComponent;

/**
 * Authoritative rules of a ReQuake 1v1 match. Exists on the server only.
 *
 * Two nested state machines:
 *  - Match level: native AGameMode MatchState (WaitingToStart -> InProgress -> WaitingPostMatch).
 *  - Round level: ERQRoundPhase (Countdown -> Playing -> RoundOver), only while InProgress.
 *
 * The GameMode decides, the GameState publishes (see ARQGameState).
 */
UCLASS()
class REQUAKE_API ARQGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ARQGameMode();

	void NotifyPlayerKilled(AController* Victim, AController* Killer);

protected:
	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual bool ReadyToStartMatch_Implementation() override;
	virtual void HandleMatchHasStarted() override;
	virtual void HandleMatchHasEnded() override;
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	virtual ARQPlayerState* DetermineTimeoutWinner() const;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Match", meta = (ClampMin = "1"))
	int32 PlayersPerMatch = 2;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Match", meta = (ClampMin = "1"))
	int32 RoundsToWin = 3;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Match", meta = (ClampMin = "0.1", Units = "Seconds"))
	float CountdownDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Match", meta = (ClampMin = "1.0", Units = "Seconds"))
	float RoundDuration = 90.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Match", meta = (ClampMin = "0.1", Units = "Seconds"))
	float RoundOverDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Match", meta = (ClampMin = "0.1", Units = "Seconds"))
	float PostMatchDuration = 6.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Spawn")
	FName SpawnTagA = TEXT("Spawn_A");

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Spawn")
	FName SpawnTagB = TEXT("Spawn_B");

	/**
	 * Prototype-only: creates the missing local players so the 1v1 can be played in split-screen.
	 * In a networked build this stays disabled and the opponent joins through the regular Login/PostLogin flow.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Local Multiplayer")
	bool bCreateLocalOpponent = true;

private:
	void CreateMissingLocalPlayers();

	UFUNCTION()
	void HandlePawnDeath(URQHealthComponent* HealthComponent, AController* Killer);

	void EnterPhase(ERQRoundPhase NewPhase, ARQPlayerState* RoundWinner = nullptr);
	void OnPhaseTimerElapsed();
	void EndRound(ARQPlayerState* Winner);
	void StartNextRound();
	void FinishMatch(ARQPlayerState* Winner);
	void OnPostMatchTimerElapsed();

	void RespawnAllPlayers();
	void SetPlayersMovementLocked(bool bLocked);
	float GetPhaseDuration(ERQRoundPhase Phase) const;
	ARQGameState* GetRQGameState() const;

	ERQRoundPhase CurrentPhase = ERQRoundPhase::None;
	int32 CurrentRound = 0;
	int32 NextPlayerSlot = 0;
	FTimerHandle PhaseTimerHandle;
};
