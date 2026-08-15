// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Environment/SBMapDefinition.h"
#include "SBVerticalSlice.generated.h"

/**
 * Defines a road connection between two POIs.
 */
USTRUCT(BlueprintType)
struct FSBRoadConnection
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName FromPOIID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName ToPOIID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBRoadType RoadType = ESBRoadType::MainRoad;

    /** Intermediate waypoints for the road spline (world space offsets from map center). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FVector> Waypoints;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName RoadID;
};

/**
 * Defines a test spawn point in the vertical slice.
 */
USTRUCT(BlueprintType)
struct FSBSliceSpawnPoint
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector Location = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FRotator Rotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName NearestPOIID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Priority = 0;
};

/**
 * Data asset defining the complete vertical slice.
 * Ties together POIs, roads, spawns, and water for the 1km playable area.
 */
UCLASS(BlueprintType)
class STORMBREAKER_API USBVerticalSlice : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slice")
    FName SliceID = FName("Phase2_VerticalSlice");

    /** POIs included in this slice. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slice|POIs")
    TArray<FName> IncludedPOIs;

    /** Road connections between POIs in this slice. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slice|Roads")
    TArray<FSBRoadConnection> Roads;

    /** Test spawn points for this slice. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slice|Spawns")
    TArray<FSBSliceSpawnPoint> SpawnPoints;

    /** Center of the playable slice area (world space). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slice")
    FVector SliceCenter = FVector::ZeroVector;

    /** Approximate playable radius of the slice (cm). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slice")
    float SliceRadius = 50000.0f; // 500m radius = ~1km diameter

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId("VerticalSlice", SliceID);
    }
};
