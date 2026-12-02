#include "Pickups/RQPickup_Vitals.h"

#include "Interfaces/RQPickupCollector.h"

bool ARQPickup_Vitals::ApplyTo(IRQPickupCollector& Collector)
{
	return VitalType == ERQVitalType::Health ? Collector.ReceiveHealth(Amount) : Collector.ReceiveArmor(Amount);
}
