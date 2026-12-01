#include "Core/RQCheatManager.h"

#include "Core/RQGameMode.h"
#include "Core/RQPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ReQuake.h"

void URQCheatManager::RQKill(int32 PlayerSlot)
{
#if !UE_BUILD_SHIPPING
	UWorld* World = GetWorld();
	ARQGameMode* RQGameMode = World ? World->GetAuthGameMode<ARQGameMode>() : nullptr;
	if (!RQGameMode)
	{
		UE_LOG(LogReQuake, Warning, TEXT("RQKill: no ARQGameMode (server only)."));
		return;
	}

	AController* Victim = nullptr;
	AController* Killer = nullptr;

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		const ARQPlayerState* RQPlayerState = PlayerController ? PlayerController->GetPlayerState<ARQPlayerState>() : nullptr;
		if (!RQPlayerState)
		{
			continue;
		}

		if (RQPlayerState->GetPlayerSlot() == PlayerSlot)
		{
			Victim = PlayerController;
		}
		else
		{
			Killer = PlayerController;
		}
	}

	if (!Victim)
	{
		UE_LOG(LogReQuake, Warning, TEXT("RQKill: no player in slot %d."), PlayerSlot);
		return;
	}

	RQGameMode->NotifyPlayerKilled(Victim, Killer);
#endif
}
