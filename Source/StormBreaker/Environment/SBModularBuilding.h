// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBModularBuilding.generated.h"

class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ESBBuildingType : uint8
{
    House_Small,
    House_Medium,
    House_TwoStory,
    Shop,
    Temple,
    GhatStructure,
    Compound,
    Ruin
};

/**
 * Modular building actor for POI construction.
 * Contains a root scene component and child static mesh components
 * assembled from the modular kit. Supports rooftop access markers,
 * loot spawn points, and entry/exit tracking.
 *
 * Place in level. Assign meshes via Blueprint or direct property editing.
 * The building itself is static — no runtime assembly.
 */
UCLASS()
class STORMBREAKER_API ASBModularBuilding : public AActor
{
    GENERATED_BODY()

public:
    ASBModularBuilding();

    // --- Identity ---

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Building")
    FName BuildingID;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Building")
    ESBBuildingType BuildingType = ESBBuildingType::House_Small;

    /** Which POI this building belongs to. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Building")
    FName OwningPOIID;

    // --- Gameplay ---

    /** Number of loot spawn points inside this building. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Building")
    int32 LootSpawnCount = 3;

    /** Whether this building has rooftop access. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Building")
    bool bHasRooftopAccess = false;

    /** Number of entry/exit points (doors, windows). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Building")
    int32 EntryExitCount = 2;

    /** Whether AI can navigate inside. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Building")
    bool bAINavigable = true;

    // --- Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    /** Overall building bounds for streaming / culling. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> BuildingBounds = nullptr;

    // --- Queries ---

    UFUNCTION(BlueprintPure, Category = "StormBreaker|Building")
    FBox GetBuildingBounds() const;
};
