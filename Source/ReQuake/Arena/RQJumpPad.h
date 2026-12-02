#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RQJumpPad.generated.h"

class UBoxComponent;
class USplineComponent;
class UStaticMeshComponent;

/**
 * Launches characters so that they land on a target point.
 * The target is a draggable 3D widget, and the resulting trajectory is previewed in the editor
 * (PostEditChangeProperty / PostEditMove, editor-only spline): level designers tune jumps without pressing Play.
 */
UCLASS(Abstract)
class REQUAKE_API ARQJumpPad : public AActor
{
	GENERATED_BODY()

public:
	ARQJumpPad();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostEditMove(bool bFinished) override;
#endif

protected:
	virtual void BeginPlay() override;

	/**
	 * Called after a launch. The Blueprint child forwards it to the launched actor through the
	 * BPI_LaunchFeedback Blueprint interface (camera kick, sound...), a purely cosmetic contract.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|JumpPad")
	void OnActorLaunched(AActor* LaunchedActor, FVector LaunchVelocity);

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|JumpPad")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|JumpPad")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Landing point, relative to the pad. MakeEditWidget: draggable diamond in the level viewport. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|JumpPad", meta = (MakeEditWidget))
	FVector TargetLocation = FVector(1000.f, 0.f, 300.f);

	/** Arc shape: low values = flat and fast, high values = high and slow. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|JumpPad", meta = (ClampMin = "0.05", ClampMax = "0.95"))
	float ArcParam = 0.5f;

	/** Gravity scale assumed by the editor preview (must match the character's CharacterMovement GravityScale). */
	UPROPERTY(EditAnywhere, Category = "ReQuake|JumpPad|Preview", meta = (ClampMin = "0.1"))
	float PreviewGravityScale = 1.5f;

	/** Capsule half height assumed by the editor preview: the launch and landing points are the capsule centre. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|JumpPad|Preview", meta = (ClampMin = "0"))
	float PreviewCapsuleHalfHeight = 90.f;

#if WITH_EDITORONLY_DATA
	/** Editor-only: stripped from cooked builds, it costs nothing at runtime. */
	UPROPERTY(VisibleAnywhere, Category = "ReQuake|JumpPad|Preview")
	TObjectPtr<USplineComponent> TrajectoryPreview;
#endif

private:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Velocity that brings a body from Start to the target point under the given gravity. */
	bool ComputeLaunchVelocity(const FVector& Start, float HalfHeight, float GravityZ, FVector& OutVelocity) const;

#if WITH_EDITOR
	void UpdateTrajectoryPreview();
#endif
};
