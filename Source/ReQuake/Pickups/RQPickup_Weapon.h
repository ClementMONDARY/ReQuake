#pragma once

#include "CoreMinimal.h"
#include "Pickups/RQPickupBase.h"
#include "RQPickup_Weapon.generated.h"

class ARQWeapon;

UCLASS(Abstract)
class REQUAKE_API ARQPickup_Weapon : public ARQPickupBase
{
	GENERATED_BODY()

protected:
	virtual bool ApplyTo(IRQPickupCollector& Collector) override;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Pickup")
	TSubclassOf<ARQWeapon> WeaponClass;
};
