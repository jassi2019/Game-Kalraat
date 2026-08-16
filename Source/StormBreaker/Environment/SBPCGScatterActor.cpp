// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBPCGScatterActor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

ASBPCGScatterActor::ASBPCGScatterActor()
{
    PrimaryActorTick.bCanEverTick = false;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
}

// ============================================================================
// HELPERS
// ============================================================================

float ASBPCGScatterActor::SampleNoise(FVector2D Pos, float Frequency) const
{
    // Simple Perlin-like noise using sine waves
    float X = Pos.X * Frequency * 0.001f;
    float Y = Pos.Y * Frequency * 0.001f;

    float N = FMath::Sin(X * 1.7f + Y * 2.3f) * 0.5f
            + FMath::Sin(X * 3.1f - Y * 1.1f) * 0.25f
            + FMath::Sin(X * 0.7f + Y * 4.3f) * 0.125f;

    return (N + 0.875f) / 1.75f; // Normalize to 0-1
}

FVector ASBPCGScatterActor::ProjectToGround(FVector Point) const
{
    // Simple: just keep Z near 0 since we don't have a real landscape
    // If landscape existed, we'd trace down
    Point.Z = FMath::FRandRange(-5.0f, 5.0f); // Slight jitter
    return Point;
}

bool ASBPCGScatterActor::IsPointExcluded(FVector Point, const TArray<FBox>& Exclusions) const
{
    for (const FBox& Box : Exclusions)
    {
        if (Box.IsInsideOrOn(Point))
        {
            return true;
        }
    }
    return false;
}

void ASBPCGScatterActor::CollectExclusions(TArray<FBox>& OutBuilding, TArray<FBox>& OutPath) const
{
    UWorld* World = GetWorld();
    if (!World) return;

    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* Actor = *It;
        if (!Actor) continue;

        if (Actor->ActorHasTag(FName(TEXT("VillageBuilding"))))
        {
            FBox Bounds = Actor->GetComponentsBoundingBox(true);
            Bounds = Bounds.ExpandBy(BuildingExclusionBuffer);
            OutBuilding.Add(Bounds);
        }

        if (Actor->ActorHasTag(FName(TEXT("VillagePath"))))
        {
            FBox Bounds = Actor->GetComponentsBoundingBox(true);
            Bounds = Bounds.ExpandBy(PathExclusionBuffer);
            OutPath.Add(Bounds);
        }
    }
}

// ============================================================================
// CLEAR
// ============================================================================

void ASBPCGScatterActor::ClearScatter()
{
    if (TreeTrunkHISM) { TreeTrunkHISM->ClearInstances(); TreeTrunkHISM->DestroyComponent(); TreeTrunkHISM = nullptr; }
    if (TreeCanopyHISM) { TreeCanopyHISM->ClearInstances(); TreeCanopyHISM->DestroyComponent(); TreeCanopyHISM = nullptr; }
    if (RockHISM) { RockHISM->ClearInstances(); RockHISM->DestroyComponent(); RockHISM = nullptr; }
    if (BushHISM) { BushHISM->ClearInstances(); BushHISM->DestroyComponent(); BushHISM = nullptr; }
    if (GrassHISM) { GrassHISM->ClearInstances(); GrassHISM->DestroyComponent(); GrassHISM = nullptr; }

    UE_LOG(LogTemp, Log, TEXT("PCG Scatter: Cleared all instances."));
}

// ============================================================================
// GENERATE
// ============================================================================

