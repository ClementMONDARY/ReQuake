#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RQWeapon.generated.h"

class UStaticMeshComponent;

/**
 * Base weapon: an actor attached to its owner's first-person camera, only visible to that owner.
 * Handles the fire rate and the aim; subclasses only implement the shot itself (hitscan or projectile).
 */
UCLASS(Abstract)
class REQUAKE_API ARQWeapon : public AActor
{
	GENERATED_BODY()

public:
	ARQWeapon();

	bool TryFire();

	void SetEquipped(bool bEquipped);

	UFUNCTION(BlueprintPure, Category = "ReQuake|Weapon")
	FText GetDisplayName() const { return DisplayName; }

	/** Placement relative to the first-person camera. */
	FTransform GetViewTransform() const { return FTransform(ViewRotationOffset, ViewLocationOffset); }

protected:
	/**
	 * The actual shot, from the owner's point of view. PURE_VIRTUAL instead of "= 0":
	 * UObject classes must stay instantiable (the engine builds a Class Default Object even for abstract classes).
	 */
	virtual void FireShot(const FVector& ViewLocation, const FVector& ViewDirection) PURE_VIRTUAL(ARQWeapon::FireShot, );

	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|Weapon")
	void OnFired();

	AController* GetOwnerController() const;
	FVector GetMuzzleLocation() const;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Weapon")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Weapon")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Weapon")
	TObjectPtr<USceneComponent> Muzzle;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon")
	FText DisplayName;

	/** Minimum delay between two shots. Holding the fire button fires at this rate. */
	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon", meta = (ClampMin = "0.05", Units = "Seconds"))
	float FireInterval = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon|View")
	FVector ViewLocationOffset = FVector(40.f, 18.f, -22.f);

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon|View")
	FRotator ViewRotationOffset = FRotator::ZeroRotator;

private:
	double NextFireTime = 0.0;
};
