#include "Arena/RQArenaSubsystem.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/RQResettable.h"
#include "ReQuake.h"

void URQArenaSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UWorld* World = GetWorld())
	{
		ActorSpawnedHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &URQArenaSubsystem::HandleActorSpawned));
	}
}

void URQArenaSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
	}
	ResettableActors.Reset();

	Super::Deinitialize();
}

bool URQArenaSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URQArenaSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Actors placed in the level are loaded, not spawned: the spawn event never fires for them.
	for (TActorIterator<AActor> It(&InWorld); It; ++It)
	{
		TryRegister(*It);
	}

	UE_LOG(LogReQuake, Log, TEXT("Arena subsystem: %d resettable element(s) found in the level."), ResettableActors.Num());
}

void URQArenaSubsystem::HandleActorSpawned(AActor* SpawnedActor)
{
	TryRegister(SpawnedActor);
}

void URQArenaSubsystem::TryRegister(AActor* Actor)
{
	// Implementing the interface is the opt-in contract, checked at compile time on the actor's side.
	if (Actor && Actor->Implements<URQResettable>())
	{
		ResettableActors.AddUnique(Actor);
	}
}

int32 URQArenaSubsystem::ResetArena()
{
	// Destroyed actors (rockets that exploded...) leave invalid weak pointers behind: compact first.
	ResettableActors.RemoveAll([](const TWeakObjectPtr<AActor>& Entry) { return !Entry.IsValid(); });

	// Iterate over a copy: resetting may destroy actors (rockets in flight) or spawn new ones, which modifies the registry.
	const TArray<TWeakObjectPtr<AActor>> Snapshot = ResettableActors;

	int32 ResetCount = 0;
	for (const TWeakObjectPtr<AActor>& Entry : Snapshot)
	{
		if (IRQResettable* Resettable = Cast<IRQResettable>(Entry.Get()))
		{
			Resettable->ResetForNewRound();
			++ResetCount;
		}
	}

	UE_LOG(LogReQuake, Log, TEXT("Arena reset: %d element(s)."), ResetCount);
	return ResetCount;
}
