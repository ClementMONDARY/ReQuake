#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RQCharacter.generated.h"

class UCameraComponent;
class UInputAction;
struct FInputActionValue;

/**
 * Playable arena fighter.
 * Destroyed and respawned every round by the GameMode: it must never hold match data (score, rounds won...),
 * which belongs to the PlayerState.
 */
UCLASS()
class REQUAKE_API ARQCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARQCharacter();

	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual bool CanJumpInternal_Implementation() const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ReQuake|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> JumpAction;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
};
