#pragma once

#include "CoreMinimal.h"
#include "Arena/RQPowerCoreListener.h"
#include "RQArenaLight.generated.h"

class UPointLightComponent;

/** Listener #1: arena light changing colour and intensity during a power surge. */
UCLASS(Abstract)
class REQUAKE_API ARQArenaLight : public ARQPowerCoreListener
{
	GENERATED_BODY()

public:
	ARQArenaLight();

protected:
	virtual void BeginPlay() override;
	virtual void ApplySurgeState(bool bSurgeActive) override;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Light")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(EditAnywhere, Category = "ReQuake|Light")
	FLinearColor NormalColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "ReQuake|Light")
	FLinearColor SurgeColor = FLinearColor(1.f, 0.1f, 0.05f);

	UPROPERTY(EditAnywhere, Category = "ReQuake|Light", meta = (ClampMin = "0"))
	float SurgeIntensityMultiplier = 2.f;

private:
	/** Intensity set on the light in the editor, captured at BeginPlay. */
	float BaseIntensity = 0.f;
};
