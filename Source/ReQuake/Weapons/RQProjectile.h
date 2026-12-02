#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/RQResettable.h"
#include "RQProjectile.generated.h"

class UDamageType;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * Rocket: flies straight, explodes on the first blocking hit and deals radial damage with falloff.
 * The shooter is not excluded from the explosion: self damage (reduced by the character) enables rocket jumps.
 */
UCLASS(Abstract)
class REQUAKE_API ARQProjectile : public AActor, public IRQResettable
{
	GENERATED_BODY()

public:
	ARQProjectile();

	/** Rockets still in flight when a round ends are removed: the new round starts clean. */
	virtual void ResetForNewRound() override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

	void Explode(const FVector& Location);

	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|Projectile")
	void OnExploded(const FVector& Location);

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Damage", meta = (ClampMin = "0"))
	float BaseDamage = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Damage", meta = (ClampMin = "0"))
	float MinimumDamage = 10.f;

	/** Full damage inside this radius. */
	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Damage", meta = (ClampMin = "0", Units = "Centimeters"))
	float InnerRadius = 60.f;

	/** No damage beyond this radius. */
	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Damage", meta = (ClampMin = "0", Units = "Centimeters"))
	float OuterRadius = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Damage", meta = (ClampMin = "0"))
	float DamageFalloff = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Damage")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Projectile|Debug")
	bool bDrawDebugExplosion = true;

private:
	bool bExploded = false;
};
