#pragma once

#include "CoreMinimal.h"
#include "Pickups/RQPickupBase.h"
#include "RQPickup_Vitals.generated.h"

UENUM(BlueprintType)
enum class ERQVitalType : uint8
{
	Health,
	Armor
};

/** Health or armor pickup. Not consumed when the collector is already full. */
UCLASS(Abstract)
class REQUAKE_API ARQPickup_Vitals : public ARQPickupBase
{
	GENERATED_BODY()

protected:
	virtual bool ApplyTo(IRQPickupCollector& Collector) override;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Pickup")
	ERQVitalType VitalType = ERQVitalType::Health;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Pickup", meta = (ClampMin = "1"))
	float Amount = 25.f;
};
