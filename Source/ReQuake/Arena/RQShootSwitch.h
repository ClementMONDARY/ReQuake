#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/RQResettable.h"
#include "RQShootSwitch.generated.h"

class UStaticMeshComponent;

/**
 * Target to shoot: activates every linked IRQActivatable for a limited time.
 * Listens to the native OnTakeAnyDamage event: any weapon works, hitscan or explosion.
 */
UCLASS(Abstract)
class REQUAKE_API ARQShootSwitch : public AActor, public IRQResettable
{
	GENERATED_BODY()

public:
	ARQShootSwitch();

	// IRQResettable
	virtual void ResetForNewRound() override;

#if WITH_EDITOR
	/** Editor-only validation: targets that do not implement IRQActivatable are rejected as soon as they are picked. */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Cosmetic hook for the Blueprint child (material swap, sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|Switch")
	void OnSwitchStateChanged(bool bActive);

	UPROPERTY(BlueprintReadWrite, Category = "ReQuake|Switch")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Level actors driven by this switch. Must implement IRQActivatable (checked in the editor). */
	UPROPERTY(EditInstanceOnly, Category = "ReQuake|Switch")
	TArray<TObjectPtr<AActor>> Targets;

	/** How long the targets stay activated. 0 = until the end of the round. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|Switch", meta = (ClampMin = "0", Units = "Seconds"))
	float ActiveDuration = 5.f;

private:
	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	void SetSwitchActive(bool bNewActive, AActor* ActivationInstigator);
	void Deactivate();

	bool bIsActive = false;
	FTimerHandle DeactivateTimerHandle;
};
