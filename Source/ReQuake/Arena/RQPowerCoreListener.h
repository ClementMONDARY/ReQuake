#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/RQResettable.h"
#include "RQPowerCoreListener.generated.h"

class ARQPowerCore;

/**
 * Base of every arena element reacting to a Power Core. Handles the subscription lifecycle
 * (bind in BeginPlay, unbind in EndPlay); children only decide how they look during a surge.
 */
UCLASS(Abstract)
class REQUAKE_API ARQPowerCoreListener : public AActor, public IRQResettable
{
	GENERATED_BODY()

public:
	ARQPowerCoreListener();

	// IRQResettable
	virtual void ResetForNewRound() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Visual state of the element. Implemented by each listener type. */
	virtual void ApplySurgeState(bool bSurgeActive) PURE_VIRTUAL(ARQPowerCoreListener::ApplySurgeState, );

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|PowerCore")
	TObjectPtr<USceneComponent> SceneRoot;

	/** The Power Core this element listens to, picked in the level. Without it, the element has nothing to react to. */
	UPROPERTY(EditInstanceOnly, Category = "ReQuake|PowerCore")
	TObjectPtr<ARQPowerCore> PowerCore;

private:
	UFUNCTION()
	void HandlePowerSurgeChanged(bool bSurgeActive, AActor* Activator);
};
