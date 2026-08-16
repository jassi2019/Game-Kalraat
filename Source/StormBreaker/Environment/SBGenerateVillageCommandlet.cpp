// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBGenerateVillageCommandlet.h"

#if WITH_EDITOR

#include "Environment/SBVillageSpawner.h"
#include "Environment/SBModularBuilding.h"
#include "Environment/SBLootSpawnPoint.h"
#include "Environment/SBDayNightCycle.h"
#include "Environment/SBPlayerSpawnPoint.h"

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Atmosphere/AtmosphericFog.h"
#include "GameFramework/PlayerStart.h"

#include "FileHelpers.h"
#include "EditorLevelUtils.h"
#include "LevelEditorSubsystem.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

USBGenerateVillageCommandlet::USBGenerateVillageCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

// ============================================================================
// MESH PATHS
// ============================================================================

static const FString MESH_DIR = TEXT("/Game/Environment/PuranaGaon/Meshes/");
static const FString FBX_SOURCE = FPaths::ProjectDir() + TEXT("Assets/Blender/PuranaGaon/Export/");
static const FString LEVEL_PATH = TEXT("/Game/Maps/PuranaGaon/L_PuranaGaon");

static UStaticMesh* LoadOrImportMesh(const FString& MeshName)
{
    FString DestPath = MESH_DIR.LeftChop(1);
    FString PackagePath = DestPath + TEXT("/") + MeshName;
    FString AssetFilePath = FPackageName::LongPackageNameToFilename(PackagePath, FPackageName::GetAssetPackageExtension());

    // Try 1: LoadObject (works if asset registry indexed it)
    FString AssetPath = MESH_DIR + MeshName + TEXT(".") + MeshName;
    UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *AssetPath);
    if (Mesh) return Mesh;

    // Try 2: If .uasset exists on disk, load the package directly
    if (FPaths::FileExists(AssetFilePath))
    {
        UPackage* Pkg = LoadPackage(nullptr, *PackagePath, LOAD_NoWarn | LOAD_Quiet);
        if (Pkg)
        {
            Pkg->FullyLoad();
            Mesh = FindObject<UStaticMesh>(Pkg, *MeshName);
            if (!Mesh)
            {
                // Try finding any static mesh in the package
                ForEachObjectWithPackage(Pkg, [&Mesh](UObject* Obj)
                {
                    if (UStaticMesh* SM = Cast<UStaticMesh>(Obj))
                    {
                        Mesh = SM;
                        return false; // stop
                    }
                    return true; // continue
                });
            }
            if (Mesh)
            {
                UE_LOG(LogTemp, Log, TEXT("  Loaded from disk: %s"), *MeshName);
                return Mesh;
            }
        }
    }

    // Try importing from FBX
    FString FbxPath = FBX_SOURCE + MeshName + TEXT(".fbx");
    if (!FPaths::FileExists(FbxPath))
    {
        UE_LOG(LogTemp, Warning, TEXT("Mesh not found and FBX missing: %s"), *MeshName);
        return nullptr;
    }

    UE_LOG(LogTemp, Log, TEXT("Importing FBX: %s"), *FbxPath);

    UFbxFactory* FbxFactory = NewObject<UFbxFactory>();
    FbxFactory->AddToRoot();

    UFbxImportUI* ImportUI = NewObject<UFbxImportUI>();
    ImportUI->bImportMesh = true;
    ImportUI->bImportAsSkeletal = false;
    ImportUI->bImportMaterials = true;
    ImportUI->bImportTextures = false;
    ImportUI->bImportAnimations = false;
    ImportUI->bOverrideFullName = true;
    FbxFactory->SetDetectImportTypeOnImport(false);
    FbxFactory->ImportUI = ImportUI;

    bool bCancelled = false;
    UObject* ImportedObj = FbxFactory->ImportObject(
        UStaticMesh::StaticClass(),
        CreatePackage(*PackagePath),
        FName(*MeshName),
        RF_Public | RF_Standalone,
        FbxPath,
        nullptr,
        bCancelled
    );

    FbxFactory->RemoveFromRoot();

    if (ImportedObj)
    {
        Mesh = Cast<UStaticMesh>(ImportedObj);
        if (Mesh)
        {
            UPackage* Pkg = Mesh->GetOutermost();
            Pkg->MarkPackageDirty();
            FSavePackageArgs SaveArgs;
            SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
            SaveArgs.Error = nullptr;
            bool bSaved = UPackage::SavePackage(Pkg, Mesh, *AssetFilePath, SaveArgs);
            UE_LOG(LogTemp, Log, TEXT("  Imported%s: %s"), bSaved ? TEXT(" and saved") : TEXT(" (save failed)"), *MeshName);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("  Failed to import: %s"), *MeshName);
    }

    return Mesh;
}

