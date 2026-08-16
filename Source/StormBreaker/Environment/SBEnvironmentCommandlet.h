// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SBEnvironmentCommandlet.generated.h"

/**
 * Commandlet: Generates complete L_PuranaGaon with ALL visible content.
 *
 * - 12 buildings (each piece = AStaticMeshActor for proper serialization)
 * - 40 loot markers
 * - Trees, bushes, rocks, roads, pond, fields, landscape
 * - PlayerStart, lighting
 *
 * Run: UnrealEditor-Cmd.exe <project> -run=SBEnvironment
 */
UCLASS()
class STORMBREAKER_API USBEnvironmentCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    USBEnvironmentCommandlet();
    virtual int32 Main(const FString& Params) override;
};