void ASBPCGScatterActor::GenerateScatter()
{
    UWorld* World = GetWorld();
    if (!World) return;

    ClearScatter();

    UE_LOG(LogTemp, Log, TEXT("PCG Scatter: Generating..."));

    // Load engine shapes
    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
    UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

    if (!Sphere || !Cylinder) { UE_LOG(LogTemp, Error, TEXT("Cannot load BasicShapes!")); return; }

    // Get base material for coloring
    UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    // Create colored material instances
    auto MakeMat = [&](const FString& Name, FLinearColor Color) -> UMaterialInstanceDynamic*
    {
        if (!BaseMat) return nullptr;
        UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, this, FName(*Name));
        if (M) M->SetVectorParameterValue(TEXT("Color"), Color);
        return M;
    };

    UMaterialInstanceDynamic* Mat_Trunk  = MakeMat("PCG_Trunk",  FLinearColor(0.30f, 0.20f, 0.10f));
    UMaterialInstanceDynamic* Mat_Canopy = MakeMat("PCG_Canopy", FLinearColor(0.12f, 0.35f, 0.08f));
    UMaterialInstanceDynamic* Mat_Rock   = MakeMat("PCG_Rock",   FLinearColor(0.38f, 0.36f, 0.33f));
    UMaterialInstanceDynamic* Mat_Bush   = MakeMat("PCG_Bush",   FLinearColor(0.18f, 0.42f, 0.12f));
    UMaterialInstanceDynamic* Mat_Grass  = MakeMat("PCG_Grass",  FLinearColor(0.22f, 0.48f, 0.15f));

    // Collect exclusion zones
    TArray<FBox> BuildingExclusions, PathExclusions;
    CollectExclusions(BuildingExclusions, PathExclusions);
    TArray<FBox> AllExclusions;
    AllExclusions.Append(BuildingExclusions);
    AllExclusions.Append(PathExclusions);

    UE_LOG(LogTemp, Log, TEXT("  Exclusion zones: %d buildings, %d paths"),
        BuildingExclusions.Num(), PathExclusions.Num());

    FRandomStream Rng(RandomSeed);
    FVector Origin = GetActorLocation();

    // ---------------------------------------------------------------
    // LAYER 1: Trees (HISM - trunk + canopy)
    // ---------------------------------------------------------------
    TreeTrunkHISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("TreeTrunkHISM"));
    TreeTrunkHISM->SetStaticMesh(Cylinder);
    TreeTrunkHISM->SetMobility(EComponentMobility::Movable);
    if (Mat_Trunk) TreeTrunkHISM->SetMaterial(0, Mat_Trunk);
    TreeTrunkHISM->SetCullDistances(0, TreeCullDistance);
    TreeTrunkHISM->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
    TreeTrunkHISM->RegisterComponent();

    TreeCanopyHISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("TreeCanopyHISM"));
    TreeCanopyHISM->SetStaticMesh(Sphere);
    TreeCanopyHISM->SetMobility(EComponentMobility::Movable);
    if (Mat_Canopy) TreeCanopyHISM->SetMaterial(0, Mat_Canopy);
    TreeCanopyHISM->SetCullDistances(0, TreeCullDistance);
    TreeCanopyHISM->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
    TreeCanopyHISM->RegisterComponent();

    int32 TreesPlaced = 0;
    int32 Attempts = 0;
    TArray<FVector> TreePositions; // Track for spacing

    while (TreesPlaced < TreeCount && Attempts < TreeCount * 10)
    {
        Attempts++;
        float Angle = Rng.FRandRange(0.f, 360.f);
        float Dist = Rng.FRandRange(800.f, ScatterRadius); // Not too close to center
        FVector Pos = Origin + FVector(
            Dist * FMath::Cos(FMath::DegreesToRadians(Angle)),
            Dist * FMath::Sin(FMath::DegreesToRadians(Angle)),
            0);

        // Noise-based density: reject some points for clustering
        float Noise = SampleNoise(FVector2D(Pos.X, Pos.Y), 1.5f);
        if (Rng.FRand() > Noise * 1.2f) continue; // Sparse where noise is low

        // Check exclusion
        if (IsPointExcluded(Pos, AllExclusions)) continue;

        // Check spacing
        bool TooClose = false;
        for (const FVector& Existing : TreePositions)
        {
            if (FVector::Dist2D(Pos, Existing) < TreeMinSpacing)
            {
                TooClose = true;
                break;
            }
        }
        if (TooClose) continue;

        Pos = ProjectToGround(Pos);
        TreePositions.Add(Pos);

        float Scale = Rng.FRandRange(TreeMinScale, TreeMaxScale);
        float Yaw = Rng.FRandRange(0.f, 360.f);
        float TrunkHeight = 250.f * Scale;

        // Trunk instance
        FTransform TrunkT;
        TrunkT.SetLocation(Pos + FVector(0, 0, TrunkHeight * 0.5f));
        TrunkT.SetRotation(FRotator(0, Yaw, 0).Quaternion());
        TrunkT.SetScale3D(FVector(0.25f * Scale, 0.25f * Scale, TrunkHeight / 100.f));
        TreeTrunkHISM->AddInstance(TrunkT, true);

        // Canopy instance
        FTransform CanopyT;
        CanopyT.SetLocation(Pos + FVector(0, 0, TrunkHeight + 80.f * Scale));
        CanopyT.SetRotation(FRotator(0, Yaw + 30.f, 0).Quaternion());
        CanopyT.SetScale3D(FVector(1.5f * Scale, 1.5f * Scale, 1.2f * Scale));
        TreeCanopyHISM->AddInstance(CanopyT, true);

        TreesPlaced++;
    }
    UE_LOG(LogTemp, Log, TEXT("  Trees: %d (HISM instances)"), TreesPlaced);

    // ---------------------------------------------------------------
    // LAYER 2: Rocks (HISM)
    // ---------------------------------------------------------------
    RockHISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("RockHISM"));
    RockHISM->SetStaticMesh(Sphere);
    RockHISM->SetMobility(EComponentMobility::Movable);
    if (Mat_Rock) RockHISM->SetMaterial(0, Mat_Rock);
    RockHISM->SetCullDistances(0, TreeCullDistance);
    RockHISM->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
    RockHISM->RegisterComponent();

    int32 RocksPlaced = 0;
    Attempts = 0;

    while (RocksPlaced < RockCount && Attempts < RockCount * 10)
    {
        Attempts++;
        float Angle = Rng.FRandRange(0.f, 360.f);
        float Dist = Rng.FRandRange(200.f, ScatterRadius * 1.2f);
        FVector Pos = Origin + FVector(
            Dist * FMath::Cos(FMath::DegreesToRadians(Angle)),
            Dist * FMath::Sin(FMath::DegreesToRadians(Angle)),
            0);

        if (IsPointExcluded(Pos, BuildingExclusions)) continue;

        Pos = ProjectToGround(Pos);

        float SX = Rng.FRandRange(RockMinScale, RockMaxScale);
        float SY = Rng.FRandRange(RockMinScale, RockMaxScale) * 0.8f;
        float SZ = Rng.FRandRange(0.3f, 0.6f) * SX;
        float Yaw = Rng.FRandRange(0.f, 360.f);

        FTransform T;
        T.SetLocation(Pos + FVector(0, 0, SZ * 25.f));
        T.SetRotation(FRotator(Rng.FRandRange(-5.f, 5.f), Yaw, Rng.FRandRange(-3.f, 3.f)).Quaternion());
        T.SetScale3D(FVector(SX, SY, SZ));
        RockHISM->AddInstance(T, true);

        RocksPlaced++;
    }
    UE_LOG(LogTemp, Log, TEXT("  Rocks: %d (HISM instances)"), RocksPlaced);

    // ---------------------------------------------------------------
    // LAYER 3: Bushes (HISM)
    // ---------------------------------------------------------------
    BushHISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("BushHISM"));
    BushHISM->SetStaticMesh(Sphere);
    BushHISM->SetMobility(EComponentMobility::Movable);
    if (Mat_Bush) BushHISM->SetMaterial(0, Mat_Bush);
    BushHISM->SetCullDistances(0, SmallClutterCullDistance);
    BushHISM->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
    BushHISM->RegisterComponent();

    int32 BushesPlaced = 0;
    Attempts = 0;

    while (BushesPlaced < BushCount && Attempts < BushCount * 10)
    {
        Attempts++;
        float Angle = Rng.FRandRange(0.f, 360.f);
        float Dist = Rng.FRandRange(300.f, ScatterRadius);
        FVector Pos = Origin + FVector(
            Dist * FMath::Cos(FMath::DegreesToRadians(Angle)),
            Dist * FMath::Sin(FMath::DegreesToRadians(Angle)),
            0);

        if (IsPointExcluded(Pos, AllExclusions)) continue;

        // Noise density — bushes cluster in patches
        float Noise = SampleNoise(FVector2D(Pos.X, Pos.Y), 3.0f);
        if (Rng.FRand() > Noise) continue;

        Pos = ProjectToGround(Pos);

        float Scale = Rng.FRandRange(BushMinScale, BushMaxScale);

        FTransform T;
        T.SetLocation(Pos + FVector(0, 0, 15.f * Scale));
        T.SetRotation(FRotator(0, Rng.FRandRange(0.f, 360.f), 0).Quaternion());
        T.SetScale3D(FVector(Scale * 0.8f, Scale, Scale * 0.5f));
        BushHISM->AddInstance(T, true);

        BushesPlaced++;
    }
    UE_LOG(LogTemp, Log, TEXT("  Bushes: %d (HISM instances)"), BushesPlaced);

    // ---------------------------------------------------------------
    // LAYER 4: Grass patches (HISM - flat discs)
    // ---------------------------------------------------------------
    GrassHISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("GrassHISM"));
    GrassHISM->SetStaticMesh(Sphere); // Flattened sphere = grass clump
    GrassHISM->SetMobility(EComponentMobility::Movable);
    if (Mat_Grass) GrassHISM->SetMaterial(0, Mat_Grass);
    GrassHISM->SetCullDistances(0, SmallClutterCullDistance);
    GrassHISM->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
    GrassHISM->RegisterComponent();

    int32 GrassPlaced = 0;
    Attempts = 0;

    while (GrassPlaced < GrassCount && Attempts < GrassCount * 5)
    {
        Attempts++;
        float X = Rng.FRandRange(-ScatterRadius, ScatterRadius);
        float Y = Rng.FRandRange(-ScatterRadius, ScatterRadius);
        FVector Pos = Origin + FVector(X, Y, 0);

        if (FVector::Dist2D(Pos, Origin) > ScatterRadius) continue;
        if (IsPointExcluded(Pos, AllExclusions)) continue;

        Pos = ProjectToGround(Pos);

        float Scale = Rng.FRandRange(GrassMinScale, GrassMaxScale);

        FTransform T;
        T.SetLocation(Pos + FVector(0, 0, 2.f));
        T.SetRotation(FRotator(0, Rng.FRandRange(0.f, 360.f), 0).Quaternion());
        T.SetScale3D(FVector(Scale * 0.6f, Scale * 0.5f, Scale * 0.15f)); // Very flat
        GrassHISM->AddInstance(T, true);

        GrassPlaced++;
    }
    UE_LOG(LogTemp, Log, TEXT("  Grass: %d (HISM instances)"), GrassPlaced);

    // ---------------------------------------------------------------
    // Summary
    // ---------------------------------------------------------------
    int32 TotalInstances = TreesPlaced * 2 + RocksPlaced + BushesPlaced + GrassPlaced;
    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  PCG SCATTER COMPLETE"));
    UE_LOG(LogTemp, Log, TEXT("  Trees: %d"), TreesPlaced);
    UE_LOG(LogTemp, Log, TEXT("  Rocks: %d"), RocksPlaced);
    UE_LOG(LogTemp, Log, TEXT("  Bushes: %d"), BushesPlaced);
    UE_LOG(LogTemp, Log, TEXT("  Grass: %d"), GrassPlaced);
    UE_LOG(LogTemp, Log, TEXT("  Total HISM instances: %d"), TotalInstances);
    UE_LOG(LogTemp, Log, TEXT("  HISM components: 5 (single draw call each)"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
            FString::Printf(TEXT("PCG Scatter: %d trees, %d rocks, %d bushes, %d grass (%d total HISM instances)"),
                TreesPlaced, RocksPlaced, BushesPlaced, GrassPlaced, TotalInstances));
    }
}
