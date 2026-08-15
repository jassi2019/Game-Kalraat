// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Environment/SBMapDefinition.h"
#include "SBPOILayout.generated.h"

/**
 * Defines a building placement within a POI.
 */
USTRUCT(BlueprintType)
struct FSBBuildingPlacement
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName BuildingID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBBuildingType BuildingType = ESBBuildingType::House_Small;

    /** Offset from POI center. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector RelativeLocation = FVector::ZeroVector;

    /** Rotation in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FRotator Rotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 LootSpawnCount = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bHasRooftopAccess = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 EntryExitCount = 2;
};

/**
 * Defines a loot spawn placement within a POI.
 */
USTRUCT(BlueprintType)
struct FSBLootPlacement
{
    GENERATED_BODY()

    /** Offset from POI center. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector RelativeLocation = FVector::ZeroVector;

    /** Building this spawn is inside (empty = outdoor). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName OwningBuildingID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBLootTier LootTier = ESBLootTier::Medium;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bIsFloorSpawn = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MaxItems = 2;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SpawnChance = 0.7f;
};

/**
 * Complete layout definition for a single POI.
 * Data asset describing all building placements, loot spawns, and traversal data.
 * One per POI. Used by level designers and as reference for UE Editor placement.
 */
UCLASS(BlueprintType)
class STORMBREAKER_API USBPOILayout : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI")
    FName POIID;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI")
    ESBPOIType POIType = ESBPOIType::Village;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI")
    ESBLootTier DefaultLootTier = ESBLootTier::Medium;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HorrorIntensity = 0.5f;

    /** Approximate radius of the entire POI area in cm. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI")
    float Radius = 5000.0f;

    /** All buildings in this POI. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI|Buildings")
    TArray<FSBBuildingPlacement> Buildings;

    /** All loot spawn points in this POI. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI|Loot")
    TArray<FSBLootPlacement> LootSpawns;

    /** Description of the POI for design docs. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "POI")
    FText DesignNotes;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId("POILayout", POIID);
    }
};
