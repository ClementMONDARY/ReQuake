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
	if (Actor && Actor->Implements<URQResettable>())
	{
		ResettableActors.AddUnique(Actor);
	}
}

int32 URQArenaSubsystem::ResetArena()
{
	ResettableActors.RemoveAll([](const TWeakObjectPtr<AActor>& Entry) { return !Entry.IsValid(); });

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