// ============================================================================
// BUILDING PIECE HELPER
// ============================================================================

struct FPiece
{
    FString MeshName;
    FVector Location;
    float Yaw;
};

static void SpawnBuildingFromPieces(
    UWorld* World,
    const FName& BuildingID,
    const FVector& WorldLocation,
    float WorldYaw,
    const TArray<FPiece>& Pieces,
    TMap<FString, UStaticMesh*>& MeshCache)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASBModularBuilding* Building = World->SpawnActor<ASBModularBuilding>(
        ASBModularBuilding::StaticClass(),
        WorldLocation,
        FRotator(0, WorldYaw, 0),
        Params);

    if (!Building) return;

    // Set root to Movable so static children can attach
    Building->GetRootComponent()->SetMobility(EComponentMobility::Movable);

    Building->BuildingID = BuildingID;
    Building->OwningPOIID = FName("PuranaGaon");

#if WITH_EDITOR
    Building->SetFolderPath(FName(TEXT("PuranaGaon/Generated/Buildings")));
    Building->SetActorLabel(BuildingID.ToString());
#endif

    for (int32 i = 0; i < Pieces.Num(); ++i)
    {
        const FPiece& P = Pieces[i];
        UStaticMesh* Mesh = nullptr;

        if (UStaticMesh** Found = MeshCache.Find(P.MeshName))
        {
            Mesh = *Found;
        }
        else
        {
            Mesh = LoadOrImportMesh(P.MeshName);
            MeshCache.Add(P.MeshName, Mesh);
        }

        if (!Mesh) continue;

        FName CompName = *FString::Printf(TEXT("P_%s_%d"), *BuildingID.ToString(), i);
        UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Building, CompName);
        Comp->SetStaticMesh(Mesh);
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetCollisionProfileName(TEXT("BlockAll"));
        Comp->AttachToComponent(Building->GetRootComponent(),
            FAttachmentTransformRules::KeepRelativeTransform);
        Comp->SetRelativeLocation(P.Location);
        Comp->SetRelativeRotation(FRotator(0, P.Yaw, 0));
        Comp->RegisterComponent();
    }

    Building->RegisterAllComponents();
}

// ============================================================================
// MAIN
// ============================================================================

