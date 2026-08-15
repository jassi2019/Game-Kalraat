// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Environment/SBMapDefinition.h"
#include "SBPOIMarker.generated.h"

class UBillboardComponent;
class UBoxComponent;

/**
 * Level-placed actor marking a POI location.
 * Place one in each POI area. Used by minimap, loot system, and future horror zones.
 * Does NOT contain gameplay logic — only spatial data.
 */
UCLASS()
class STORMBREAKER_API ASBPOIMarker : public AActor
{
    GENERATED_BODY()

public:
    ASBPOIMarker();

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|POI")
    FName POIID;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|POI")
    FText DisplayName;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|POI")
    ESBPOIType POIType = ESBPOIType::Village;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|POI")
    ESBLootTier LootTier = ESBLootTier::Medium;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|POI")
    float Radius = 5000.0f;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|POI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HorrorIntensity = 0.5f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> POIBounds = nullptr;

#if WITH_EDITORONLY_DATA
    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UBillboardComponent> EditorSprite = nullptr;
#endif
};
