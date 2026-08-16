// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SBGenerateVillageCommandlet.generated.h"

/**
 * Commandlet to fully auto-generate the Purana Gaon village level.
 *
 * Run with:
 *   UnrealEditor-Cmd.exe <project> -run=SBGenerateVillage
 *
 * This will:
 *   1. Import all 24 FBX assets if not already imported
 *   2. Create L_PuranaGaon level
 *   3. Generate all 12 buildings from modular pieces
 *   4. Place 40 loot markers
 *   5. Add landscape, lighting, PlayerStart
 *   6. Save the level
 */
UCLASS()
class STORMBREAKER_API USBGenerateVillageCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    USBGenerateVillageCommandlet();
    virtual int32 Main(const FString& Params) override;
};
