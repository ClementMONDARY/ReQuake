#include "Arena/RQShootSwitch.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Controller.h"
#include "Interfaces/RQActivatable.h"
#include "ReQuake.h"
#include "TimerManager.h"

ARQShootSwitch::ARQShootSwitch()
{
	PrimaryActorTick.bCanEverTick = false;

	// Dynamic + blocking: hit by weapon traces and found by radial damage overlap queries.
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Mesh);
}

void ARQShootSwitch::BeginPlay()
{
	Super::BeginPlay();
	OnTakeAnyDamage.AddUniqueDynamic(this, &ARQShootSwitch::HandleTakeAnyDamage);
}

void ARQShootSwitch::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

void ARQShootSwitch::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsActive)
	{
		return;
	}

	SetSwitchActive(true, InstigatedBy ? InstigatedBy->GetPawn() : DamageCauser);

	if (ActiveDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(DeactivateTimerHandle, this, &ARQShootSwitch::Deactivate, ActiveDuration, false);
	}
}

void ARQShootSwitch::Deactivate()
{
	SetSwitchActive(false, nullptr);
}

void ARQShootSwitch::SetSwitchActive(bool bNewActive, AActor* ActivationInstigator)
{
	bIsActive = bNewActive;
	OnSwitchStateChanged(bNewActive);

	for (AActor* Target : Targets)
	{
		if (IRQActivatable* Activatable = Cast<IRQActivatable>(Target))
		{
			Activatable->SetActivated(bNewActive, ActivationInstigator);
		}
	}
}

void ARQShootSwitch::ResetForNewRound()
{
	// Each element resets itself: the switch only restores its own state and does not drive its targets here,
	// otherwise the door would start a closing animation instead of snapping back closed.
	GetWorldTimerManager().ClearTimer(DeactivateTimerHandle);
	bIsActive = false;
	OnSwitchStateChanged(false);
}

#if WITH_EDITOR
void ARQShootSwitch::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetMemberPropertyName() != GET_MEMBER_NAME_CHECKED(ARQShootSwitch, Targets))
	{
		return;
	}

	for (TObjectPtr<AActor>& Target : Targets)
	{
		if (Target && !Target->Implements<URQActivatable>())
		{
			UE_LOG(LogReQuake, Warning, TEXT("%s: '%s' does not implement IRQActivatable and was removed from the targets."), *GetActorLabel(), *Target->GetActorLabel());
			Target = nullptr;
		}
	}
}
#endif
