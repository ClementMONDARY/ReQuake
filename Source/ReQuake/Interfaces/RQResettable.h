#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RQResettable.generated.h"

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
	virtual void ResetForNewRound() = 0;
};
