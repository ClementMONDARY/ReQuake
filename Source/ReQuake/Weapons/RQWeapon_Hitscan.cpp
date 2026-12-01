#include "Weapons/RQWeapon_Hitscan.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "ReQuake.h"

void ARQWeapon_Hitscan::FireShot(const FVector& ViewLocation, const FVector& ViewDirection)
{
	const FVector TraceEnd = ViewLocation + ViewDirection * Range;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RQHitscan), true, GetOwner());
	QueryParams.AddIgnoredActor(this);

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, RQ_TRACE_WEAPON, QueryParams);

	if (bHit && Hit.GetActor() && HasAuthority())
	{
		if (!DamageTypeClass)
		{
			UE_LOG(LogReQuake, Warning, TEXT("%s has no DamageTypeClass: the default UDamageType (mass-scaled knockback) will be used."), *GetClass()->GetName());
		}

		UGameplayStatics::ApplyPointDamage(Hit.GetActor(), Damage, ViewDirection, Hit, GetOwnerController(), this, DamageTypeClass);
	}

	const FVector BeamEnd = bHit ? Hit.ImpactPoint : TraceEnd;
	OnTraceFired(GetMuzzleLocation(), BeamEnd, bHit);

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugBeam)
	{
		DrawDebugLine(GetWorld(), GetMuzzleLocation(), BeamEnd, FColor::Cyan, false, 0.4f, 0, 1.5f);
	}
#endif
}
