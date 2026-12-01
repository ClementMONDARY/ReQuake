#include "Core/RQPlayerController.h"

#include "Core/RQCheatManager.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "ReQuake.h"
#include "UI/RQHUDWidget.h"

ARQPlayerController::ARQPlayerController()
{
	CheatClass = URQCheatManager::StaticClass();
}

void ARQPlayerController::SetPawn(APawn* InPawn)
{
	const APawn* PreviousPawn = GetPawn();
	Super::SetPawn(InPawn);

	if (PreviousPawn != InPawn)
	{
		OnControlledPawnChanged.Broadcast(InPawn);
	}
}

void ARQPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!IsLocalPlayerController())
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!InputSubsystem)
	{
		UE_LOG(LogReQuake, Warning, TEXT("%s: no Enhanced Input subsystem on the local player."), *GetName());
		return;
	}

	for (const UInputMappingContext* MappingContext : DefaultMappingContexts)
	{
		if (MappingContext)
		{
			InputSubsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void ARQPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();

	CreateHUD();
}

void ARQPlayerController::CreateHUD()
{
	if (!IsLocalPlayerController() || !HUDWidgetClass || HUDWidget)
	{
		return;
	}

	HUDWidget = CreateWidget<URQHUDWidget>(this, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToPlayerScreen();
	}
}
