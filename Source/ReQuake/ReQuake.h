// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogReQuake, Log, All);

/**
 * Custom trace channel used by weapon traces (Project Settings > Collision > "Weapon", default response: Block).
 * Must match the order in which the channel was created in the project settings.
 */
#define RQ_TRACE_WEAPON ECC_GameTraceChannel1
