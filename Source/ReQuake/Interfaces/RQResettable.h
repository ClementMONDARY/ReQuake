#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RQResettable.generated.h"

/** Reflection side of the interface (required by Unreal, never used directly). */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class URQResettable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Contract of every arena element that must go back to its initial state between two rounds.
 * Implementing it is enough: URQArenaSubsystem discovers implementers automatically.
 */
class REQUAKE_API IRQResettable
{
	GENERATED_BODY()

public:
	/** Server-only. Called by URQArenaSubsystem at the start of every round, before the players respawn. */
	virtual void ResetForNewRound() = 0;
};
