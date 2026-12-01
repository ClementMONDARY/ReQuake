#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RQPlayerController.generated.h"

class UInputMappingContext;
class URQHUDWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FRQOnControlledPawnChanged, APawn* /*NewPawn*/);

/**
 * One instance per player. Persists across respawns, unlike the Pawn which is destroyed and recreated every round.
 * Owns "which input mappings are active" and the HUD of its local player. The Pawn owns "what each action does".
 */
UCLASS()
class REQUAKE_API ARQPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ARQPlayerController();

	virtual void SetPawn(APawn* InPawn) override;

	FRQOnControlledPawnChanged OnControlledPawnChanged;

protected:
	virtual void SetupInputComponent() override;

	virtual void ReceivedPlayer() override;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|UI")
	TSubclassOf<URQHUDWidget> HUDWidgetClass;

private:
	void CreateHUD();

	UPROPERTY(Transient)
	TObjectPtr<URQHUDWidget> HUDWidget;
};
