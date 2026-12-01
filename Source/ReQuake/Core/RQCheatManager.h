#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "RQCheatManager.generated.h"

/**
 * Debug console commands. The CheatManager is only instantiated when the GameMode allows cheats,
 * and the console itself is not available in Shipping builds.
 */
UCLASS()
class REQUAKE_API URQCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	UFUNCTION(Exec)
	void RQKill(int32 PlayerSlot);
};
