#include "Core/RQGameMode.h"

#include "Characters/RQCharacter.h"
#include "Core/RQPlayerController.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "ReQuake.h"

ARQGameMode::ARQGameMode()
{
	DefaultPawnClass = ARQCharacter::StaticClass();
	PlayerControllerClass = ARQPlayerController::StaticClass();
}

void ARQGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (bCreateLocalOpponent)
	{
		CreateMissingLocalPlayers();
	}
}

void ARQGameMode::CreateMissingLocalPlayers()
{
	if (GetNetMode() != NM_Standalone)
	{
		return;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
	{
		return;
	}

	for (int32 PlayerIndex = GameInstance->GetNumLocalPlayers(); PlayerIndex < RequiredLocalPlayers; ++PlayerIndex)
	{
		const APlayerController* NewController = UGameplayStatics::CreatePlayer(this, -1, true);
		if (NewController)
		{
			UE_LOG(LogReQuake, Log, TEXT("Local player %d created (%s)."), PlayerIndex, *GetNameSafe(NewController));
		}
		else
		{
			UE_LOG(LogReQuake, Warning, TEXT("Failed to create local player %d."), PlayerIndex);
		}
	}
}