int32 USBGenerateVillageCommandlet::Main(const FString& Params)
{
    UE_LOG(LogTemp, Log, TEXT(""));
    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  KAALRAAT — Purana Gaon Auto Generator"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    // -------------------------------------------------------------------
    // Step 1: Pre-load / import all 24 meshes
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 1: Loading meshes..."));

    TMap<FString, UStaticMesh*> MeshCache;
    const TArray<FString> AllMeshNames = {
        "SM_PG_Wall", "SM_PG_Wall_Half", "SM_PG_Wall_Door", "SM_PG_Wall_Window",
        "SM_PG_WallCorner", "SM_PG_WallBroken",
        "SM_PG_Floor_Stone", "SM_PG_Floor_Wood",
        "SM_PG_Roof_Tile", "SM_PG_Roof_Thatch", "SM_PG_Roof_Flat",
        "SM_PG_Door", "SM_PG_Door_Broken", "SM_PG_DoorFrame",
        "SM_PG_WindowFrame", "SM_PG_WindowBars",
        "SM_PG_Stair_Stone", "SM_PG_Stair_Wood",
        "SM_PG_Pillar_Stone", "SM_PG_Pillar_Wood",
        "SM_PG_Fence_Wood", "SM_PG_Fence_Stone",
        "SM_PG_ShopFront", "SM_PG_Gate"
    };

    int32 LoadedCount = 0;
    for (const FString& Name : AllMeshNames)
    {
        UStaticMesh* M = LoadOrImportMesh(Name);
        MeshCache.Add(Name, M);
        if (M) LoadedCount++;
    }
    UE_LOG(LogTemp, Log, TEXT("  Loaded %d / %d meshes"), LoadedCount, AllMeshNames.Num());

    if (LoadedCount == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("No meshes loaded! Cannot generate village."));
        return 1;
    }

    // -------------------------------------------------------------------
    // Step 2: Create or open the level
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 2: Creating level L_PuranaGaon..."));

    UWorld* World = UEditorLoadingAndSavingUtils::NewMapFromTemplate(
        TEXT("/Engine/Maps/Templates/Template_Default"), false);

    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to create new level!"));
        return 1;
    }

    UE_LOG(LogTemp, Log, TEXT("  Level created."));

    // -------------------------------------------------------------------
    // Step 3: Add lighting (SkyAtmosphere, DirectionalLight, SkyLight, Fog)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 3: Setting up lighting..."));

    {
        FActorSpawnParameters SP;
        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        // Directional light (sun)
        ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(
            ADirectionalLight::StaticClass(), FVector::ZeroVector, FRotator(-45, 30, 0), SP);
        if (Sun)
        {
            Sun->GetLightComponent()->SetIntensity(10.0f);
            Sun->SetActorLabel(TEXT("Sun"));
#if WITH_EDITOR
            Sun->SetFolderPath(FName(TEXT("PuranaGaon/Lighting")));
#endif
        }

        // Sky light
        ASkyLight* Sky = World->SpawnActor<ASkyLight>(
            ASkyLight::StaticClass(), FVector(0, 0, 5000), FRotator::ZeroRotator, SP);
        if (Sky)
        {
            Sky->GetLightComponent()->SetIntensity(3.0f);
            Sky->GetLightComponent()->bRealTimeCapture = true;
            Sky->SetActorLabel(TEXT("SkyLight"));
#if WITH_EDITOR
            Sky->SetFolderPath(FName(TEXT("PuranaGaon/Lighting")));
#endif
        }

        // Exponential height fog
        AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(
            AExponentialHeightFog::StaticClass(), FVector(0, 0, 500), FRotator::ZeroRotator, SP);
        if (Fog)
        {
            Fog->GetComponent()->SetFogDensity(0.003f);
            Fog->SetActorLabel(TEXT("HeightFog"));
#if WITH_EDITOR
            Fog->SetFolderPath(FName(TEXT("PuranaGaon/Lighting")));
#endif
        }
    }

    // -------------------------------------------------------------------
    // Step 4: Generate all 12 buildings (exact Phase 3B layout)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 4: Generating 12 buildings..."));

    // Helper macro for readability
    #define P(mesh, x, y, z, yaw) FPiece{TEXT(mesh), FVector(x, y, z), yaw}

    struct FBuildingDef
    {
        FName ID;
        FVector Loc;
        float Yaw;
        TArray<FPiece> Pieces;
    };

    TArray<FBuildingDef> AllBuildings;

    // --- 1. PG_House_S_1 ---
    { FBuildingDef B; B.ID = "PG_House_S_1"; B.Loc = FVector(-2500, -2000, 0); B.Yaw = 15;
      B.Pieces = {
        P("SM_PG_Wall_Door",   0, 0, 0, 0), P("SM_PG_Wall_Half",  400, 0, 0, 0),
        P("SM_PG_Wall",        0, 500, 0, 0), P("SM_PG_Wall_Half", 400, 500, 0, 0),
        P("SM_PG_Wall_Window", 0, 0, 0, 90), P("SM_PG_Wall",       600, 0, 0, 90),
        P("SM_PG_Floor_Stone", 100, 50, 0, 0), P("SM_PG_Roof_Tile", 0, 0, 300, 0),
        P("SM_PG_DoorFrame",   200, 0, 0, 0),
        P("SM_PG_WallCorner",  0, 0, 0, 0), P("SM_PG_WallCorner", 600, 0, 0, 90),
      }; AllBuildings.Add(B); }

    // --- 2. PG_House_S_2 ---
    { FBuildingDef B; B.ID = "PG_House_S_2"; B.Loc = FVector(1500, -1000, 0); B.Yaw = -20;
      B.Pieces = {
        P("SM_PG_Wall_Door",   0, 0, 0, 0), P("SM_PG_Wall_Half",  400, 0, 0, 0),
        P("SM_PG_Wall_Window", 0, 600, 0, 0),
        P("SM_PG_Wall",        0, 0, 0, 90), P("SM_PG_Wall_Window", 500, 0, 0, 90),
        P("SM_PG_Floor_Stone", 50, 50, 0, 0), P("SM_PG_Roof_Thatch", 0, 0, 300, 0),
        P("SM_PG_DoorFrame",   200, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 3. PG_House_S_3 ---
    { FBuildingDef B; B.ID = "PG_House_S_3"; B.Loc = FVector(-2000, 2000, 0); B.Yaw = 45;
      B.Pieces = {
        P("SM_PG_Wall_Door", 0, 0, 0, 0), P("SM_PG_Wall", 0, 500, 0, 0),
        P("SM_PG_Wall",      0, 0, 0, 90), P("SM_PG_Wall", 400, 0, 0, 90),
        P("SM_PG_Floor_Stone", 0, 50, 0, 0), P("SM_PG_Roof_Thatch", 0, 0, 300, 0),
        P("SM_PG_DoorFrame", 150, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 4. PG_House_S_4 (damaged) ---
    { FBuildingDef B; B.ID = "PG_House_S_4"; B.Loc = FVector(-1500, 3500, 0); B.Yaw = -10;
      B.Pieces = {
        P("SM_PG_Wall_Door",   0, 0, 0, 0), P("SM_PG_WallBroken", 0, 500, 0, 0),
        P("SM_PG_Wall_Window", 0, 0, 0, 90), P("SM_PG_Wall_Half",  500, 0, 0, 90),
        P("SM_PG_Wall_Door",   500, 200, 0, 90),
        P("SM_PG_Floor_Stone", 50, 50, 0, 0), P("SM_PG_Roof_Tile", -30, -30, 300, 0),
        P("SM_PG_DoorFrame",   200, 0, 0, 0), P("SM_PG_Door_Broken", 200, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 5. PG_House_M_1 (2-room) ---
    { FBuildingDef B; B.ID = "PG_House_M_1"; B.Loc = FVector(-2000, -500, 0); B.Yaw = 5;
      B.Pieces = {
        P("SM_PG_Wall_Door",   0, 0, 0, 0), P("SM_PG_Wall_Door", 400, 0, 0, 0),
        P("SM_PG_Wall_Window", 0, 600, 0, 0), P("SM_PG_Wall_Window", 400, 600, 0, 0),
        P("SM_PG_Wall",        0, 0, 0, 90), P("SM_PG_Wall_Half", 0, 400, 0, 90),
        P("SM_PG_Wall",        800, 0, 0, 90), P("SM_PG_Wall_Half", 800, 400, 0, 90),
        P("SM_PG_Wall_Door",   400, 0, 0, 90), // interior
        P("SM_PG_Floor_Stone", 0, 0, 0, 0), P("SM_PG_Floor_Stone", 400, 0, 0, 0),
        P("SM_PG_Roof_Tile",   0, 0, 300, 0), P("SM_PG_Roof_Tile", 400, 0, 300, 0),
        P("SM_PG_DoorFrame",   200, 0, 0, 0), P("SM_PG_DoorFrame", 600, 0, 0, 0),
        P("SM_PG_Door",        200, 0, 0, 0),
        P("SM_PG_DoorFrame",   800, 300, 0, 90),
        P("SM_PG_Pillar_Stone", 0, 0, 0, 0), P("SM_PG_Pillar_Stone", 800, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 6. PG_House_M_2 ---
    { FBuildingDef B; B.ID = "PG_House_M_2"; B.Loc = FVector(1000, 2500, 0); B.Yaw = -30;
      B.Pieces = {
        P("SM_PG_Wall_Door",   0, 0, 0, 0), P("SM_PG_Wall", 400, 0, 0, 0),
        P("SM_PG_Wall",        0, 600, 0, 0), P("SM_PG_Wall_Window", 400, 600, 0, 0),
        P("SM_PG_Wall_Window", 0, 0, 0, 90), P("SM_PG_Wall_Half", 0, 400, 0, 90),
        P("SM_PG_Wall",        800, 0, 0, 90), P("SM_PG_Wall_Half", 800, 400, 0, 90),
        P("SM_PG_Wall_Door",   400, 100, 0, 90), // interior
        P("SM_PG_Floor_Stone", 0, 0, 0, 0), P("SM_PG_Floor_Wood", 400, 0, 0, 0),
        P("SM_PG_Roof_Thatch", 0, 0, 300, 0), P("SM_PG_Roof_Thatch", 400, 0, 300, 0),
        P("SM_PG_DoorFrame",   200, 0, 0, 0), P("SM_PG_Door", 200, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 7. PG_House_2S_1 (two-story) ---
    { FBuildingDef B; B.ID = "PG_House_2S_1"; B.Loc = FVector(1500, 1000, 0); B.Yaw = 0;
      B.Pieces = {
        // Ground floor
        P("SM_PG_Wall_Door",   0, 0, 0, 0), P("SM_PG_Wall_Half", 400, 0, 0, 0),
        P("SM_PG_Wall_Window", 0, 700, 0, 0), P("SM_PG_Wall_Half", 400, 700, 0, 0),
        P("SM_PG_Wall_Window", 0, 0, 0, 90), P("SM_PG_Wall", 0, 400, 0, 90),
        P("SM_PG_Wall_Door",   700, 0, 0, 90), P("SM_PG_Wall", 700, 400, 0, 90),
        P("SM_PG_Floor_Stone", 150, 150, 0, 0),
        // First floor
        P("SM_PG_Wall_Window", 0, 0, 300, 0), P("SM_PG_Wall_Half", 400, 0, 300, 0),
        P("SM_PG_Wall",        0, 700, 300, 0), P("SM_PG_Wall_Half", 400, 700, 300, 0),
        P("SM_PG_Wall_Window", 0, 0, 300, 90), P("SM_PG_Wall_Window", 0, 400, 300, 90),
        P("SM_PG_Wall",        700, 0, 300, 90), P("SM_PG_Wall", 700, 400, 300, 90),
        P("SM_PG_Floor_Wood",  150, 150, 300, 0),
        // Stair
        P("SM_PG_Stair_Stone", 500, 100, 0, 0),
        // Flat roof (walkable)
        P("SM_PG_Roof_Flat",   0, 0, 600, 0), P("SM_PG_Roof_Flat", 400, 0, 600, 0),
        // Doors
        P("SM_PG_DoorFrame",   200, 0, 0, 0), P("SM_PG_DoorFrame", 700, 200, 0, 90),
        P("SM_PG_Door",        200, 0, 0, 0), P("SM_PG_Door", 700, 200, 0, 90),
        // Balcony
        P("SM_PG_Roof_Flat",   -50, 0, 300, 0),
        // Corner pillars
        P("SM_PG_Pillar_Stone", 0, 0, 0, 0), P("SM_PG_Pillar_Stone", 700, 0, 0, 0),
        P("SM_PG_Pillar_Stone", 0, 700, 0, 0), P("SM_PG_Pillar_Stone", 700, 700, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 8. PG_Shop_1 ---
    { FBuildingDef B; B.ID = "PG_Shop_1"; B.Loc = FVector(1000, -2500, 0); B.Yaw = -5;
      B.Pieces = {
        P("SM_PG_ShopFront",  0, 0, 0, 0), P("SM_PG_Wall", 0, 400, 0, 0),
        P("SM_PG_Wall",       0, 0, 0, 90), P("SM_PG_Wall", 400, 0, 0, 90),
        P("SM_PG_Floor_Stone", 0, 0, 0, 0), P("SM_PG_Roof_Flat", 0, 0, 300, 0),
        P("SM_PG_Pillar_Wood", 0, 0, 0, 0), P("SM_PG_Pillar_Wood", 400, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 9. PG_Shop_2 ---
    { FBuildingDef B; B.ID = "PG_Shop_2"; B.Loc = FVector(-2500, 1500, 0); B.Yaw = 25;
      B.Pieces = {
        P("SM_PG_ShopFront",   0, 0, 0, 0), P("SM_PG_Wall_Window", 0, 400, 0, 0),
        P("SM_PG_Wall",        0, 0, 0, 90),
        P("SM_PG_Wall_Half",   500, 0, 0, 90), P("SM_PG_Wall_Half", 500, 200, 0, 90),
        P("SM_PG_Floor_Stone", 50, 0, 0, 0), P("SM_PG_Roof_Tile", -30, -50, 300, 0),
        P("SM_PG_Pillar_Wood", 0, 0, 0, 0), P("SM_PG_Pillar_Wood", 500, 0, 0, 0),
      }; AllBuildings.Add(B); }

    // --- 10. PG_Well ---
    { FBuildingDef B; B.ID = "PG_Well"; B.Loc = FVector(0, 0, 0); B.Yaw = 0;
      B.Pieces = {
        P("SM_PG_Fence_Stone", -100, 100, 0, 0), P("SM_PG_Fence_Stone", -100, -100, 0, 0),
        P("SM_PG_Fence_Stone", 100, -100, 0, 90), P("SM_PG_Fence_Stone", -100, -100, 0, 90),
        P("SM_PG_Pillar_Wood", -100, -100, 0, 0), P("SM_PG_Pillar_Wood", 100, -100, 0, 0),
        P("SM_PG_Fence_Wood",  -100, 0, 200, 0),
      }; AllBuildings.Add(B); }

    // --- 11. PG_Ruin_1 ---
    { FBuildingDef B; B.ID = "PG_Ruin_1"; B.Loc = FVector(1500, 3500, 0); B.Yaw = 60;
      B.Pieces = {
        P("SM_PG_WallBroken", 0, 0, 0, 0), P("SM_PG_WallBroken", 0, 400, 0, 0),
        P("SM_PG_Wall_Half",  0, 0, 0, 90), P("SM_PG_WallBroken", 400, 0, 0, 90),
        P("SM_PG_Floor_Stone", 0, 0, 0, 0),
        P("SM_PG_Fence_Wood", 50, 200, 0, 35), P("SM_PG_Door_Broken", 150, 100, 0, -20),
      }; AllBuildings.Add(B); }

    // --- 12. PG_Compound ---
    { FBuildingDef B; B.ID = "PG_Compound"; B.Loc = FVector(0, 3000, 0); B.Yaw = 0;
      B.Pieces = {
        P("SM_PG_Fence_Stone", -800, 400, 0, 0), P("SM_PG_Fence_Stone", -400, 400, 0, 0),
        P("SM_PG_Fence_Stone", -800, -400, 0, 0), P("SM_PG_Fence_Stone", -400, -400, 0, 0),
        P("SM_PG_Fence_Stone", -800, -400, 0, 90), P("SM_PG_Fence_Stone", -800, 0, 0, 90),
        P("SM_PG_Gate",        0, -400, 0, 0),
      }; AllBuildings.Add(B); }

    #undef P

    int32 TotalPieces = 0;
    for (const FBuildingDef& BD : AllBuildings)
    {
        SpawnBuildingFromPieces(World, BD.ID, BD.Loc, BD.Yaw, BD.Pieces, MeshCache);
        TotalPieces += BD.Pieces.Num();
        UE_LOG(LogTemp, Log, TEXT("  Built: %s (%d pieces)"), *BD.ID.ToString(), BD.Pieces.Num());
    }
    UE_LOG(LogTemp, Log, TEXT("  Total: %d buildings, %d pieces"), AllBuildings.Num(), TotalPieces);

    // -------------------------------------------------------------------
    // Step 5: Spawn 40 loot markers
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 5: Placing 40 loot markers..."));

    struct FLootDef { FName ID; FVector Loc; FName BuildingID; };
    const TArray<FLootDef> LootDefs = {
        {"PG_Loot_001", FVector(-2300,-1800,10), "PG_House_S_1"},
        {"PG_Loot_002", FVector(-2400,-1900,10), "PG_House_S_1"},
        {"PG_Loot_003", FVector(1600,-900,10),   "PG_House_S_2"},
        {"PG_Loot_004", FVector(1700,-800,10),   "PG_House_S_2"},
        {"PG_Loot_005", FVector(-1900,2100,10),  "PG_House_S_3"},
        {"PG_Loot_006", FVector(-1800,2200,10),  "PG_House_S_3"},
        {"PG_Loot_007", FVector(-1400,3600,10),  "PG_House_S_4"},
        {"PG_Loot_008", FVector(-1500,3700,10),  "PG_House_S_4"},
        {"PG_Loot_009", FVector(-1300,3550,10),  "PG_House_S_4"},
        {"PG_Loot_010", FVector(-1900,-400,10),  "PG_House_M_1"},
        {"PG_Loot_011", FVector(-1800,-300,10),  "PG_House_M_1"},
        {"PG_Loot_012", FVector(-1700,-500,10),  "PG_House_M_1"},
        {"PG_Loot_013", FVector(-2000,-200,10),  "PG_House_M_1"},
        {"PG_Loot_014", FVector(1100,2600,10),   "PG_House_M_2"},
        {"PG_Loot_015", FVector(1200,2700,10),   "PG_House_M_2"},
        {"PG_Loot_016", FVector(1000,2800,10),   "PG_House_M_2"},
        {"PG_Loot_017", FVector(1300,2550,10),   "PG_House_M_2"},
        {"PG_Loot_018", FVector(1600,1100,10),   "PG_House_2S_1"},
        {"PG_Loot_019", FVector(1700,1200,10),   "PG_House_2S_1"},
        {"PG_Loot_020", FVector(1800,1050,10),   "PG_House_2S_1"},
        {"PG_Loot_021", FVector(1600,1100,310),  "PG_House_2S_1"},
        {"PG_Loot_022", FVector(1700,1200,310),  "PG_House_2S_1"},
        {"PG_Loot_023", FVector(1100,-2400,10),  "PG_Shop_1"},
        {"PG_Loot_024", FVector(1200,-2350,95),  "PG_Shop_1"},
        {"PG_Loot_025", FVector(1050,-2300,10),  "PG_Shop_1"},
        {"PG_Loot_026", FVector(-2400,1600,10),  "PG_Shop_2"},
        {"PG_Loot_027", FVector(-2350,1700,95),  "PG_Shop_2"},
        {"PG_Loot_028", FVector(-2450,1550,10),  "PG_Shop_2"},
        {"PG_Loot_029", FVector(50,50,10),       "PG_Well"},
        {"PG_Loot_030", FVector(1600,3600,10),   "PG_Ruin_1"},
        {"PG_Loot_031", FVector(1550,3650,10),   "PG_Ruin_1"},
        {"PG_Loot_032", FVector(150,-150,5),     NAME_None},
        {"PG_Loot_033", FVector(0,-2800,5),      NAME_None},
        {"PG_Loot_034", FVector(-200,3200,5),    NAME_None},
        {"PG_Loot_035", FVector(900,-2500,95),   NAME_None},
        {"PG_Loot_036", FVector(-2600,1450,75),  NAME_None},
        {"PG_Loot_037", FVector(-2800,-1500,5),  NAME_None},
        {"PG_Loot_038", FVector(2500,500,5),     NAME_None},
        {"PG_Loot_039", FVector(-2200,-1200,5),  NAME_None},
        {"PG_Loot_040", FVector(200,4000,5),     NAME_None},
    };

    FActorSpawnParameters LootSP;
    LootSP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    for (const FLootDef& LD : LootDefs)
    {
        ASBLootSpawnPoint* Loot = World->SpawnActor<ASBLootSpawnPoint>(
            ASBLootSpawnPoint::StaticClass(), LD.Loc, FRotator::ZeroRotator, LootSP);
        if (Loot)
        {
            Loot->OwningPOIID = FName("PuranaGaon");
            Loot->OwningBuildingID = LD.BuildingID;
            Loot->LootTier = LD.BuildingID.IsNone() ? ESBLootTier::Medium : ESBLootTier::High;
#if WITH_EDITOR
            Loot->SetFolderPath(FName(TEXT("PuranaGaon/Generated/LootSpawns")));
            Loot->SetActorLabel(LD.ID.ToString());
#endif
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Placed %d loot markers"), LootDefs.Num());

    // -------------------------------------------------------------------
    // Step 6: Add PlayerStart
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 6: Placing PlayerStart..."));

    APlayerStart* PS = World->SpawnActor<APlayerStart>(
        APlayerStart::StaticClass(), FVector(-3000, -3000, 100), FRotator(0, 45, 0), LootSP);
    if (PS)
    {
#if WITH_EDITOR
        PS->SetFolderPath(FName(TEXT("PuranaGaon/Gameplay")));
        PS->SetActorLabel(TEXT("PlayerStart_Village_Entrance"));
#endif
    }

    // -------------------------------------------------------------------
    // Step 7: Save the level
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 7: Saving level..."));

    // Ensure maps directory exists
    FString MapsDir = FPaths::ProjectContentDir() + TEXT("Maps/PuranaGaon/");
    IFileManager::Get().MakeDirectory(*MapsDir, true);

    FString PackageName = LEVEL_PATH;
    FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());

    UPackage* LevelPackage = World->GetOutermost();
    bool bRenamed = LevelPackage->Rename(*FPackageName::GetShortName(PackageName), nullptr, REN_DontCreateRedirectors);

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    bool bSaved = UPackage::SavePackage(LevelPackage, World, *FileName, SaveArgs);

    if (bSaved)
    {
        UE_LOG(LogTemp, Log, TEXT("  Level saved: %s"), *FileName);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("  Failed to save level to: %s"), *FileName);
    }

    // -------------------------------------------------------------------
    // Summary
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT(""));
    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  GENERATION COMPLETE"));
    UE_LOG(LogTemp, Log, TEXT("  Buildings: %d"), AllBuildings.Num());
    UE_LOG(LogTemp, Log, TEXT("  Mesh pieces: %d"), TotalPieces);
    UE_LOG(LogTemp, Log, TEXT("  Loot markers: %d"), LootDefs.Num());
    UE_LOG(LogTemp, Log, TEXT("  Level: %s"), *LEVEL_PATH);
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    return 0;
}

#else // !WITH_EDITOR

USBGenerateVillageCommandlet::USBGenerateVillageCommandlet() {}
int32 USBGenerateVillageCommandlet::Main(const FString& Params) { return 1; }

#endif
