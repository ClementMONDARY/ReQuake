#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "RQGameMode.generated.h"

/**
 * Authoritative rules of a ReQuake 1v1 match.
 * The GameMode only exists on the server: clients never get an instance of it in a networked game.
 *
 * Phase 1 scope: default classes + local split-screen bootstrap.
 * Round orchestration (match state, round phases, scoring) is added in phase 2.
 */
UCLASS()
class REQUAKE_API ARQGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ARQGameMode();

protected:
	virtual void BeginPlay() override;

	/**
	 * Prototype-only: creates the missing local players so the 1v1 can be played in split-screen.
	 * In a networked build this stays disabled and the opponent joins through the regular Login/PostLogin flow.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Local Multiplayer")
	bool bCreateLocalOpponent = true;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Local Multiplayer", meta = (ClampMin = "1", ClampMax = "4", EditCondition = "bCreateLocalOpponent"))
	int32 RequiredLocalPlayers = 2;

private:
	void CreateMissingLocalPlayers();
};
