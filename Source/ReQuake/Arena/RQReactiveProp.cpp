#include "Arena/RQReactiveProp.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

ARQReactiveProp::ARQReactiveProp()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ARQReactiveProp::BeginPlay()
{
	if (!NormalMaterial)
	{
		NormalMaterial = Mesh->GetMaterial(MaterialSlot);
	}
	Super::BeginPlay();
}

void ARQReactiveProp::ApplySurgeState(bool bSurgeActive)
{
	if (UMaterialInterface* Material = bSurgeActive ? SurgeMaterial.Get() : NormalMaterial.Get())
	{
		Mesh->SetMaterial(MaterialSlot, Material);
	}
}
