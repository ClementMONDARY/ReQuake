#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RQPickupCollector.generated.h"

class ARQWeapon;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class URQPickupCollector : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything that can collect arena pickups. Pickups only talk to this contract, never to a concrete character class.
 * Each function returns true when the pickup was actually used (and must therefore be consumed).
 */
class REQUAKE_API IRQPickupCollector
{
	GENERATED_BODY()

public:
	virtual bool ReceiveHealth(float Amount) = 0;
	virtual bool ReceiveArmor(float Amount) = 0;
	virtual bool ReceiveWeapon(TSubclassOf<ARQWeapon> WeaponClass) = 0;
};
