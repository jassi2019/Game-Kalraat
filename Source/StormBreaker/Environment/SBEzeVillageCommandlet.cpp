// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBEzeVillageCommandlet.h"

#if WITH_EDITOR

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "GameFramework/PlayerStart.h"

#include "FileHelpers.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"
#include "Factories/TextureFactory.h"

USBEzeVillageCommandlet::USBEzeVillageCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

static UStaticMesh* ImportFBX(const FString& FbxPath, const FString& DestPackagePath, const FString& AssetName)
{
    if (!FPaths::FileExists(FbxPath))
    {
        UE_LOG(LogTemp, Error, TEXT("FBX not found: %s"), *FbxPath);
        return nullptr;
    }

    // Check if already imported
    FString AssetFullPath = DestPackagePath + TEXT("/") + AssetName + TEXT(".") + AssetName;
    UStaticMesh* Existing = LoadObject<UStaticMesh>(nullptr, *AssetFullPath);
    if (Existing)
    {
        UE_LOG(LogTemp, Log, TEXT("  Already imported: %s"), *AssetName);
        return Existing;
    }

    // Check disk
    FString UAssetPath = FPackageName::LongPackageNameToFilename(
        DestPackagePath + TEXT("/") + AssetName, FPackageName::GetAssetPackageExtension());
    if (FPaths::FileExists(UAssetPath))
    {
        UPackage* Pkg = LoadPackage(nullptr, *(DestPackagePath + TEXT("/") + AssetName), LOAD_NoWarn);
        if (Pkg)
        {
            Pkg->FullyLoad();
            UStaticMesh* Found = nullptr;
            ForEachObjectWithPackage(Pkg, [&Found](UObject* Obj) {
                if (UStaticMesh* SM = Cast<UStaticMesh>(Obj)) { Found = SM; return false; }
                return true;
            });
            if (Found)
            {
                UE_LOG(LogTemp, Log, TEXT("  Loaded from disk: %s"), *AssetName);
                return Found;
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("  Importing FBX: %s"), *FbxPath);

    UFbxFactory* Factory = NewObject<UFbxFactory>();
    Factory->AddToRoot();

    UFbxImportUI* ImportUI = NewObject<UFbxImportUI>();
    ImportUI->bImportMesh = true;
    ImportUI->bImportAsSkeletal = false;
    ImportUI->bImportMaterials = true;
    ImportUI->bImportTextures = true;
    ImportUI->bImportAnimations = false;
    ImportUI->bOverrideFullName = true;
    Factory->SetDetectImportTypeOnImport(false);
    Factory->ImportUI = ImportUI;

    bool bCancelled = false;
    UObject* Imported = Factory->ImportObject(
        UStaticMesh::StaticClass(),
        CreatePackage(*(DestPackagePath + TEXT("/") + AssetName)),
        FName(*AssetName),
        RF_Public | RF_Standalone,
        FbxPath,
        nullptr,
        bCancelled
    );

    Factory->RemoveFromRoot();

    UStaticMesh* Mesh = Cast<UStaticMesh>(Imported);
    if (Mesh)
    {
        UPackage* Pkg = Mesh->GetOutermost();
        Pkg->MarkPackageDirty();
        FSavePackageArgs SaveArgs;
        SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
        UPackage::SavePackage(Pkg, Mesh, *UAssetPath, SaveArgs);
        UE_LOG(LogTemp, Log, TEXT("  Imported and saved: %s"), *AssetName);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("  Failed to import FBX!"));
    }

    return Mesh;
}

int32 USBEzeVillageCommandlet::Main(const FString& Params)
{
    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  Eze Village France — Level Generator"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    // -------------------------------------------------------------------
    // Step 1: Import the Eze Village FBX
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 1: Importing Eze Village FBX..."));

    FString FbxPath = FPaths::ProjectDir() + TEXT("Assets/EzeVillage/Eze_France.fbx");
    FString DestPath = TEXT("/Game/Environment/EzeVillage");

    UStaticMesh* VillageMesh = ImportFBX(FbxPath, DestPath, TEXT("SM_EzeVillage"));

    if (!VillageMesh)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to import Eze Village mesh!"));
        return 1;
    }

    // -------------------------------------------------------------------
    // Step 2: Create the level
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 2: Creating level..."));

    UWorld* World = UEditorLoadingAndSavingUtils::NewMapFromTemplate(
        TEXT("/Engine/Maps/Templates/Template_Default"), false);

    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to create level!"));
        return 1;
    }

    FActorSpawnParameters SP;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // -------------------------------------------------------------------
    // Step 3: Place the village mesh
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 3: Placing Eze Village mesh..."));

    AStaticMeshActor* VillageActor = World->SpawnActor<AStaticMeshActor>(
        AStaticMeshActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);

    if (VillageActor)
    {
        VillageActor->GetStaticMeshComponent()->SetStaticMesh(VillageMesh);
        VillageActor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
        VillageActor->SetActorScale3D(FVector(100.0f)); // FBX photogrammetry usually needs scaling
#if WITH_EDITOR
        VillageActor->SetActorLabel(TEXT("EzeVillage_Main"));
        VillageActor->SetFolderPath(FName(TEXT("EzeVillage")));
#endif
    }

    // -------------------------------------------------------------------
    // Step 4: Lighting
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 4: Setting up lighting..."));

    // Sun
    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(
        ADirectionalLight::StaticClass(), FVector(0, 0, 50000), FRotator(-45, 160, 0), SP);
    if (Sun)
    {
        Sun->GetLightComponent()->SetIntensity(10.0f);
        Sun->GetLightComponent()->SetLightColor(FColor(255, 245, 225));
#if WITH_EDITOR
        Sun->SetActorLabel(TEXT("Sun"));
        Sun->SetFolderPath(FName(TEXT("EzeVillage/Lighting")));
#endif
    }

    // Sky Light
    ASkyLight* Sky = World->SpawnActor<ASkyLight>(
        ASkyLight::StaticClass(), FVector(0, 0, 50000), FRotator::ZeroRotator, SP);
    if (Sky)
    {
        Sky->GetLightComponent()->SetIntensity(3.0f);
        Sky->GetLightComponent()->bRealTimeCapture = true;
#if WITH_EDITOR
        Sky->SetActorLabel(TEXT("SkyLight"));
        Sky->SetFolderPath(FName(TEXT("EzeVillage/Lighting")));
#endif
    }

    // Fog
    AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(
        AExponentialHeightFog::StaticClass(), FVector(0, 0, 1000), FRotator::ZeroRotator, SP);
    if (Fog)
    {
        Fog->GetComponent()->SetFogDensity(0.002f);
#if WITH_EDITOR
        Fog->SetActorLabel(TEXT("Fog"));
        Fog->SetFolderPath(FName(TEXT("EzeVillage/Lighting")));
#endif
    }

    // -------------------------------------------------------------------
    // Step 5: PlayerStart
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 5: Placing PlayerStart..."));

    APlayerStart* PS = World->SpawnActor<APlayerStart>(
        APlayerStart::StaticClass(), FVector(0, 0, 500), FRotator::ZeroRotator, SP);
    if (PS)
    {
#if WITH_EDITOR
        PS->SetActorLabel(TEXT("PlayerStart"));
        PS->SetFolderPath(FName(TEXT("EzeVillage/Gameplay")));
#endif
    }

    // -------------------------------------------------------------------
    // Step 6: Save the level
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Step 6: Saving level..."));

    FString MapsDir = FPaths::ProjectContentDir() + TEXT("Maps/EzeVillage/");
    IFileManager::Get().MakeDirectory(*MapsDir, true);

    FString PackageName = TEXT("/Game/Maps/EzeVillage/L_EzeVillage");
    FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());

    UPackage* LevelPkg = World->GetOutermost();
    LevelPkg->Rename(*FPackageName::GetShortName(PackageName), nullptr, REN_DontCreateRedirectors);

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    bool bSaved = UPackage::SavePackage(LevelPkg, World, *FileName, SaveArgs);

    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  EZE VILLAGE LEVEL COMPLETE"));
    UE_LOG(LogTemp, Log, TEXT("  Mesh: SM_EzeVillage"));
    UE_LOG(LogTemp, Log, TEXT("  Level: %s"), *PackageName);
    UE_LOG(LogTemp, Log, TEXT("  Saved: %s"), bSaved ? TEXT("YES") : TEXT("NO"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    return 0;
}

#else
USBEzeVillageCommandlet::USBEzeVillageCommandlet() {}
int32 USBEzeVillageCommandlet::Main(const FString& Params) { return 1; }
#endif
