// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBSliceLandscapeCommandlet.h"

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

#include "Landscape.h"
#include "LandscapeProxy.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeEditTypes.h"
#include "Materials/MaterialExpressionLandscapeLayerBlend.h"
#include "Materials/MaterialExpressionLandscapeLayerCoords.h"

#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "MaterialEditingLibrary.h"

#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "AutomatedAssetImportData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "FileHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

USBSliceLandscapeCommandlet::USBSliceLandscapeCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

namespace
{
    int32 SliceSize = 1009;                    // vertices per side, 1 px = 1 m (Height.r16 ke size se tay hota hai)
    const FString SliceDir = TEXT("/Game/Environment/Slice1km");

    struct FSliceLayer
    {
        const TCHAR* Name;
        const TCHAR* Texture;   // Poly Haven folder name
    };

    // Order matters: first entry is the base layer.
    const FSliceLayer SliceLayers[] = {
        { TEXT("Grass"),     TEXT("sparse_grass") },
        { TEXT("Forest"),    TEXT("forest_ground_04") },
        { TEXT("Mud"),       TEXT("brown_mud_03") },
        { TEXT("Rock"),      TEXT("rock_face_03") },
        { TEXT("Riverbank"), TEXT("river_small_rocks") },
        { TEXT("Dirt"),      TEXT("dry_mud_field_001") },
        { TEXT("Swamp"),     TEXT("brown_mud_leaves_01") },
    };

    template <typename T>
    T* MakeAsset(const FString& PackagePath, const FString& AssetName)
    {
        const FString PackageName = PackagePath / AssetName;
        UPackage* Pkg = CreatePackage(*PackageName);
        Pkg->FullyLoad();
        if (T* Existing = FindObject<T>(Pkg, *AssetName))
        {
            return Existing;
        }
        T* Obj = NewObject<T>(Pkg, *AssetName, RF_Public | RF_Standalone);
        FAssetRegistryModule::AssetCreated(Obj);
        Pkg->MarkPackageDirty();
        return Obj;
    }

    UTexture2D* ImportTexture(const FString& File, bool bNormal)
    {
        if (!FPaths::FileExists(File))
        {
            UE_LOG(LogTemp, Warning, TEXT("  Texture file missing: %s"), *File);
            return nullptr;
        }

        UAutomatedAssetImportData* Data = NewObject<UAutomatedAssetImportData>();
        Data->Filenames.Add(File);
        Data->DestinationPath = SliceDir / TEXT("Textures");
        Data->bReplaceExisting = true;

        FAssetToolsModule& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
        TArray<UObject*> Imported = AssetTools.Get().ImportAssetsAutomated(Data);
        UTexture2D* Tex = Imported.Num() > 0 ? Cast<UTexture2D>(Imported[0]) : nullptr;
        if (!Tex)
        {
            UE_LOG(LogTemp, Warning, TEXT("  Texture import failed: %s"), *File);
            return nullptr;
        }

        Tex->PreEditChange(nullptr);
        if (bNormal)
        {
            Tex->CompressionSettings = TC_Normalmap;
            Tex->SRGB = false;
            Tex->bFlipGreenChannel = true;   // Poly Haven normals are OpenGL style, Unreal wants DirectX
        }
        Tex->LODGroup = TEXTUREGROUP_World;
        Tex->PostEditChange();
        Tex->MarkPackageDirty();
        return Tex;
    }

