// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBFixLevelCommandlet.h"

#if WITH_EDITOR

#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

USBFixLevelCommandlet::USBFixLevelCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

// ============================================================================
// MATERIAL CREATION
// ============================================================================

static UMaterial* GetBaseMaterial()
{
    // Use engine's default lit material as parent
    return (UMaterial*)StaticLoadObject(UMaterial::StaticClass(), nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}

static UMaterialInstanceDynamic* CreateColorMat(UObject* Outer, const FString& Name, FLinearColor Color, float Roughness = 0.8f)
{
    UMaterial* Base = GetBaseMaterial();
    if (!Base) return nullptr;

    UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Outer, FName(*Name));
    if (MID)
    {
        MID->SetVectorParameterValue(TEXT("Color"), Color);  // BasicShapeMaterial uses "Color"
    }
    return MID;
}

// ============================================================================
// MAIN
// ============================================================================

int32 USBFixLevelCommandlet::Main(const FString& Params)
{
    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  Fixing L_PuranaGaon Level"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    // -------------------------------------------------------------------
    // Load the existing level
    // -------------------------------------------------------------------
    FString MapPath = TEXT("/Game/Maps/PuranaGaon/L_PuranaGaon");
    FString MapFile = FPackageName::LongPackageNameToFilename(MapPath, FPackageName::GetMapPackageExtension());

    if (!FPaths::FileExists(MapFile))
    {
        UE_LOG(LogTemp, Error, TEXT("L_PuranaGaon.umap not found! Run SBEnvironment first."));
        return 1;
    }

    UPackage* MapPkg = LoadPackage(nullptr, *MapPath, LOAD_None);
    if (!MapPkg)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to load map package!"));
        return 1;
    }
    MapPkg->FullyLoad();

    UWorld* World = nullptr;
    ForEachObjectWithPackage(MapPkg, [&World](UObject* Obj) {
        if (UWorld* W = Cast<UWorld>(Obj)) { World = W; return false; }
        return true;
    });

    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("No UWorld found in map package!"));
        return 1;
    }

    UE_LOG(LogTemp, Log, TEXT("Level loaded: %s"), *MapPath);

    // -------------------------------------------------------------------
    // Create colored materials
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Creating materials..."));

    // Village building materials (warm Indian village palette)
    UMaterialInstanceDynamic* Mat_Plaster    = CreateColorMat(World, "MI_Plaster",    FLinearColor(0.82f, 0.75f, 0.65f), 0.85f);
    UMaterialInstanceDynamic* Mat_Brick      = CreateColorMat(World, "MI_Brick",      FLinearColor(0.65f, 0.30f, 0.18f), 0.80f);
    UMaterialInstanceDynamic* Mat_Concrete   = CreateColorMat(World, "MI_Concrete",   FLinearColor(0.50f, 0.48f, 0.45f), 0.90f);
    UMaterialInstanceDynamic* Mat_Wood       = CreateColorMat(World, "MI_Wood",       FLinearColor(0.40f, 0.25f, 0.15f), 0.75f);
    UMaterialInstanceDynamic* Mat_Metal      = CreateColorMat(World, "MI_Metal",      FLinearColor(0.30f, 0.28f, 0.25f), 0.60f);
    UMaterialInstanceDynamic* Mat_RoofTile   = CreateColorMat(World, "MI_RoofTile",   FLinearColor(0.70f, 0.35f, 0.18f), 0.80f);
    UMaterialInstanceDynamic* Mat_Thatch     = CreateColorMat(World, "MI_Thatch",     FLinearColor(0.60f, 0.50f, 0.30f), 0.85f);

    // Environment materials
    UMaterialInstanceDynamic* Mat_Ground     = CreateColorMat(World, "MI_Ground",     FLinearColor(0.35f, 0.28f, 0.18f), 0.95f);  // Brown earth
    UMaterialInstanceDynamic* Mat_Road       = CreateColorMat(World, "MI_Road",       FLinearColor(0.45f, 0.35f, 0.22f), 0.90f);  // Dusty path
    UMaterialInstanceDynamic* Mat_TreeTrunk  = CreateColorMat(World, "MI_TreeTrunk",  FLinearColor(0.30f, 0.20f, 0.10f), 0.80f);  // Dark bark
    UMaterialInstanceDynamic* Mat_TreeCanopy = CreateColorMat(World, "MI_TreeCanopy", FLinearColor(0.15f, 0.40f, 0.12f), 0.85f);  // Dark green
    UMaterialInstanceDynamic* Mat_Bush       = CreateColorMat(World, "MI_Bush",       FLinearColor(0.20f, 0.45f, 0.15f), 0.85f);  // Green
    UMaterialInstanceDynamic* Mat_Rock       = CreateColorMat(World, "MI_Rock",       FLinearColor(0.40f, 0.38f, 0.35f), 0.90f);  // Grey stone
    UMaterialInstanceDynamic* Mat_Water      = CreateColorMat(World, "MI_Water",      FLinearColor(0.10f, 0.25f, 0.35f), 0.30f);  // Dark water
    UMaterialInstanceDynamic* Mat_Field      = CreateColorMat(World, "MI_Field",      FLinearColor(0.30f, 0.40f, 0.15f), 0.90f);  // Green-brown crops
    UMaterialInstanceDynamic* Mat_Hill       = CreateColorMat(World, "MI_Hill",       FLinearColor(0.25f, 0.35f, 0.18f), 0.95f);  // Dark green-brown
    UMaterialInstanceDynamic* Mat_FenceStone = CreateColorMat(World, "MI_FenceStone", FLinearColor(0.45f, 0.42f, 0.38f), 0.88f);  // Light grey

    // -------------------------------------------------------------------
    // Apply materials to all actors based on name/label
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Applying materials to actors..."));

    int32 FixedCount = 0;
    int32 DuplicateLightsRemoved = 0;
    bool bFoundPrimaryLight = false;

    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* Actor = *It;
        if (!Actor) continue;

        FString Label = Actor->GetActorLabel();
        FString Folder;
