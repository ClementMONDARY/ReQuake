#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RQHealthComponent.generated.h"

class URQHealthComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FRQHealthChangedSignature, URQHealthComponent*, HealthComponent, float, Health, float, Armor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRQDeathSignature, URQHealthComponent*, HealthComponent, AController*, Killer);

/**
 * Health + armor, Quake style: armor absorbs part of every hit.
 * Listens to the owner's native OnTakeAnyDamage event, so any actor can become damageable by adding this component,
 * without overriding TakeDamage. Reports changes and death through delegates: it knows nothing about the game rules.
 */
UCLASS(ClassGroup = (ReQuake), meta = (BlueprintSpawnableComponent))
class REQUAKE_API URQHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URQHealthComponent();

	UFUNCTION(BlueprintPure, Category = "ReQuake|Health")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Health")
	float GetArmor() const { return Armor; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "ReQuake|Health")
	bool IsAlive() const { return Health > 0.f; }

	bool Heal(float Amount);
	bool AddArmor(float Amount);

	UPROPERTY(BlueprintAssignable, Category = "ReQuake|Events")
	FRQHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "ReQuake|Events")
	FRQDeathSignature OnDeath;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	UFUNCTION()
	void OnRep_Vitals();

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Health", meta = (ClampMin = "0"))
	float MaxArmor = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Health", meta = (ClampMin = "0"))
	float StartingArmor = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|Health", meta = (ClampMin = "0", ClampMax = "1"))
	float ArmorAbsorption = 0.66f;

	UPROPERTY(ReplicatedUsing = OnRep_Vitals)
	float Health = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Vitals)
	float Armor = 0.f;

private:
	void BroadcastVitals();
};
