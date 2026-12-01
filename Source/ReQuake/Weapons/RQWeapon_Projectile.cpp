#include "Weapons/RQWeapon_Projectile.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "ReQuake.h"
#include "Weapons/RQProjectile.h"

void ARQWeapon_Projectile::FireShot(const FVector& ViewLocation, const FVector& ViewDirection)
{
	if (!HasAuthority() || !ProjectileClass)
	{
		return;
	}

	const FVector AimTraceEnd = ViewLocation + ViewDirection * AimTraceRange;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RQProjectileAim), false, GetOwner());
	QueryParams.AddIgnoredActor(this);

	FHitResult Hit;
	const FVector AimPoint = GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, AimTraceEnd, RQ_TRACE_WEAPON, QueryParams) ? Hit.ImpactPoint : AimTraceEnd;

	const FVector SpawnLocation = GetMuzzleLocation();
	const FRotator SpawnRotation = (AimPoint - SpawnLocation).Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Cast<APawn>(GetOwner());
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	GetWorld()->SpawnActor<ARQProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
}
