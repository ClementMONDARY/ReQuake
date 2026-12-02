#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/RQActivatable.h"
#include "Interfaces/RQResettable.h"
#include "RQDoor.generated.h"

class UStaticMeshComponent;

/**
 * Sliding door driven through IRQActivatable. Ticks only while it is moving: a closed or fully open door costs nothing.
 */
UCLASS(Abstract)
class REQUAKE_API ARQDoor : public AActor, public IRQActivatable, public IRQResettable
{
	GENERATED_BODY()

public:
	ARQDoor();

	virtual void Tick(float DeltaSeconds) override;

	// IRQActivatable
	virtual void SetActivated(bool bActivated, AActor* ActivationInstigator) override;

	// IRQResettable
	virtual void ResetForNewRound() override;

protected:
	virtual void BeginPlay() override;

	/** Cosmetic hook for the Blueprint child (sound when the door starts moving). */
	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|Door")
	void OnDoorMovementStarted(bool bOpening);

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Door")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Door")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Offset of the open position, relative to the closed one. MakeEditWidget: draggable in the level viewport. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|Door", meta = (MakeEditWidget))
	FVector OpenOffset = FVector(0.f, 0.f, 300.f);

	UPROPERTY(EditAnywhere, Category = "ReQuake|Door", meta = (ClampMin = "0.05", Units = "Seconds"))
	float MoveDuration = 0.6f;

private:
	void ApplyAlpha();

	FVector ClosedLocation = FVector::ZeroVector;
	float CurrentAlpha = 0.f;	// 0 = closed, 1 = open
	float TargetAlpha = 0.f;
};
