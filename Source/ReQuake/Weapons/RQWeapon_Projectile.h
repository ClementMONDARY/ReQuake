#pragma once

#include "CoreMinimal.h"
#include "Weapons/RQWeapon.h"
#include "RQWeapon_Projectile.generated.h"

class ARQProjectile;

UCLASS(Abstract)
class REQUAKE_API ARQWeapon_Projectile : public ARQWeapon
{
	GENERATED_BODY()

protected:
	virtual void FireShot(const FVector& ViewLocation, const FVector& ViewDirection) override;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon")
	TSubclassOf<ARQProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon", meta = (ClampMin = "100", Units = "Centimeters"))
	float AimTraceRange = 20000.f;
};
