// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Environment/SBMapDefinition.h"
#include "SBLootSpawnPoint.generated.h"

class UBillboardComponent;
class USphereComponent;

/**
 * World-placed loot spawn location.
 * At match start, the LootManager queries these and populates them
 * based on POI loot tier. Placed inside/around buildings.
 */
UCLASS()
class STORMBREAKER_API ASBLootSpawnPoint : public AActor
{
    GENERATED_BODY()

public:
    ASBLootSpawnPoint();

    // --- Config ---

    /** POI this spawn belongs to. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Loot")
    FName OwningPOIID;

    /** Building this spawn is inside (empty = outdoor). */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Loot")
    FName OwningBuildingID;

    /** Override loot tier (uses POI tier if set to Low). */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Loot")
    ESBLootTier LootTier = ESBLootTier::Medium;

    /** Whether this is a floor spawn (items on ground) or surface spawn (on table/shelf). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Loot")
    bool bIsFloorSpawn = true;

    /** Max items this point can hold. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Loot")
    int32 MaxItems = 2;

    /** Spawn probability (0.0 – 1.0). Not every point spawns loot every match. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SpawnChance = 0.7f;

    // --- State ---

    UFUNCTION(BlueprintPure, Category = "StormBreaker|Loot")
    bool HasBeenLooted() const { return bLooted; }

    UFUNCTION(BlueprintCallable, Category = "StormBreaker|Loot")
    void MarkLooted() { bLooted = true; }

    UFUNCTION(BlueprintCallable, Category = "StormBreaker|Loot")
    void ResetForNewMatch() { bLooted = false; }

    // --- Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> SpawnRadius = nullptr;

#if WITH_EDITORONLY_DATA
    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UBillboardComponent> EditorSprite = nullptr;
#endif

private:
    bool bLooted = false;
};
