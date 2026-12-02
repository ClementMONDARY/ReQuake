#pragma once

#include "CoreMinimal.h"
#include "Arena/RQPowerCoreListener.h"
#include "RQReactiveProp.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

/** Listener #2: arena prop (panel, cable, column...) swapping its material during a power surge. */
UCLASS(Abstract)
class REQUAKE_API ARQReactiveProp : public ARQPowerCoreListener
{
	GENERATED_BODY()

public:
	ARQReactiveProp();

protected:
	virtual void BeginPlay() override;
	virtual void ApplySurgeState(bool bSurgeActive) override;

	UPROPERTY(VisibleAnywhere, Category = "ReQuake|Prop")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Material outside a surge. Left empty: the mesh's own material is kept. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|Prop")
	TObjectPtr<UMaterialInterface> NormalMaterial;

	UPROPERTY(EditAnywhere, Category = "ReQuake|Prop")
	TObjectPtr<UMaterialInterface> SurgeMaterial;

	/** Material slot that changes. */
	UPROPERTY(EditAnywhere, Category = "ReQuake|Prop", meta = (ClampMin = "0"))
	int32 MaterialSlot = 0;
};