    UMaterial* BuildLandscapeMaterial(const TArray<UTexture2D*>& Diffuse, const TArray<UTexture2D*>& Normal)
    {
        UMaterial* Mat = MakeAsset<UMaterial>(SliceDir / TEXT("Materials"), TEXT("M_Slice_Landscape"));
        UMaterialEditingLibrary::DeleteAllMaterialExpressions(Mat);

        auto* Coords = Cast<UMaterialExpressionLandscapeLayerCoords>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionLandscapeLayerCoords::StaticClass(), -900, 0));
        Coords->MappingScale = 6.0f;   // one texture repeat = 6 m

        auto* ColorBlend = Cast<UMaterialExpressionLandscapeLayerBlend>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionLandscapeLayerBlend::StaticClass(), -250, -200));
        auto* NormalBlend = Cast<UMaterialExpressionLandscapeLayerBlend>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionLandscapeLayerBlend::StaticClass(), -250, 400));

        for (int32 i = 0; i < UE_ARRAY_COUNT(SliceLayers); ++i)
        {
            FLayerBlendInput C;
            C.LayerName = SliceLayers[i].Name;
            C.BlendType = LB_WeightBlend;
            C.PreviewWeight = (i == 0) ? 1.0f : 0.0f;
            C.ConstLayerInput = FVector(0.25, 0.3, 0.12);

            FLayerBlendInput N = C;
            N.ConstLayerInput = FVector(0, 0, 1);

            if (Diffuse[i])
            {
                auto* S = Cast<UMaterialExpressionTextureSample>(
                    UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionTextureSample::StaticClass(), -650, -700 + i * 220));
                S->Texture = Diffuse[i];
                S->SamplerType = SAMPLERTYPE_Color;
                S->SamplerSource = SSM_Wrap_WorldGroupSettings;
                S->Coordinates.Connect(0, Coords);
                C.LayerInput.Connect(0, S);
            }
            if (Normal[i])
            {
                auto* S = Cast<UMaterialExpressionTextureSample>(
                    UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionTextureSample::StaticClass(), -650, 900 + i * 220));
                S->Texture = Normal[i];
                S->SamplerType = SAMPLERTYPE_Normal;
                S->SamplerSource = SSM_Wrap_WorldGroupSettings;
                S->Coordinates.Connect(0, Coords);
                N.LayerInput.Connect(0, S);
            }
            ColorBlend->Layers.Add(C);
            NormalBlend->Layers.Add(N);
        }

        auto* Rough = Cast<UMaterialExpressionConstant>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionConstant::StaticClass(), -250, 200));
        Rough->R = 0.92f;
        auto* Spec = Cast<UMaterialExpressionConstant>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionConstant::StaticClass(), -250, 100));
        Spec->R = 0.15f;

        UMaterialEditorOnlyData* Ed = Mat->GetEditorOnlyData();
        Ed->BaseColor.Connect(0, ColorBlend);
        Ed->Normal.Connect(0, NormalBlend);
        Ed->Roughness.Connect(0, Rough);
        Ed->Specular.Connect(0, Spec);

        UMaterialEditingLibrary::RecompileMaterial(Mat);
        Mat->MarkPackageDirty();
        return Mat;
    }

    UMaterial* BuildWaterMaterial()
    {
        UMaterial* Mat = MakeAsset<UMaterial>(SliceDir / TEXT("Materials"), TEXT("M_Slice_Water"));
        UMaterialEditingLibrary::DeleteAllMaterialExpressions(Mat);

        auto* Col = Cast<UMaterialExpressionConstant3Vector>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionConstant3Vector::StaticClass(), -300, 0));
        Col->Constant = FLinearColor(0.012f, 0.028f, 0.022f);   // dark, murky green
        auto* Rough = Cast<UMaterialExpressionConstant>(
            UMaterialEditingLibrary::CreateMaterialExpression(Mat, UMaterialExpressionConstant::StaticClass(), -300, 150));
        Rough->R = 0.08f;

        UMaterialEditorOnlyData* Ed = Mat->GetEditorOnlyData();
        Ed->BaseColor.Connect(0, Col);
        Ed->Roughness.Connect(0, Rough);

        UMaterialEditingLibrary::RecompileMaterial(Mat);
        Mat->MarkPackageDirty();
        return Mat;
    }
}

