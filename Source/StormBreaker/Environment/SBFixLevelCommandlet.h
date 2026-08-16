// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SBFixLevelCommandlet.generated.h"

/**
 * Fixes L_PuranaGaon: applies colored materials, fixes lighting,
 * fixes ground, removes duplicates, re-saves.
 *
 * Run: UnrealEditor-Cmd.exe <project> -run=SBFixLevel
 */
UCLASS()
class STORMBREAKER_API USBFixLevelCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    USBFixLevelCommandlet();
    virtual int32 Main(const FString& Params) override;
};
