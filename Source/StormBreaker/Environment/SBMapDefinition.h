// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SBMapDefinition.generated.h"

/**
 * Data asset defining a POI on the map.
 * Used by the map system to mark locations, assign loot tiers, and reserve areas.
 */
UENUM(BlueprintType)
enum class ESBPOIType : uint8
{
    Village,
    Military,
    Industrial,
    Religious,
    Natural,
    Infrastructure,
    Coastal,
    Underground
};

UENUM(BlueprintType)
enum class ESBLootTier : uint8
{
    Low,
    Medium,
    High,
    Military,
    Special
};

USTRUCT(BlueprintType)
struct FSBPOIDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName POIID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBPOIType Type = ESBPOIType::Village;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBLootTier LootTier = ESBLootTier::Medium;

    /** Center location in world space. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector WorldLocation = FVector::ZeroVector;

    /** Approximate radius of the POI area. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    float Radius = 5000.0f;

    /** Horror intensity at night (0.0 – 1.0). Higher = more Chhaya activity. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HorrorIntensity = 0.5f;

    /** Maximum number of loot spawn points in this POI. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MaxLootSpawns = 15;

    /** Whether vehicles can spawn near this POI. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bHasVehicleSpawns = false;

    /** Description for the map UI. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Description;
};

/**
 * Map definition data asset — defines the entire playable map.
 * One per map. Contains all 18 POI definitions and map parameters.
 */
UCLASS(BlueprintType)
class STORMBREAKER_API USBMapDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map")
    FName MapID = FName("AndheraDweep");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map")
    FText MapDisplayName = FText::FromString("Andhera Dweep");

    /** Playable area size in cm (700000 = 7km). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map")
    float MapSizeX = 700000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map")
    float MapSizeY = 700000.0f;

    /** Center of the map in world space. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map")
    FVector MapCenter = FVector::ZeroVector;

    /** All POI definitions for this map. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map|POIs")
    TArray<FSBPOIDefinition> POIs;

    /** Maximum players this map supports. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map")
    int32 MaxPlayers = 50;

    // --- Helpers ---

    UFUNCTION(BlueprintPure, Category = "StormBreaker|Map")
    float GetMapRadius() const { return FMath::Max(MapSizeX, MapSizeY) * 0.5f; }

    /** Find a POI by ID. Returns nullptr if not found. C++ only — not exposed to Blueprint. */
    const FSBPOIDefinition* FindPOI(const FName& InPOIID) const
    {
        return POIs.FindByPredicate([&](const FSBPOIDefinition& P) { return P.POIID == InPOIID; });
    }

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId("Map", MapID);
    }
};
