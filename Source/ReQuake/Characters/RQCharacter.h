#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/RQPickupCollector.h"
#include "RQCharacter.generated.h"

class ARQWeapon;
class UCameraComponent;
class UInputAction;
class URQHealthComponent;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRQWeaponChangedSignature, ARQWeapon*, NewWeapon);

/**
 * Playable arena fighter.
 * Destroyed and respawned every round by the GameMode: it must never hold match data (score, rounds won...),
 * which belongs to the PlayerState.
 */
UCLASS()
class REQUAKE_API ARQCharacter : public ACharacter, public IRQPickupCollector
{
	GENERATED_BODY()

public:
	ARQCharacter();

	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }
	URQHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Character")
	bool IsAlive() const;

	UFUNCTION(BlueprintPure, Category = "ReQuake|Weapon")
	ARQWeapon* GetCurrentWeapon() const;

	bool AddWeapon(TSubclassOf<ARQWeapon> WeaponClass);

	virtual bool ReceiveHealth(float Amount) override;
	virtual bool ReceiveArmor(float Amount) override;
	virtual bool ReceiveWeapon(TSubclassOf<ARQWeapon> WeaponClass) override;

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(BlueprintAssignable, Category = "ReQuake|Events")
	FRQWeaponChangedSignature OnWeaponChanged;

	UFUNCTION(BlueprintPure, Category = "ReQuake|Animation")
	USkeletalMeshComponent* GetAnimSourceMesh() const { return AnimSourceMesh; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual bool CanJumpInternal_Implementation() const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ReQuake|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ReQuake|Health")
	TObjectPtr<URQHealthComponent> HealthComponent;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Input")
	TObjectPtr<UInputAction> NextWeaponAction;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Weapon")
	TArray<TSubclassOf<ARQWeapon>> DefaultWeaponClasses;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Health", meta = (ClampMin = "0", ClampMax = "1"))
	float SelfDamageScale = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ReQuake|Animation")
	TObjectPtr<USkeletalMeshComponent> AnimSourceMesh;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Fire();
	void NextWeapon();

	bool CanAct() const;
	void EquipWeapon(int32 WeaponIndex);

	UFUNCTION()
	void HandleDeath(URQHealthComponent* DeadHealthComponent, AController* Killer);

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARQWeapon>> Weapons;

	int32 CurrentWeaponIndex = INDEX_NONE;
};