#if WITH_EDITOR
        Folder = Actor->GetFolderPath().ToString();
#endif

        // --- Apply materials to StaticMeshActors ---
        AStaticMeshActor* SMA = Cast<AStaticMeshActor>(Actor);
        if (SMA && SMA->GetStaticMeshComponent())
        {
            UStaticMeshComponent* SMC = SMA->GetStaticMeshComponent();
            UMaterialInterface* MatToApply = nullptr;

            // Building pieces — match by mesh name in label
            if (Label.Contains("SM_PG_Wall") || Label.Contains("WallCorner") || Label.Contains("WallBroken"))
            {
                MatToApply = Mat_Plaster;
            }
            else if (Label.Contains("Floor_Stone"))
            {
                MatToApply = Mat_Concrete;
            }
            else if (Label.Contains("Floor_Wood"))
            {
                MatToApply = Mat_Wood;
            }
            else if (Label.Contains("Roof_Tile"))
            {
                MatToApply = Mat_RoofTile;
            }
            else if (Label.Contains("Roof_Thatch"))
            {
                MatToApply = Mat_Thatch;
            }
            else if (Label.Contains("Roof_Flat"))
            {
                MatToApply = Mat_Concrete;
            }
            else if (Label.Contains("Door") || Label.Contains("Stair_Wood") || Label.Contains("Pillar_Wood") || Label.Contains("Fence_Wood") || Label.Contains("ShopFront"))
            {
                MatToApply = Mat_Wood;
            }
            else if (Label.Contains("Window") || Label.Contains("Gate"))
            {
                MatToApply = Mat_Metal;
            }
            else if (Label.Contains("Stair_Stone") || Label.Contains("Pillar_Stone"))
            {
                MatToApply = Mat_Concrete;
            }
            else if (Label.Contains("Fence_Stone"))
            {
                MatToApply = Mat_FenceStone;
            }
            // Environment pieces
            else if (Label.Contains("Tree_Trunk"))
            {
                MatToApply = Mat_TreeTrunk;
            }
            else if (Label.Contains("Tree_Canopy"))
            {
                MatToApply = Mat_TreeCanopy;
            }
            else if (Label.Contains("Bush"))
            {
                MatToApply = Mat_Bush;
            }
            else if (Label.Contains("Rock") || Label.Contains("PondRock"))
            {
                MatToApply = Mat_Rock;
            }
            else if (Label.Contains("Pond_Water"))
            {
                MatToApply = Mat_Water;
            }
            else if (Label.Contains("Road") || Label.Contains("Path"))
            {
                MatToApply = Mat_Road;
            }
            else if (Label.Contains("Field"))
            {
                MatToApply = Mat_Field;
            }
            else if (Label.Contains("Hill"))
            {
                MatToApply = Mat_Hill;
            }
            else if (Label.Contains("Ground") || Label.Contains("Terrain"))
            {
                MatToApply = Mat_Ground;
            }

            if (MatToApply)
            {
                for (int32 i = 0; i < SMC->GetNumMaterials(); ++i)
                {
                    SMC->SetMaterial(i, MatToApply);
                }
                FixedCount++;
            }
        }

        // --- Fix duplicate directional lights ---
        ADirectionalLight* DL = Cast<ADirectionalLight>(Actor);
        if (DL)
        {
            if (!bFoundPrimaryLight)
            {
                bFoundPrimaryLight = true;
                // Keep this one as primary
                DL->GetLightComponent()->SetIntensity(8.0f);
                DL->GetLightComponent()->SetLightColor(FColor(255, 240, 220));
                DL->SetActorRotation(FRotator(-50, 160, 0));
#if WITH_EDITOR
                DL->SetActorLabel(TEXT("Sun_Primary"));
#endif
            }
            else
            {
                // Remove duplicate
                DL->Destroy();
                DuplicateLightsRemoved++;
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("  Materials applied to %d actors"), FixedCount);
    UE_LOG(LogTemp, Log, TEXT("  Duplicate lights removed: %d"), DuplicateLightsRemoved);

    // -------------------------------------------------------------------
    // Save the level
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Saving level..."));

    MapPkg->MarkPackageDirty();
    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    bool bSaved = UPackage::SavePackage(MapPkg, World, *MapFile, SaveArgs);

    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  FIX COMPLETE"));
    UE_LOG(LogTemp, Log, TEXT("  Actors with materials: %d"), FixedCount);
    UE_LOG(LogTemp, Log, TEXT("  Duplicate lights removed: %d"), DuplicateLightsRemoved);
    UE_LOG(LogTemp, Log, TEXT("  Saved: %s"), bSaved ? TEXT("YES") : TEXT("NO"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    return 0;
}

#else
USBFixLevelCommandlet::USBFixLevelCommandlet() {}
int32 USBFixLevelCommandlet::Main(const FString& Params) { return 1; }
#endif
