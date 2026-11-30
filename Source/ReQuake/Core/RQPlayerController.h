#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RQPlayerController.generated.h"

class UInputMappingContext;

/**
 * One instance per player. Persists across respawns, unlike the Pawn which is destroyed and recreated every round.
 * Owns "which input mappings are active" for its local player. The Pawn owns "what each action does".
 */
UCLASS()
class REQUAKE_API ARQPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;
};
