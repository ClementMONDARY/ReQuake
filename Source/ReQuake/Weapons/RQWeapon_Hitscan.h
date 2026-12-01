#pragma once

#include "CoreMinimal.h"
#include "Weapons/RQWeapon.h"
#include "RQWeapon_Hitscan.generated.h"

class UDamageType;

UCLASS(Abstract)
class REQUAKE_API ARQWeapon_Hitscan : public ARQWeapon
{
	GENERATED_BODY()

protected:
	virtual void FireShot(const FVector& ViewLocation, const FVector& ViewDirection) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|Weapon")
	void OnTraceFired(const FVector& BeamStart, const FVector& BeamEnd, bool bHit);

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon|Damage", meta = (ClampMin = "0"))
	float Damage = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon|Damage")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon", meta = (ClampMin = "100", Units = "Centimeters"))
	float Range = 20000.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon|Debug")
	bool bDrawDebugBeam = true;
};
