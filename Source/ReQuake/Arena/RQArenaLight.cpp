#include "Arena/RQArenaLight.h"

#include "Components/PointLightComponent.h"

ARQArenaLight::ARQArenaLight()
{
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(SceneRoot);
	// Its colour changes at runtime.
	Light->SetMobility(EComponentMobility::Movable);
}

void ARQArenaLight::BeginPlay()
{
	// Captured before Super::BeginPlay, which applies the initial (non-surge) state.
	BaseIntensity = Light->Intensity;
	Super::BeginPlay();
}

void ARQArenaLight::ApplySurgeState(bool bSurgeActive)
{
	Light->SetLightColor(bSurgeActive ? SurgeColor : NormalColor);
	Light->SetIntensity(BaseIntensity * (bSurgeActive ? SurgeIntensityMultiplier : 1.f));
}
