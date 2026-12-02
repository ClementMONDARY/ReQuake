#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/RQResettable.h"
#include "RQPowerCore.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Broadcast when the power surge starts or ends. Activator = the pawn that triggered it (null when it ends). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRQPowerSurgeSignature, bool, bSurgeActive, AActor*, Activator);

/**
 * Central arena pylon. A player entering its Trigger Box starts a power surge for a limited time.
 * The core does not know who reacts: it only broadcasts OnPowerSurgeChanged. Lights and materials subscribe to it today,
 * any other arena element could subscribe tomorrow without touching this class.
 */
UCLASS(Abstract)
class REQUAKE_API ARQPowerCore : public AActor, public IRQResettable
{
	GENERATED_BODY()

public:
	ARQPowerCore();

	UFUNCTION(BlueprintPure, Category = "ReQuake|PowerCore")
	bool IsSurgeActive() const { return bSurgeActive; }

	// IRQResettable
	virtual void ResetForNewRound() override;

	/** The C++ delegate. Dynamic + BlueprintAssignable: C++ actors and Blueprints can both listen. */
	UPROPERTY(BlueprintAssignable, Category = "ReQuake|PowerCore")
	FRQPowerSurgeSignature OnPowerSurgeChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Cosmetic hook for the Blueprint child (the pylon's own glow, sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|PowerCore")
	void OnSurgeStateChanged(bool bActive);

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|PowerCore")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|PowerCore")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "ReQuake|PowerCore", meta = (ClampMin = "0.5", Units = "Seconds"))
	float SurgeDuration = 10.f;

private:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SetSurgeActive(bool bNewActive, AActor* Activator);
	void EndSurge();

	bool bSurgeActive = false;
	FTimerHandle SurgeTimerHandle;
};
