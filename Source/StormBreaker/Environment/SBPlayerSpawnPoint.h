// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerStart.h"
#include "SBPlayerSpawnPoint.generated.h"

/**
 * Extended PlayerStart for KAALRAAT.
 * Placed in the map for BR spawn distribution.
 * Supports tagging for test vs final spawns.
 */
UCLASS()
class STORMBREAKER_API ASBPlayerSpawnPoint : public APlayerStart
{
    GENERATED_BODY()

public:
    ASBPlayerSpawnPoint(const FObjectInitializer& ObjectInitializer);

    /** Whether this is a temporary test spawn (Phase 1) or final BR spawn. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Spawn")
    bool bIsTestSpawn = true;

    /** Spawn priority (higher = preferred). */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Spawn")
    int32 SpawnPriority = 0;

    /** Optional POI association. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Spawn")
    FName NearestPOIID;
};
