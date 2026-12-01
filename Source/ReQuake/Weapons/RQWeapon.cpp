#include "Weapons/RQWeapon.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

ARQWeapon::ARQWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetOnlyOwnerSee(true);
	Mesh->SetCastShadow(false);

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(Mesh);
}

bool ARQWeapon::TryFire()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextFireTime)
	{
		return false;
	}

	AController* OwnerController = GetOwnerController();
	if (!OwnerController)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	OwnerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	NextFireTime = Now + FireInterval;
	FireShot(ViewLocation, ViewRotation.Vector());
	OnFired();
	return true;
}

void ARQWeapon::SetEquipped(bool bEquipped)
{
	SetActorHiddenInGame(!bEquipped);
}

AController* ARQWeapon::GetOwnerController() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	return OwnerPawn ? OwnerPawn->GetController() : nullptr;
}

FVector ARQWeapon::GetMuzzleLocation() const
{
	return Muzzle->GetComponentLocation();
}
