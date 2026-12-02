#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/RQResettable.h"
#include "RQPickupBase.generated.h"

class IRQPickupCollector;
class USphereComponent;
class UStaticMeshComponent;

/**
 * Arena pickup: collected on overlap by any IRQPickupCollector, reappears after a delay (Timer),
 * and goes back to its initial state at every round (IRQResettable).
 * The floating animation ticks only while the pickup is visible.
 */
UCLASS(Abstract)
class REQUAKE_API ARQPickupBase : public AActor, public IRQResettable
{
	GENERATED_BODY()

public:
	ARQPickupBase();

	virtual void Tick(float DeltaSeconds) override;

	// IRQResettable
	virtual void ResetForNewRound() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** What the pickup gives. Returns true if the collector actually used it. */
	virtual bool ApplyTo(IRQPickupCollector& Collector) PURE_VIRTUAL(ARQPickupBase::ApplyTo, return false;);

	/** Native rule with a Blueprint override point (e.g. a pickup reserved to one player in a game mode variant). */
	UFUNCTION(BlueprintNativeEvent, Category = "ReQuake|Pickup")
	bool CanBePickedUp(AActor* Collector) const;
	virtual bool CanBePickedUp_Implementation(AActor* Collector) const;

	/** Cosmetic hook for the Blueprint child (sound, particles). */
	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|Pickup")
	void OnPickedUp(AActor* Collector);

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Pickup")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Delay before the pickup reappears once collected. 0 = never during this round. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|Pickup", meta = (ClampMin = "0", Units = "Seconds"))
	float RespawnDelay = 20.f;

	/** Some pickups may be enabled later in the round by an arena event. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|Pickup")
	bool bAvailableAtRoundStart = true;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Pickup|Animation", meta = (Units = "Centimeters"))
	float BobAmplitude = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Pickup|Animation")
	float BobSpeed = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Pickup|Animation")
	float RotationSpeed = 90.f;

private:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool TryGiveTo(AActor* Candidate);
	void SetAvailable(bool bNewAvailable);
	void Respawn();

	bool bIsAvailable = false;
	float AnimationTime = 0.f;
	FVector MeshBaseLocation = FVector::ZeroVector;
	FTimerHandle RespawnTimerHandle;
};
