#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RQArenaSubsystem.generated.h"

/**
 * Registry of the arena elements implementing IRQResettable.
 * Lives exactly as long as the world (the arena map): created with it, destroyed with it.
 *
 * Discovery is automatic: level actors are scanned when the world begins play, runtime actors (rockets...) are caught
 * through the world's actor-spawned event. The GameMode resets the whole arena without knowing a single element type.
 */
UCLASS()
class REQUAKE_API URQArenaSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Server-only. Calls ResetForNewRound on every registered element. Returns the number of elements reset. */
	int32 ResetArena();

	UFUNCTION(BlueprintPure, Category = "ReQuake|Arena")
	int32 GetRegisteredCount() const { return ResettableActors.Num(); }

protected:
	/** Only real game worlds get an arena registry (not editor preview worlds, thumbnails...). */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleActorSpawned(AActor* SpawnedActor);
	void TryRegister(AActor* Actor);

	/** Weak references: the registry never keeps a destroyed actor alive. */
	TArray<TWeakObjectPtr<AActor>> ResettableActors;

	FDelegateHandle ActorSpawnedHandle;
};
