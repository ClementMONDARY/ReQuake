#include "Components/RQHealthComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

URQHealthComponent::URQHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void URQHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(URQHealthComponent, Health);
	DOREPLIFETIME(URQHealthComponent, Armor);
}

void URQHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (Owner && Owner->HasAuthority())
	{
		Health = MaxHealth;
		Armor = FMath::Min(StartingArmor, MaxArmor);

		Owner->OnTakeAnyDamage.AddUniqueDynamic(this, &URQHealthComponent::HandleTakeAnyDamage);
	}

	BroadcastVitals();
}

void URQHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || !IsAlive())
	{
		return;
	}

	const float AbsorbedByArmor = FMath::Min(Armor, Damage * ArmorAbsorption);
	Armor -= AbsorbedByArmor;
	Health = FMath::Clamp(Health - (Damage - AbsorbedByArmor), 0.f, MaxHealth);

	BroadcastVitals();

	if (!IsAlive())
	{
		OnDeath.Broadcast(this, InstigatedBy);
	}
}

bool URQHealthComponent::Heal(float Amount)
{
	if (Amount <= 0.f || !IsAlive() || Health >= MaxHealth)
	{
		return false;
	}

	Health = FMath::Min(Health + Amount, MaxHealth);
	BroadcastVitals();
	return true;
}

bool URQHealthComponent::AddArmor(float Amount)
{
	if (Amount <= 0.f || !IsAlive() || Armor >= MaxArmor)
	{
		return false;
	}

	Armor = FMath::Min(Armor + Amount, MaxArmor);
	BroadcastVitals();
	return true;
}

void URQHealthComponent::OnRep_Vitals()
{
	BroadcastVitals();
}

void URQHealthComponent::BroadcastVitals()
{
	OnHealthChanged.Broadcast(this, Health, Armor);
}