int32 USBSliceLandscapeCommandlet::Main(const FString& Params)
{
    UE_LOG(LogTemp, Log, TEXT("=== SBSliceLandscape: building L_Slice_1km ==="));

    const FString RawDir = FPaths::ProjectSavedDir() / TEXT("SliceRaw");
    const FString TexDir = FPaths::ProjectDir() / TEXT("Assets/ThirdParty/PolyHaven/Textures");
    const int32 NumLayers = UE_ARRAY_COUNT(SliceLayers);

    // ---- 1. Height data --------------------------------------------------
    TArray<uint8> HeightBytes;
    if (FFileHelper::LoadFileToArray(HeightBytes, *(RawDir / TEXT("Height.r16")))) { SliceSize = FMath::RoundToInt32(FMath::Sqrt(HeightBytes.Num() / 2.0)); }
    if (HeightBytes.Num() != SliceSize * SliceSize * 2 || (SliceSize - 1) % 126 != 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Height.r16 missing or wrong size. Run: python Tools/ue_make_slice_raw.py"));
        return 1;
    }
    TArray<uint16> HeightData;
    HeightData.SetNumUninitialized(SliceSize * SliceSize);
    FMemory::Memcpy(HeightData.GetData(), HeightBytes.GetData(), HeightBytes.Num());

    // ---- 2. Textures + materials ----------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Importing ground textures..."));
    TArray<UTexture2D*> Diffuse, Normal;
    for (const FSliceLayer& L : SliceLayers)
    {
        const FString Base = TexDir / L.Texture / L.Texture;
        Diffuse.Add(ImportTexture(Base + TEXT("_diff_1k.jpg"), false));
        Normal.Add(ImportTexture(Base + TEXT("_nor_gl_1k.jpg"), true));
    }
    UMaterial* LandMat = BuildLandscapeMaterial(Diffuse, Normal);
    UMaterial* WaterMat = BuildWaterMaterial();

    // ---- 3. Layer info assets + weights ---------------------------------
    TArray<FLandscapeImportLayerInfo> ImportLayers;
    TArray<ULandscapeLayerInfoObject*> LayerInfos;
    for (const FSliceLayer& L : SliceLayers)
    {
        ULandscapeLayerInfoObject* Info = MakeAsset<ULandscapeLayerInfoObject>(SliceDir / TEXT("LayerInfo"), FString(TEXT("LI_")) + L.Name);
        Info->SetLayerName(L.Name, false);
        Info->SetBlendMethod(ELandscapeTargetLayerBlendMethod::FinalWeightBlending, false);
        Info->MarkPackageDirty();
        LayerInfos.Add(Info);

        FLandscapeImportLayerInfo Import(L.Name);
        Import.LayerInfo = Info;
        if (!FFileHelper::LoadFileToArray(Import.LayerData, *(RawDir / (FString(L.Name) + TEXT(".r8")))) || Import.LayerData.Num() != SliceSize * SliceSize)
        {
            UE_LOG(LogTemp, Error, TEXT("Layer %s.r8 missing or wrong size."), L.Name);
            return 1;
        }
        ImportLayers.Add(MoveTemp(Import));
    }

    // ---- 4. World + landscape -------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Creating world and landscape..."));
    UWorld* World = UEditorLoadingAndSavingUtils::NewBlankMap(false);
    if (!World) { UE_LOG(LogTemp, Error, TEXT("Failed to create map")); return 1; }

    FActorSpawnParameters SP;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // Heightmap pixel (504,504) sits at world origin; 1 px = 1 m.
    float XYScale = 100.0f, ZScale = 100.0f;      // -Scale=330 -ZScale=400  => 1 px = 3.3 m, oonchai +-1024 m
    FParse::Value(*Params, TEXT("Scale="), XYScale); FParse::Value(*Params, TEXT("ZScale="), ZScale);
    const double Half = (SliceSize - 1) * 0.5 * XYScale;
    ALandscape* Landscape = World->SpawnActor<ALandscape>(FVector(-Half, -Half, 0.0), FRotator::ZeroRotator, SP);
    Landscape->LandscapeMaterial = LandMat;
    Landscape->SetActorRelativeScale3D(FVector(XYScale, XYScale, ZScale));
    Landscape->StaticLightingLOD = 0;

    TMap<FGuid, TArray<uint16>> HeightPerLayer;
    HeightPerLayer.Add(FGuid(), MoveTemp(HeightData));
    TMap<FGuid, TArray<FLandscapeImportLayerInfo>> WeightsPerLayer;
    WeightsPerLayer.Add(FGuid(), MoveTemp(ImportLayers));

    // (N-1)/126 components per side, each 2x2 sections of 63 quads  (1009 -> 8x8, 1513 -> 12x12)
    Landscape->Import(FGuid::NewGuid(), 0, 0, SliceSize - 1, SliceSize - 1, 2, 63,
        HeightPerLayer, nullptr, WeightsPerLayer, ELandscapeImportAlphamapType::Additive,
        TArrayView<const FLandscapeLayer>());

    Landscape->SetActorLabel(TEXT("Landscape_Slice1km"));

    ULandscapeInfo* LandInfo = Landscape->GetLandscapeInfo();
    if (LandInfo)
    {
        LandInfo->UpdateLayerInfoMap(Landscape);
        for (ULandscapeLayerInfoObject* Info : LayerInfos)
        {
            Landscape->AddTargetLayer(Info->GetLayerName(), FLandscapeTargetLayerSettings(Info));
            const int32 Idx = LandInfo->GetLayerInfoIndex(Info->GetLayerName());
            if (Idx != INDEX_NONE)
            {
                LandInfo->Layers[Idx].LayerInfoObj = Info;
            }
        }
    }
    // Note: edit-layer merge (ForceUpdateLayersContent) crashes inside the renderer in commandlet mode on UE 5.8.
    // The editor does this merge by itself the first time the map is opened; save the map once after that.

    // ---- 5. Water --------------------------------------------------------
    if (UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
    {
        AStaticMeshActor* Water = World->SpawnActor<AStaticMeshActor>(FVector(0, 0, -400.0), FRotator::ZeroRotator, SP);
        Water->GetStaticMeshComponent()->SetStaticMesh(Plane);
        Water->GetStaticMeshComponent()->SetMaterial(0, WaterMat);
        Water->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Water->SetActorScale3D(FVector(60000.0, 60000.0, 1.0));   // engine plane is 1 m -> 60 km ka samundar
        Water->SetActorLabel(TEXT("Water_Kaali_Nadi"));
    }

    // ---- 6. Dusk lighting -----------------------------------------------
    if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 20000), FRotator(-14.0, 215.0, 0.0), SP))
    {
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sun->GetLightComponent()->SetIntensity(4.0f);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.62f, 0.38f));
        if (UDirectionalLightComponent* DL = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
        {
            DL->bAtmosphereSunLight = true;
            DL->DynamicShadowDistanceMovableLight = 12000.0f;
            DL->DynamicShadowCascades = 2;
        }
        Sun->SetActorLabel(TEXT("Sun_Dusk"));
    }
    if (AActor* Atmo = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP))
    {
        USkyAtmosphereComponent* C = NewObject<USkyAtmosphereComponent>(Atmo, TEXT("SkyAtmosphere"));
        Atmo->SetRootComponent(C);
        Atmo->AddInstanceComponent(C);
        C->RegisterComponent();
        Atmo->SetActorLabel(TEXT("SkyAtmosphere"));
    }
    if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0, 0, 15000), FRotator::ZeroRotator, SP))
    {
        Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sky->GetLightComponent()->bRealTimeCapture = true;
        Sky->GetLightComponent()->SetIntensity(1.2f);
        Sky->SetActorLabel(TEXT("SkyLight"));
    }
    if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0, 0, -300), FRotator::ZeroRotator, SP))
    {
        UExponentialHeightFogComponent* C = Fog->GetComponent();
        C->SetFogDensity(0.035f);
        C->SetFogHeightFalloff(0.25f);
        C->SetFogInscatteringColor(FLinearColor(0.30f, 0.26f, 0.24f));
        C->SetStartDistance(600.0f);
        Fog->SetActorLabel(TEXT("Fog_Kaalraat"));
    }

    // ---- 7. PlayerStart at Purana Gaon (x=-200 m, y=0) -------------------
    {
        int32 StartX = -200, StartY = 0;   // metres; -StartX= -StartY= se badla ja sakta hai
        FParse::Value(*Params, TEXT("StartX="), StartX); FParse::Value(*Params, TEXT("StartY="), StartY);
        const int32 Px = SliceSize / 2 + FMath::RoundToInt32(StartX * 100.0f / XYScale), Py = SliceSize / 2 + FMath::RoundToInt32(StartY * 100.0f / XYScale);
        const float HeightM = (float(((const uint16*)HeightBytes.GetData())[Py * SliceSize + Px]) - 32768.0f) / 128.0f * (ZScale / 100.0f);
        APlayerStart* PS = World->SpawnActor<APlayerStart>(FVector(StartX * 100.0, StartY * 100.0, HeightM * 100.0 + 150.0), FRotator(0, 0, 0), SP);
        if (PS) { PS->SetActorLabel(TEXT("PlayerStart_PuranaGaon")); }
        UE_LOG(LogTemp, Log, TEXT("  PlayerStart ground height: %.1f m"), HeightM);
    }

    // ---- 8. Save ---------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Saving..."));
    // -Map=/Game/Maps/Island_1km/L_Island_1km  se doosra map naam diya ja sakta hai
    FString MapPath = TEXT("/Game/Maps/Slice_1km/L_Slice_1km");
    FParse::Value(*Params, TEXT("Map="), MapPath);
    const bool bMapSaved = UEditorLoadingAndSavingUtils::SaveMap(World, MapPath);
    const bool bAssetsSaved = UEditorLoadingAndSavingUtils::SaveDirtyPackages(true, true);

    UE_LOG(LogTemp, Log, TEXT("=== SBSliceLandscape DONE  map=%s assets=%s  components=%d ==="),
        bMapSaved ? TEXT("YES") : TEXT("NO"), bAssetsSaved ? TEXT("YES") : TEXT("NO"),
        Landscape->LandscapeComponents.Num());

    return bMapSaved ? 0 : 1;
}

#else

USBSliceLandscapeCommandlet::USBSliceLandscapeCommandlet() {}
int32 USBSliceLandscapeCommandlet::Main(const FString& Params) { return 0; }

#endif
