#include "Arena/RQDoor.h"

#include "Components/StaticMeshComponent.h"

ARQDoor::ARQDoor()
{
	// Conditional tick: enabled only while the door moves (see SetActivated / Tick).
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ARQDoor::BeginPlay()
{
	Super::BeginPlay();
	ClosedLocation = Mesh->GetRelativeLocation();
}

void ARQDoor::SetActivated(bool bActivated, AActor* ActivationInstigator)
{
	const float NewTarget = bActivated ? 1.f : 0.f;
	if (FMath::IsNearlyEqual(NewTarget, TargetAlpha))
	{
		return;
	}

	TargetAlpha = NewTarget;
	SetActorTickEnabled(true);
	OnDoorMovementStarted(bActivated);
}

void ARQDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CurrentAlpha = FMath::FInterpConstantTo(CurrentAlpha, TargetAlpha, DeltaSeconds, 1.f / MoveDuration);
	ApplyAlpha();

	if (FMath::IsNearlyEqual(CurrentAlpha, TargetAlpha))
	{
		// Destination reached: nothing left to do every frame.
		SetActorTickEnabled(false);
	}
}

void ARQDoor::ApplyAlpha()
{
	const float EasedAlpha = FMath::SmoothStep(0.f, 1.f, CurrentAlpha);
	Mesh->SetRelativeLocation(ClosedLocation + OpenOffset * EasedAlpha);
}

void ARQDoor::ResetForNewRound()
{
	CurrentAlpha = 0.f;
	TargetAlpha = 0.f;
	ApplyAlpha();
	SetActorTickEnabled(false);
}
