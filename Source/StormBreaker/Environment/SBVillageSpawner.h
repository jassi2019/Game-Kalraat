// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Environment/SBMapDefinition.h"
#include "Environment/SBModularBuilding.h"
#include "SBVillageSpawner.generated.h"
class ASBLootSpawnPoint;
class ASBPOIMarker;
class ASBRoadSpline;
class ASBPlayerSpawnPoint;
class UDataTable;

/**
 * Defines a single building piece placement within a building.
 */
USTRUCT(BlueprintType)
struct FSBBuildingPiece
{
    GENERATED_BODY()

    /** The static mesh to use (e.g., SM_PG_Wall, SM_PG_Door). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMesh> Mesh = nullptr;

    /** Offset relative to the building root. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector RelativeLocation = FVector::ZeroVector;

    /** Rotation relative to the building root. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FRotator RelativeRotation = FRotator::ZeroRotator;
};

/**
 * Defines a complete building to be spawned.
 */
USTRUCT(BlueprintType)
struct FSBBuildingDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName BuildingID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBBuildingType BuildingType = ESBBuildingType::House_Small;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector WorldLocation = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FRotator WorldRotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 LootSpawnCount = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bHasRooftopAccess = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 EntryExitCount = 2;

    /** Modular pieces making up this building. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FSBBuildingPiece> Pieces;
};

/**
 * Defines a loot spawn point to be placed.
 */
USTRUCT(BlueprintType)
struct FSBLootSpawnDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName MarkerID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector WorldLocation = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName OwningBuildingID;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ESBLootTier LootTier = ESBLootTier::High;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bIsFloorSpawn = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MaxItems = 2;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SpawnChance = 0.7f;
};

/**
 * Editor-time village spawner for Purana Gaon.
 *
 * Place one instance in the level at the POI center.
 * Configure building definitions and loot spawns in the Details panel or via data asset.
 * Call SpawnVillage() in-editor to generate all actors.
 *
 * This is an editor construction tool — it creates persistent level actors,
 * not runtime-spawned objects.
 */
UCLASS()
class STORMBREAKER_API ASBVillageSpawner : public AActor
{
    GENERATED_BODY()

public:
    ASBVillageSpawner();

    // --- POI Identity ---

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Village")
    FName POIID = FName("PuranaGaon");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Village")
    FText DisplayName = FText::FromString("Purana Gaon");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Village")
    ESBLootTier DefaultLootTier = ESBLootTier::High;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Village", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HorrorIntensity = 0.6f;

    // --- Building Definitions ---

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Village|Buildings")
    TArray<FSBBuildingDefinition> Buildings;

    // --- Loot Definitions ---

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Village|Loot")
    TArray<FSBLootSpawnDefinition> LootSpawns;

    // --- Editor Actions ---

    /** Spawns all buildings and loot points as persistent level actors. */
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "StormBreaker|Village")
    void SpawnVillage();

    /** Removes all previously spawned village actors. */
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "StormBreaker|Village")
    void ClearVillage();

    // ===== ONE-CLICK COMPLETE GENERATION =====

    /** Generates the COMPLETE Purana Gaon village with all 12 buildings, 40 loot spawns,
     *  fences, and gates using hardcoded layout from Phase 3B design.
     *  Automatically loads meshes from /Game/Environment/PuranaGaon/Meshes/. */
    UFUNCTION(CallInEditor, Category = "Purana Gaon")
    void GenerateCompleteVillage();

    /** Removes all generated village actors. */
    UFUNCTION(CallInEditor, Category = "Purana Gaon")
    void ClearGeneratedVillage();

    // --- Queries ---

    UFUNCTION(BlueprintPure, Category = "StormBreaker|Village")
    int32 GetBuildingCount() const { return Buildings.Num(); }

    UFUNCTION(BlueprintPure, Category = "StormBreaker|Village")
    int32 GetLootSpawnCount() const { return LootSpawns.Num(); }

private:
    ASBModularBuilding* SpawnBuilding(const FSBBuildingDefinition& Def);
    ASBLootSpawnPoint* SpawnLootPoint(const FSBLootSpawnDefinition& Def);

    // --- Mesh loading ---
    UStaticMesh* LoadPGMesh(const FString& MeshName) const;

    // --- Internal generation helpers ---
    void AddPiece(FSBBuildingDefinition& Def, const FString& MeshName, FVector Loc, float YawDeg = 0.f);
    FSBBuildingDefinition MakeBuilding(const FName& ID, ESBBuildingType Type, FVector Loc, float YawDeg,
        int32 LootCount, bool bRooftop, int32 Entries);

    // --- Building assemblers (match Phase 3B Blender assembly exactly) ---
    void AssembleHouseSmall1(FSBBuildingDefinition& B);
    void AssembleHouseSmall2(FSBBuildingDefinition& B);
    void AssembleHouseSmall3(FSBBuildingDefinition& B);
    void AssembleHouseSmall4(FSBBuildingDefinition& B);
    void AssembleHouseMedium1(FSBBuildingDefinition& B);
    void AssembleHouseMedium2(FSBBuildingDefinition& B);
    void AssembleHouseTwoStory(FSBBuildingDefinition& B);
    void AssembleShop1(FSBBuildingDefinition& B);
    void AssembleShop2(FSBBuildingDefinition& B);
    void AssembleWell(FSBBuildingDefinition& B);
    void AssembleRuin(FSBBuildingDefinition& B);
    void AssembleCompound(FSBBuildingDefinition& B);

    UPROPERTY()
    TArray<TObjectPtr<AActor>> SpawnedActors;

    UPROPERTY()
    TArray<TObjectPtr<AActor>> GeneratedActors;
};
