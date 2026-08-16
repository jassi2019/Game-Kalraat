// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SBEzeVillageCommandlet.generated.h"

/**
 * Imports Eze Village France FBX photogrammetry scan and creates
 * a playable level with lighting and PlayerStart.
 *
 * Run: UnrealEditor-Cmd.exe <project> -run=SBEzeVillage
 */
UCLASS()
class STORMBREAKER_API USBEzeVillageCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    USBEzeVillageCommandlet();
    virtual int32 Main(const FString& Params) override;
};
