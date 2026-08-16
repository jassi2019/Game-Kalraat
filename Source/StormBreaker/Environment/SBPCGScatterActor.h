// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBPCGScatterActor.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class USBPCGExclusionHelper;

/**
 * Procedural scatter system for Purana Gaon vegetation.
 * Uses HISM for performance. Implements noise-based density,
 * exclusion zones, slope-aware placement, and layered passes.
 *
 * Place in level, configure, click "Generate Scatter" in Details.
 * Works entirely in-editor — no PIE required.
 */
UCLASS()
class STORMBREAKER_API ASBPCGScatterActor : public AActor
{
    GENERATED_BODY()

public:
    ASBPCGScatterActor();

    // ===== Generation Controls =====

    UFUNCTION(CallInEditor, Category = "PCG Scatter")
    void GenerateScatter();

    UFUNCTION(CallInEditor, Category = "PCG Scatter")
    void ClearScatter();

    // ===== Area =====

    /** Radius of scatter area around this actor (cm). */
    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Area")
    float ScatterRadius = 8000.0f;

    /** Random seed for deterministic results. */
    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Area")
    int32 RandomSeed = 42;

    // ===== Tree Layer =====

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Trees")
    int32 TreeCount = 60;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Trees")
    float TreeMinScale = 0.85f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Trees")
    float TreeMaxScale = 1.3f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Trees")
    float TreeMinSpacing = 400.0f;

    // ===== Rock Layer =====

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Rocks")
    int32 RockCount = 40;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Rocks")
    float RockMinScale = 0.7f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Rocks")
    float RockMaxScale = 1.6f;

    // ===== Bush/Clutter Layer =====

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Clutter")
    int32 BushCount = 80;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Clutter")
    float BushMinScale = 0.6f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Clutter")
    float BushMaxScale = 1.4f;

    // ===== Grass Layer =====

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Grass")
    int32 GrassCount = 200;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Grass")
    float GrassMinScale = 0.5f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Grass")
    float GrassMaxScale = 1.2f;

    // ===== Exclusion =====

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Exclusion")
    float BuildingExclusionBuffer = 300.0f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Exclusion")
    float PathExclusionBuffer = 200.0f;

    // ===== Performance =====

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Performance")
    float SmallClutterCullDistance = 8000.0f;

    UPROPERTY(EditAnywhere, Category = "PCG Scatter|Performance")
    float TreeCullDistance = 15000.0f;

private:
    // HISM components for each layer
    UPROPERTY()
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> TreeTrunkHISM = nullptr;

    UPROPERTY()
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> TreeCanopyHISM = nullptr;

    UPROPERTY()
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> RockHISM = nullptr;

    UPROPERTY()
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BushHISM = nullptr;

    UPROPERTY()
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> GrassHISM = nullptr;

    // Helpers
    bool IsPointExcluded(FVector Point, const TArray<FBox>& Exclusions) const;
    float SampleNoise(FVector2D Pos, float Frequency) const;
    FVector ProjectToGround(FVector Point) const;
    void CollectExclusions(TArray<FBox>& OutBuilding, TArray<FBox>& OutPath) const;
};
