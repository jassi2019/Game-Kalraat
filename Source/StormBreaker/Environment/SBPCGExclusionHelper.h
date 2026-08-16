// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SBPCGExclusionHelper.generated.h"

/**
 * Collects all VillageBuilding and VillagePath actor bounds
 * and provides them as exclusion data for the PCG scatter system.
 *
 * Attach to the PCG volume actor or the village spawner.
 * Call CollectExclusionData() to gather all tagged actors.
 */
UCLASS(ClassGroup = "StormBreaker", meta = (BlueprintSpawnableComponent))
class STORMBREAKER_API USBPCGExclusionHelper : public UActorComponent
{
    GENERATED_BODY()

public:
    USBPCGExclusionHelper();

    /** Buffer around buildings (cm) where no foliage spawns. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PCG|Exclusion")
    float BuildingBuffer = 200.0f;

    /** Half-width of path clearance (cm). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PCG|Exclusion")
    float PathClearance = 150.0f;

    /** Gathers all VillageBuilding and VillagePath actor bounds. */
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "PCG|Exclusion")
    void CollectExclusionData();

    /** Test if a world position should be excluded from foliage. */
    UFUNCTION(BlueprintPure, Category = "PCG|Exclusion")
    bool IsExcluded(FVector WorldPosition) const;

    /** Get all building exclusion boxes (for debug visualization). */
    UFUNCTION(BlueprintPure, Category = "PCG|Exclusion")
    const TArray<FBox>& GetBuildingExclusions() const { return BuildingBoxes; }

    /** Get all path exclusion boxes. */
    UFUNCTION(BlueprintPure, Category = "PCG|Exclusion")
    const TArray<FBox>& GetPathExclusions() const { return PathBoxes; }

private:
    TArray<FBox> BuildingBoxes;
    TArray<FBox> PathBoxes;
};
