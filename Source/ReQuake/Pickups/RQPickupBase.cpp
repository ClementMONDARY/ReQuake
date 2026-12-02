#include "Pickups/RQPickupBase.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Interfaces/RQPickupCollector.h"
#include "TimerManager.h"

ARQPickupBase::ARQPickupBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(60.f);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	SetRootComponent(Trigger);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARQPickupBase::BeginPlay()
{
	Super::BeginPlay();

	MeshBaseLocation = Mesh->GetRelativeLocation();
	Trigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ARQPickupBase::OnTriggerBeginOverlap);

	SetAvailable(bAvailableAtRoundStart);
}

void ARQPickupBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

void ARQPickupBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimationTime += DeltaSeconds;
	Mesh->SetRelativeLocation(MeshBaseLocation + FVector(0.f, 0.f, FMath::Sin(AnimationTime * BobSpeed) * BobAmplitude));
	Mesh->AddLocalRotation(FRotator(0.f, RotationSpeed * DeltaSeconds, 0.f));
}

void ARQPickupBase::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryGiveTo(OtherActor);
}

bool ARQPickupBase::CanBePickedUp_Implementation(AActor* Collector) const
{
	return bIsAvailable && Collector != nullptr;
}

bool ARQPickupBase::TryGiveTo(AActor* Candidate)
{
	if (!HasAuthority() || !bIsAvailable)
	{
		return false;
	}

	IRQPickupCollector* Collector = Cast<IRQPickupCollector>(Candidate);
	if (!Collector || !CanBePickedUp(Candidate) || !ApplyTo(*Collector))
	{
		return false;
	}

	OnPickedUp(Candidate);
	SetAvailable(false);

	if (RespawnDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &ARQPickupBase::Respawn, RespawnDelay, false);
	}
	return true;
}

void ARQPickupBase::SetAvailable(bool bNewAvailable)
{
	bIsAvailable = bNewAvailable;
	Mesh->SetVisibility(bNewAvailable);

	SetActorTickEnabled(bNewAvailable);
}

void ARQPickupBase::Respawn()
{
	SetAvailable(true);

	TArray<AActor*> OverlappingActors;
	Trigger->GetOverlappingActors(OverlappingActors);
	for (AActor* Candidate : OverlappingActors)
	{
		if (TryGiveTo(Candidate))
		{
			break;
		}
	}
}

void ARQPickupBase::ResetForNewRound()
{
	GetWorldTimerManager().ClearTimer(RespawnTimerHandle);
	AnimationTime = 0.f;
	Mesh->SetRelativeLocation(MeshBaseLocation);
	SetAvailable(bAvailableAtRoundStart);
}
