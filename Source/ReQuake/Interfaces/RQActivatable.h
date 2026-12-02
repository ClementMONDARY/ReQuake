#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RQActivatable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class URQActivatable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything an arena trigger (switch, pressure plate...) can turn on and off.
 * The trigger never knows what it drives: a door today, a moving platform or a jump pad tomorrow.
 */
class REQUAKE_API IRQActivatable
{
	GENERATED_BODY()

public:
	/** Server-only. ActivationInstigator = the actor that caused the activation (may be null). */
	virtual void SetActivated(bool bActivated, AActor* ActivationInstigator) = 0;
};
