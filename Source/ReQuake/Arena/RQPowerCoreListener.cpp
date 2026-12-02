#include "Arena/RQPowerCoreListener.h"

#include "Arena/RQPowerCore.h"
#include "ReQuake.h"

ARQPowerCoreListener::ARQPowerCoreListener()
{
	// Purely event driven: the delegate wakes the listener up, it never polls the core.
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

void ARQPowerCoreListener::BeginPlay()
{
	Super::BeginPlay();

	if (PowerCore)
	{
		PowerCore->OnPowerSurgeChanged.AddUniqueDynamic(this, &ARQPowerCoreListener::HandlePowerSurgeChanged);
	}
	else
	{
		UE_LOG(LogReQuake, Warning, TEXT("%s has no PowerCore assigned: it will never react."), *GetName());
	}

	ApplySurgeState(false);
}

void ARQPowerCoreListener::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The core may outlive this listener: never leave a dangling subscription behind.
	if (PowerCore)
	{
		PowerCore->OnPowerSurgeChanged.RemoveDynamic(this, &ARQPowerCoreListener::HandlePowerSurgeChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void ARQPowerCoreListener::HandlePowerSurgeChanged(bool bSurgeActive, AActor* Activator)
{
	ApplySurgeState(bSurgeActive);
}

void ARQPowerCoreListener::ResetForNewRound()
{
	ApplySurgeState(false);
}
