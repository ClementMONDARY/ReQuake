#include "Pickups/RQPickup_Weapon.h"

#include "Interfaces/RQPickupCollector.h"
#include "Weapons/RQWeapon.h"

bool ARQPickup_Weapon::ApplyTo(IRQPickupCollector& Collector)
{
	return WeaponClass && Collector.ReceiveWeapon(WeaponClass);
}
