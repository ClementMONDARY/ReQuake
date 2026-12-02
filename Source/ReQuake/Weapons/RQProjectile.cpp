#include "Weapons/RQProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ReQuake.h"

ARQProjectile::ARQProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(8.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
	Collision->CanCharacterStepUpOn = ECB_No;
	SetRootComponent(Collision);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 2500.f;
	Movement->MaxSpeed = 2500.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
	Movement->ProjectileGravityScale = 0.f;

	InitialLifeSpan = 5.f;
}

void ARQProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (APawn* ShooterPawn = GetInstigator())
	{
		Collision->IgnoreActorWhenMoving(ShooterPawn, true);
	}

	Collision->OnComponentHit.AddUniqueDynamic(this, &ARQProjectile::OnProjectileHit);

	if (!DamageTypeClass)
	{
		UE_LOG(LogReQuake, Warning, TEXT("%s has no DamageTypeClass: the default UDamageType (mass-scaled knockback) will be used."), *GetClass()->GetName());
	}
}

void ARQProjectile::ResetForNewRound()
{
	Destroy();
}

void ARQProjectile::OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	Explode(Hit.ImpactPoint + Hit.ImpactNormal * 10.f);
}

void ARQProjectile::Explode(const FVector& Location)
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;

	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (HasAuthority())
	{
		const TArray<AActor*> IgnoredActors;
		UGameplayStatics::ApplyRadialDamageWithFalloff(this, BaseDamage, MinimumDamage, Location, InnerRadius, OuterRadius, DamageFalloff,
			DamageTypeClass, IgnoredActors, this, GetInstigatorController(), ECC_Visibility);
	}

	OnExploded(Location);

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugExplosion)
	{
		DrawDebugSphere(GetWorld(), Location, InnerRadius, 12, FColor::Red, false, 0.5f);
		DrawDebugSphere(GetWorld(), Location, OuterRadius, 16, FColor::Orange, false, 0.5f);
	}
#endif

	Destroy();
}
