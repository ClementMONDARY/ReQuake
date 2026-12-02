#include "Arena/RQPowerCore.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

ARQPowerCore::ARQPowerCore()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(150.f, 150.f, 100.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	SetRootComponent(Trigger);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ARQPowerCore::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ARQPowerCore::OnTriggerBeginOverlap);
}

void ARQPowerCore::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

void ARQPowerCore::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only players start a surge (not rockets flying through), and a running surge is not restarted.
	if (!HasAuthority() || bSurgeActive || !Cast<APawn>(OtherActor))
	{
		return;
	}

	SetSurgeActive(true, OtherActor);
	GetWorldTimerManager().SetTimer(SurgeTimerHandle, this, &ARQPowerCore::EndSurge, SurgeDuration, false);
}

void ARQPowerCore::EndSurge()
{
	SetSurgeActive(false, nullptr);
}

void ARQPowerCore::SetSurgeActive(bool bNewActive, AActor* Activator)
{
	bSurgeActive = bNewActive;
	OnSurgeStateChanged(bNewActive);

	// Every listener reacts on its own: the core neither knows nor counts them.
	OnPowerSurgeChanged.Broadcast(bNewActive, Activator);
}

void ARQPowerCore::ResetForNewRound()
{
	// Same rule as the switch: no broadcast here, every listener resets itself (IRQResettable).
	GetWorldTimerManager().ClearTimer(SurgeTimerHandle);
	bSurgeActive = false;
	OnSurgeStateChanged(false);
}
