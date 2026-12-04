// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SBSliceLandscapeCommandlet.generated.h"

/**
 * Commandlet: builds the 1 km test slice map (L_Slice_1km) from generated data.
 *
 * - Imports ground textures (Poly Haven CC0) and builds a 7-layer landscape material
 * - Creates the landscape from Saved/SliceRaw/Height.r16 + layer weight maps
 * - Adds water plane, dusk lighting, fog and a PlayerStart at Purana Gaon
 *
 * Before running:  python Tools/download_polyhaven.py  and  python Tools/ue_make_slice_raw.py
 * Run: UnrealEditor-Cmd.exe <project> -run=SBSliceLandscape -AllowCommandletRendering
 */
UCLASS()
class STORMBREAKER_API USBSliceLandscapeCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    USBSliceLandscapeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
