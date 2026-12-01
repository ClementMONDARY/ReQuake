#include "Core/RQPlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "ReQuake.h"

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
