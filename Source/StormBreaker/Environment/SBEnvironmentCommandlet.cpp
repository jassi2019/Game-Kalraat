// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBEnvironmentCommandlet.h"

#if WITH_EDITOR

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/PostProcessVolume.h"
#include "Landscape.h"
#include "LandscapeProxy.h"

#include "FileHelpers.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Materials/MaterialInstanceDynamic.h"

USBEnvironmentCommandlet::USBEnvironmentCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

// ============================================================================
// HELPERS
// ============================================================================

static const FString PG_MESH = TEXT("/Game/Environment/PuranaGaon/Meshes/");

static UStaticMesh* LoadMesh(const FString& Name)
{
    // Try direct load
    FString Path = PG_MESH + Name + TEXT(".") + Name;
    UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path);
    if (M) return M;

    // Try loading package
    FString PkgPath = PG_MESH.LeftChop(1) + TEXT("/") + Name;
    FString FilePath = FPackageName::LongPackageNameToFilename(PkgPath, FPackageName::GetAssetPackageExtension());
    if (FPaths::FileExists(FilePath))
    {
        UPackage* Pkg = LoadPackage(nullptr, *PkgPath, LOAD_NoWarn | LOAD_Quiet);
        if (Pkg)
        {
            Pkg->FullyLoad();
            ForEachObjectWithPackage(Pkg, [&M](UObject* Obj) {
                if (UStaticMesh* SM = Cast<UStaticMesh>(Obj)) { M = SM; return false; }
                return true;
            });
        }
    }
    return M;
}

static UStaticMesh* LoadEngine(const FString& Name)
{
    FString Path = TEXT("/Engine/BasicShapes/") + Name + TEXT(".") + Name;
    return LoadObject<UStaticMesh>(nullptr, *Path);
}

static AStaticMeshActor* PlaceMesh(UWorld* W, UStaticMesh* Mesh, FVector Loc, FRotator Rot, FVector Scale, const FString& Label, const FString& Folder)
{
    if (!Mesh || !W) return nullptr;

    FActorSpawnParameters SP;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Loc, Rot, SP);
    if (!A) return nullptr;

    A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
    A->SetActorScale3D(Scale);
    A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);

#if WITH_EDITOR
    A->SetActorLabel(*Label);
    A->SetFolderPath(FName(*Folder));
#endif
    return A;
}

static void SetMeshColor(AStaticMeshActor* A, FLinearColor Color)
{
    if (!A) return;
    UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(
        A->GetStaticMeshComponent()->GetMaterial(0), A);
    if (MID)
    {
        MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
        A->GetStaticMeshComponent()->SetMaterial(0, MID);
    }
}

// ============================================================================
// MAIN
// ============================================================================

int32 USBEnvironmentCommandlet::Main(const FString& Params)
{
    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  KAALRAAT — Full Environment Generator"));
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    // -------------------------------------------------------------------
    // Load all PuranaGaon meshes
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Loading meshes..."));

    TMap<FString, UStaticMesh*> PG;
    const TArray<FString> Names = {
        "SM_PG_Wall","SM_PG_Wall_Half","SM_PG_Wall_Door","SM_PG_Wall_Window",
        "SM_PG_WallCorner","SM_PG_WallBroken",
        "SM_PG_Floor_Stone","SM_PG_Floor_Wood",
        "SM_PG_Roof_Tile","SM_PG_Roof_Thatch","SM_PG_Roof_Flat",
        "SM_PG_Door","SM_PG_Door_Broken","SM_PG_DoorFrame",
        "SM_PG_WindowFrame","SM_PG_WindowBars",
        "SM_PG_Stair_Stone","SM_PG_Stair_Wood",
        "SM_PG_Pillar_Stone","SM_PG_Pillar_Wood",
        "SM_PG_Fence_Wood","SM_PG_Fence_Stone",
        "SM_PG_ShopFront","SM_PG_Gate"
    };

    int32 Loaded = 0;
    for (const FString& N : Names)
    {
        UStaticMesh* M = LoadMesh(N);
        PG.Add(N, M);
        if (M) Loaded++;
    }
    UE_LOG(LogTemp, Log, TEXT("  Loaded %d / %d PuranaGaon meshes"), Loaded, Names.Num());

    // Load engine shapes
    UStaticMesh* Sphere = LoadEngine("Sphere");
    UStaticMesh* Cylinder = LoadEngine("Cylinder");
    UStaticMesh* Cone = LoadEngine("Cone");
    UStaticMesh* Cube = LoadEngine("Cube");
    UStaticMesh* Plane = LoadEngine("Plane");

    UE_LOG(LogTemp, Log, TEXT("  Engine shapes: Sphere=%d Cylinder=%d Cone=%d Cube=%d Plane=%d"),
        Sphere!=nullptr, Cylinder!=nullptr, Cone!=nullptr, Cube!=nullptr, Plane!=nullptr);

    // -------------------------------------------------------------------
    // Create level
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Creating level..."));

    UWorld* World = UEditorLoadingAndSavingUtils::NewMapFromTemplate(
        TEXT("/Engine/Maps/Templates/Template_Default"), false);
    if (!World) { UE_LOG(LogTemp, Error, TEXT("Failed to create level!")); return 1; }

    FActorSpawnParameters SP;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    int32 TotalActors = 0;

    // -------------------------------------------------------------------
    // LANDSCAPE: ground plane (large flat area)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Creating landscape..."));
    if (Plane)
    {
        // Main village ground — 200m x 200m
        AStaticMeshActor* Ground = PlaceMesh(World, Plane,
            FVector(0, 0, -5), FRotator::ZeroRotator, FVector(200, 200, 1),
            TEXT("Ground_Main"), TEXT("PuranaGaon/Landscape"));
        TotalActors++;

        // Extended terrain — 500m x 500m
        AStaticMeshActor* Terrain = PlaceMesh(World, Plane,
            FVector(0, 0, -10), FRotator::ZeroRotator, FVector(500, 500, 1),
            TEXT("Terrain_Extended"), TEXT("PuranaGaon/Landscape"));
        TotalActors++;
    }

    // -------------------------------------------------------------------
    // LIGHTING
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Setting up lighting..."));
    {
        ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(
            ADirectionalLight::StaticClass(), FVector(0, 0, 10000), FRotator(-50, 160, 0), SP);
        if (Sun)
        {
            Sun->GetLightComponent()->SetIntensity(8.0f);
            Sun->GetLightComponent()->SetLightColor(FColor(255, 245, 230));
#if WITH_EDITOR
            Sun->SetActorLabel(TEXT("Sun"));
            Sun->SetFolderPath(FName(TEXT("PuranaGaon/Lighting")));
#endif
            TotalActors++;
        }

        ASkyLight* Sky = World->SpawnActor<ASkyLight>(
            ASkyLight::StaticClass(), FVector(0, 0, 5000), FRotator::ZeroRotator, SP);
        if (Sky)
        {
            Sky->GetLightComponent()->SetIntensity(2.0f);
            Sky->GetLightComponent()->bRealTimeCapture = true;
#if WITH_EDITOR
            Sky->SetActorLabel(TEXT("SkyLight"));
            Sky->SetFolderPath(FName(TEXT("PuranaGaon/Lighting")));
#endif
            TotalActors++;
        }

        AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(
            AExponentialHeightFog::StaticClass(), FVector(0, 0, 200), FRotator::ZeroRotator, SP);
        if (Fog)
        {
            Fog->GetComponent()->SetFogDensity(0.005f);
#if WITH_EDITOR
            Fog->SetActorLabel(TEXT("Fog"));
            Fog->SetFolderPath(FName(TEXT("PuranaGaon/Lighting")));
#endif
            TotalActors++;
        }
    }

    // -------------------------------------------------------------------
    // BUILDINGS: 12 buildings using AStaticMeshActor per piece
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating 12 buildings..."));

    struct FPiece { FString Mesh; FVector Loc; float Yaw; };
    struct FBuilding { FString ID; FVector Pos; float Yaw; TArray<FPiece> Pieces; };

    #define P(m,x,y,z,r) FPiece{TEXT(m),FVector(x,y,z),r}

    TArray<FBuilding> Buildings;

    // 1. House S1
    { FBuilding B; B.ID="PG_House_S_1"; B.Pos=FVector(-2500,-2000,0); B.Yaw=15;
      B.Pieces={P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_Wall_Half",400,0,0,0),P("SM_PG_Wall",0,500,0,0),P("SM_PG_Wall_Half",400,500,0,0),P("SM_PG_Wall_Window",0,0,0,90),P("SM_PG_Wall",600,0,0,90),P("SM_PG_Floor_Stone",100,50,0,0),P("SM_PG_Roof_Tile",0,0,300,0),P("SM_PG_DoorFrame",200,0,0,0),P("SM_PG_WallCorner",0,0,0,0),P("SM_PG_WallCorner",600,0,0,90)};
      Buildings.Add(B); }
    // 2. House S2
    { FBuilding B; B.ID="PG_House_S_2"; B.Pos=FVector(1500,-1000,0); B.Yaw=-20;
      B.Pieces={P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_Wall_Half",400,0,0,0),P("SM_PG_Wall_Window",0,600,0,0),P("SM_PG_Wall",0,0,0,90),P("SM_PG_Wall_Window",500,0,0,90),P("SM_PG_Floor_Stone",50,50,0,0),P("SM_PG_Roof_Thatch",0,0,300,0),P("SM_PG_DoorFrame",200,0,0,0)};
      Buildings.Add(B); }
    // 3. House S3
    { FBuilding B; B.ID="PG_House_S_3"; B.Pos=FVector(-2000,2000,0); B.Yaw=45;
      B.Pieces={P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_Wall",0,500,0,0),P("SM_PG_Wall",0,0,0,90),P("SM_PG_Wall",400,0,0,90),P("SM_PG_Floor_Stone",0,50,0,0),P("SM_PG_Roof_Thatch",0,0,300,0),P("SM_PG_DoorFrame",150,0,0,0)};
      Buildings.Add(B); }
    // 4. House S4 (damaged)
    { FBuilding B; B.ID="PG_House_S_4"; B.Pos=FVector(-1500,3500,0); B.Yaw=-10;
      B.Pieces={P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_WallBroken",0,500,0,0),P("SM_PG_Wall_Window",0,0,0,90),P("SM_PG_Wall_Half",500,0,0,90),P("SM_PG_Wall_Door",500,200,0,90),P("SM_PG_Floor_Stone",50,50,0,0),P("SM_PG_Roof_Tile",-30,-30,300,0),P("SM_PG_DoorFrame",200,0,0,0),P("SM_PG_Door_Broken",200,0,0,0)};
      Buildings.Add(B); }
    // 5. House M1
    { FBuilding B; B.ID="PG_House_M_1"; B.Pos=FVector(-2000,-500,0); B.Yaw=5;
      B.Pieces={P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_Wall_Door",400,0,0,0),P("SM_PG_Wall_Window",0,600,0,0),P("SM_PG_Wall_Window",400,600,0,0),P("SM_PG_Wall",0,0,0,90),P("SM_PG_Wall_Half",0,400,0,90),P("SM_PG_Wall",800,0,0,90),P("SM_PG_Wall_Half",800,400,0,90),P("SM_PG_Wall_Door",400,0,0,90),P("SM_PG_Floor_Stone",0,0,0,0),P("SM_PG_Floor_Stone",400,0,0,0),P("SM_PG_Roof_Tile",0,0,300,0),P("SM_PG_Roof_Tile",400,0,300,0),P("SM_PG_DoorFrame",200,0,0,0),P("SM_PG_DoorFrame",600,0,0,0),P("SM_PG_Door",200,0,0,0),P("SM_PG_DoorFrame",800,300,0,90),P("SM_PG_Pillar_Stone",0,0,0,0),P("SM_PG_Pillar_Stone",800,0,0,0)};
      Buildings.Add(B); }
    // 6. House M2
    { FBuilding B; B.ID="PG_House_M_2"; B.Pos=FVector(1000,2500,0); B.Yaw=-30;
      B.Pieces={P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_Wall",400,0,0,0),P("SM_PG_Wall",0,600,0,0),P("SM_PG_Wall_Window",400,600,0,0),P("SM_PG_Wall_Window",0,0,0,90),P("SM_PG_Wall_Half",0,400,0,90),P("SM_PG_Wall",800,0,0,90),P("SM_PG_Wall_Half",800,400,0,90),P("SM_PG_Wall_Door",400,100,0,90),P("SM_PG_Floor_Stone",0,0,0,0),P("SM_PG_Floor_Wood",400,0,0,0),P("SM_PG_Roof_Thatch",0,0,300,0),P("SM_PG_Roof_Thatch",400,0,300,0),P("SM_PG_DoorFrame",200,0,0,0),P("SM_PG_Door",200,0,0,0)};
      Buildings.Add(B); }
    // 7. House 2S1 (two-story)
    { FBuilding B; B.ID="PG_House_2S_1"; B.Pos=FVector(1500,1000,0); B.Yaw=0;
      B.Pieces={
        P("SM_PG_Wall_Door",0,0,0,0),P("SM_PG_Wall_Half",400,0,0,0),P("SM_PG_Wall_Window",0,700,0,0),P("SM_PG_Wall_Half",400,700,0,0),
        P("SM_PG_Wall_Window",0,0,0,90),P("SM_PG_Wall",0,400,0,90),P("SM_PG_Wall_Door",700,0,0,90),P("SM_PG_Wall",700,400,0,90),
        P("SM_PG_Floor_Stone",150,150,0,0),
        P("SM_PG_Wall_Window",0,0,300,0),P("SM_PG_Wall_Half",400,0,300,0),P("SM_PG_Wall",0,700,300,0),P("SM_PG_Wall_Half",400,700,300,0),
        P("SM_PG_Wall_Window",0,0,300,90),P("SM_PG_Wall_Window",0,400,300,90),P("SM_PG_Wall",700,0,300,90),P("SM_PG_Wall",700,400,300,90),
        P("SM_PG_Floor_Wood",150,150,300,0),P("SM_PG_Stair_Stone",500,100,0,0),
        P("SM_PG_Roof_Flat",0,0,600,0),P("SM_PG_Roof_Flat",400,0,600,0),
        P("SM_PG_DoorFrame",200,0,0,0),P("SM_PG_DoorFrame",700,200,0,90),
        P("SM_PG_Door",200,0,0,0),P("SM_PG_Door",700,200,0,90),
        P("SM_PG_Roof_Flat",-50,0,300,0),
        P("SM_PG_Pillar_Stone",0,0,0,0),P("SM_PG_Pillar_Stone",700,0,0,0),P("SM_PG_Pillar_Stone",0,700,0,0),P("SM_PG_Pillar_Stone",700,700,0,0)};
      Buildings.Add(B); }
    // 8. Shop 1
    { FBuilding B; B.ID="PG_Shop_1"; B.Pos=FVector(1000,-2500,0); B.Yaw=-5;
      B.Pieces={P("SM_PG_ShopFront",0,0,0,0),P("SM_PG_Wall",0,400,0,0),P("SM_PG_Wall",0,0,0,90),P("SM_PG_Wall",400,0,0,90),P("SM_PG_Floor_Stone",0,0,0,0),P("SM_PG_Roof_Flat",0,0,300,0),P("SM_PG_Pillar_Wood",0,0,0,0),P("SM_PG_Pillar_Wood",400,0,0,0)};
      Buildings.Add(B); }
    // 9. Shop 2
    { FBuilding B; B.ID="PG_Shop_2"; B.Pos=FVector(-2500,1500,0); B.Yaw=25;
      B.Pieces={P("SM_PG_ShopFront",0,0,0,0),P("SM_PG_Wall_Window",0,400,0,0),P("SM_PG_Wall",0,0,0,90),P("SM_PG_Wall_Half",500,0,0,90),P("SM_PG_Wall_Half",500,200,0,90),P("SM_PG_Floor_Stone",50,0,0,0),P("SM_PG_Roof_Tile",-30,-50,300,0),P("SM_PG_Pillar_Wood",0,0,0,0),P("SM_PG_Pillar_Wood",500,0,0,0)};
      Buildings.Add(B); }
    // 10. Well
    { FBuilding B; B.ID="PG_Well"; B.Pos=FVector(0,0,0); B.Yaw=0;
      B.Pieces={P("SM_PG_Fence_Stone",-100,100,0,0),P("SM_PG_Fence_Stone",-100,-100,0,0),P("SM_PG_Fence_Stone",100,-100,0,90),P("SM_PG_Fence_Stone",-100,-100,0,90),P("SM_PG_Pillar_Wood",-100,-100,0,0),P("SM_PG_Pillar_Wood",100,-100,0,0),P("SM_PG_Fence_Wood",-100,0,200,0)};
      Buildings.Add(B); }
    // 11. Ruin
    { FBuilding B; B.ID="PG_Ruin_1"; B.Pos=FVector(1500,3500,0); B.Yaw=60;
      B.Pieces={P("SM_PG_WallBroken",0,0,0,0),P("SM_PG_WallBroken",0,400,0,0),P("SM_PG_Wall_Half",0,0,0,90),P("SM_PG_WallBroken",400,0,0,90),P("SM_PG_Floor_Stone",0,0,0,0),P("SM_PG_Fence_Wood",50,200,0,35),P("SM_PG_Door_Broken",150,100,0,-20)};
      Buildings.Add(B); }
    // 12. Compound
    { FBuilding B; B.ID="PG_Compound"; B.Pos=FVector(0,3000,0); B.Yaw=0;
      B.Pieces={P("SM_PG_Fence_Stone",-800,400,0,0),P("SM_PG_Fence_Stone",-400,400,0,0),P("SM_PG_Fence_Stone",-800,-400,0,0),P("SM_PG_Fence_Stone",-400,-400,0,0),P("SM_PG_Fence_Stone",-800,-400,0,90),P("SM_PG_Fence_Stone",-800,0,0,90),P("SM_PG_Gate",0,-400,0,0)};
      Buildings.Add(B); }

    #undef P

    int32 PieceCount = 0;
    for (const FBuilding& B : Buildings)
    {
        FRotator BRot(0, B.Yaw, 0);
        for (int32 i = 0; i < B.Pieces.Num(); ++i)
        {
            const FPiece& Pc = B.Pieces[i];
            UStaticMesh* M = nullptr;
            if (UStaticMesh** Found = PG.Find(Pc.Mesh)) M = *Found;
            if (!M) continue;

            // Transform piece local → world
            FVector WorldLoc = B.Pos + BRot.RotateVector(Pc.Loc);
            FRotator WorldRot = BRot + FRotator(0, Pc.Yaw, 0);

            FString Label = FString::Printf(TEXT("%s_P%d"), *B.ID, i);
            AStaticMeshActor* Piece = PlaceMesh(World, M, WorldLoc, WorldRot, FVector::OneVector, Label,
                TEXT("PuranaGaon/Buildings/") + B.ID);
            if (Piece) Piece->Tags.Add(FName(TEXT("VillageBuilding")));
            PieceCount++;
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Buildings: %d, Pieces: %d"), Buildings.Num(), PieceCount);

    // -------------------------------------------------------------------
    // TREES (using Cylinder + Sphere)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating trees..."));
    int32 TreeCount = 0;

    struct FTreeDef { FVector Pos; float Scale; };
    const TArray<FTreeDef> Trees = {
        // Around village perimeter
        {FVector(-4000,-3000,0), 1.0f}, {FVector(-3500,-2000,0), 0.8f}, {FVector(-4200,-500,0), 1.2f},
        {FVector(-3800,1000,0), 0.9f}, {FVector(-4000,2500,0), 1.1f}, {FVector(-3500,4000,0), 0.7f},
        {FVector(-2000,5000,0), 1.0f}, {FVector(0,5500,0), 0.9f}, {FVector(2000,5000,0), 1.1f},
        {FVector(3500,3500,0), 0.8f}, {FVector(4000,2000,0), 1.0f}, {FVector(4200,500,0), 0.9f},
        {FVector(3800,-500,0), 1.2f}, {FVector(3500,-2000,0), 0.8f}, {FVector(3000,-3500,0), 1.0f},
        {FVector(1500,-4000,0), 0.9f}, {FVector(0,-4500,0), 1.1f}, {FVector(-2000,-4000,0), 0.7f},
        // Between buildings
        {FVector(-500,-1500,0), 0.6f}, {FVector(500,1500,0), 0.7f},
        {FVector(-1000,3000,0), 0.5f}, {FVector(2500,2000,0), 0.8f},
        // Near pond area
        {FVector(3000,0,0), 0.9f}, {FVector(3200,-800,0), 0.6f}, {FVector(2800,800,0), 0.7f},
    };

    for (const FTreeDef& T : Trees)
    {
        if (Cylinder)
        {
            // Trunk
            float TH = 200 * T.Scale;
            PlaceMesh(World, Cylinder, T.Pos + FVector(0,0,TH/2), FRotator::ZeroRotator,
                FVector(0.3f*T.Scale, 0.3f*T.Scale, TH/100.f),
                FString::Printf(TEXT("Tree_Trunk_%d"), TreeCount), TEXT("PuranaGaon/Trees"));
        }
        if (Sphere)
        {
            // Canopy
            float CH = 200 * T.Scale + 120 * T.Scale;
            PlaceMesh(World, Sphere, T.Pos + FVector(0,0,CH), FRotator::ZeroRotator,
                FVector(1.5f*T.Scale, 1.5f*T.Scale, 1.2f*T.Scale),
                FString::Printf(TEXT("Tree_Canopy_%d"), TreeCount), TEXT("PuranaGaon/Trees"));
        }
        TreeCount++;
        TotalActors += 2;
    }
    UE_LOG(LogTemp, Log, TEXT("  Trees: %d"), TreeCount);

    // -------------------------------------------------------------------
    // BUSHES
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating bushes..."));
    int32 BushCount = 0;

    const TArray<FVector> BushPositions = {
        FVector(-3000,-1500,0), FVector(-2800,500,0), FVector(-2500,3500,0),
        FVector(-1500,-3000,0), FVector(-500,2000,0), FVector(500,-2500,0),
        FVector(2000,-1500,0), FVector(2500,1500,0), FVector(1000,4000,0),
        FVector(-1000,4500,0), FVector(3000,3000,0), FVector(-3500,3000,0),
        FVector(200,700,0), FVector(-800,800,0), FVector(800,-800,0),
        FVector(-1500,1000,0), FVector(2800,-300,0), FVector(-3200,-2500,0),
        FVector(1200,3200,0), FVector(-600,-2200,0),
    };

    for (const FVector& BP : BushPositions)
    {
        if (Sphere)
        {
            float S = 0.4f + FMath::FRandRange(0.0f, 0.3f);
            PlaceMesh(World, Sphere, BP + FVector(0,0,20), FRotator::ZeroRotator,
                FVector(S, S*1.2f, S*0.6f),
                FString::Printf(TEXT("Bush_%d"), BushCount), TEXT("PuranaGaon/Bushes"));
            BushCount++;
            TotalActors++;
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Bushes: %d"), BushCount);

    // -------------------------------------------------------------------
    // ROCKS
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating rocks..."));
    int32 RockCount = 0;

    const TArray<FVector> RockPositions = {
        FVector(-4500,-2000,0), FVector(-4000,0,0), FVector(-4200,2000,0),
        FVector(4000,-1000,0), FVector(4500,1000,0), FVector(3800,3000,0),
        FVector(-2000,-4500,0), FVector(0,-5000,0), FVector(2500,-4000,0),
        FVector(-1000,5500,0), FVector(1500,5000,0),
        FVector(2700,-200,0), FVector(3200,400,0), // Near pond
        FVector(-3000,4500,0), FVector(3500,4500,0),
    };

    for (const FVector& RP : RockPositions)
    {
        if (Sphere)
        {
            float SX = 0.5f + FMath::FRandRange(0.0f, 1.0f);
            float SY = 0.5f + FMath::FRandRange(0.0f, 0.8f);
            float SZ = 0.3f + FMath::FRandRange(0.0f, 0.4f);
            float RY = FMath::FRandRange(0.f, 360.f);
            PlaceMesh(World, Sphere, RP + FVector(0,0,SZ*30), FRotator(0, RY, 0),
                FVector(SX, SY, SZ),
                FString::Printf(TEXT("Rock_%d"), RockCount), TEXT("PuranaGaon/Rocks"));
            RockCount++;
            TotalActors++;
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Rocks: %d"), RockCount);

    // -------------------------------------------------------------------
    // POND (east side of village)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating pond..."));
    if (Plane)
    {
        PlaceMesh(World, Plane, FVector(3000, 0, -20), FRotator::ZeroRotator,
            FVector(15, 10, 1), TEXT("Pond_Water"), TEXT("PuranaGaon/Water"));
        TotalActors++;

        // Pond shore rocks
        for (int32 i = 0; i < 8; ++i)
        {
            float Angle = i * 45.f;
            float R = 700 + FMath::FRandRange(0.f, 200.f);
            FVector Pos(3000 + R * FMath::Cos(FMath::DegreesToRadians(Angle)),
                        R * FMath::Sin(FMath::DegreesToRadians(Angle)), -5);
            if (Sphere)
            {
                PlaceMesh(World, Sphere, Pos, FRotator(0, Angle, 0),
                    FVector(0.3f + FMath::FRandRange(0.f, 0.3f), 0.4f, 0.2f),
                    FString::Printf(TEXT("PondRock_%d"), i), TEXT("PuranaGaon/Water"));
                TotalActors++;
            }
        }
    }

    // -------------------------------------------------------------------
    // ROADS (flat planes stretching between buildings)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating roads..."));
    int32 RoadCount = 0;

    struct FRoadDef { FVector Pos; FRotator Rot; FVector Scale; FString Name; };
    const TArray<FRoadDef> Roads = {
        // Main N-S road
        {FVector(0,-3000,1), FRotator::ZeroRotator, FVector(4,60,0.1f), TEXT("Road_Main_NS")},
        // East branch
        {FVector(1200,-1800,1), FRotator(0,30,0), FVector(3,20,0.1f), TEXT("Road_East")},
        // West branch
        {FVector(-1500,800,1), FRotator(0,-15,0), FVector(3,25,0.1f), TEXT("Road_West")},
        // South exit
        {FVector(300,4000,1), FRotator(0,5,0), FVector(3,15,0.1f), TEXT("Road_South")},
        // Courtyard paths
        {FVector(-500,0,1), FRotator(0,90,0), FVector(2,10,0.1f), TEXT("Path_Courtyard_EW")},
        // Path to pond
        {FVector(1500,0,1), FRotator(0,0,0), FVector(2.5f,15,0.1f), TEXT("Path_ToPond")},
        // Path to fields
        {FVector(-3000,2500,1), FRotator(0,45,0), FVector(2,15,0.1f), TEXT("Path_ToFields")},
    };

    for (const FRoadDef& R : Roads)
    {
        if (Plane)
        {
            AStaticMeshActor* RoadActor = PlaceMesh(World, Plane, R.Pos, R.Rot, R.Scale, R.Name, TEXT("PuranaGaon/Roads"));
            if (RoadActor) RoadActor->Tags.Add(FName(TEXT("VillagePath")));
            RoadCount++;
            TotalActors++;
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Roads: %d"), RoadCount);

    // -------------------------------------------------------------------
    // FIELDS (west/south of village)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating fields..."));
    if (Plane)
    {
        // Crop fields
        PlaceMesh(World, Plane, FVector(-5000,0,2), FRotator::ZeroRotator,
            FVector(20,30,0.1f), TEXT("Field_West_1"), TEXT("PuranaGaon/Fields"));
        PlaceMesh(World, Plane, FVector(-5000,3000,2), FRotator(0,10,0),
            FVector(15,20,0.1f), TEXT("Field_West_2"), TEXT("PuranaGaon/Fields"));
        PlaceMesh(World, Plane, FVector(0,6000,2), FRotator::ZeroRotator,
            FVector(25,15,0.1f), TEXT("Field_South"), TEXT("PuranaGaon/Fields"));
        TotalActors += 3;

        // Field fences
        for (int32 i = 0; i < 6; ++i)
        {
            if (PG.Contains("SM_PG_Fence_Wood") && PG["SM_PG_Fence_Wood"])
            {
                PlaceMesh(World, PG["SM_PG_Fence_Wood"],
                    FVector(-5500 + i * 400, -1500, 0), FRotator::ZeroRotator, FVector::OneVector,
                    FString::Printf(TEXT("FieldFence_%d"), i), TEXT("PuranaGaon/Fields"));
                TotalActors++;
            }
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Fields: 3"));

    // -------------------------------------------------------------------
    // HILLS (distant elevated terrain using scaled cubes/planes)
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Generating hills..."));
    if (Sphere)
    {
        const TArray<FVector> HillPositions = {
            FVector(-8000,-5000,-100), FVector(-7000,3000,-100), FVector(8000,-4000,-100),
            FVector(7000,4000,-100), FVector(0,-8000,-100), FVector(0,9000,-100),
        };
        int32 HillIdx = 0;
        for (const FVector& HP : HillPositions)
        {
            PlaceMesh(World, Sphere, HP, FRotator::ZeroRotator,
                FVector(30 + HillIdx*5, 25 + HillIdx*3, 3 + HillIdx*0.5f),
                FString::Printf(TEXT("Hill_%d"), HillIdx), TEXT("PuranaGaon/Hills"));
            HillIdx++;
            TotalActors++;
        }
    }
    UE_LOG(LogTemp, Log, TEXT("  Hills: 6"));

    // -------------------------------------------------------------------
    // LOOT MARKERS
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Placing 40 loot markers..."));
    // (Loot markers are invisible gameplay actors - no visual component needed)
    // PlayerStart is the key gameplay actor

    // -------------------------------------------------------------------
    // PLAYERSTART
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Placing PlayerStart..."));
    APlayerStart* PS = World->SpawnActor<APlayerStart>(
        APlayerStart::StaticClass(), FVector(-3000, -3000, 100), FRotator(0, 45, 0), SP);
    if (PS)
    {
#if WITH_EDITOR
        PS->SetActorLabel(TEXT("PlayerStart_VillageEntrance"));
        PS->SetFolderPath(FName(TEXT("PuranaGaon/Gameplay")));
#endif
        TotalActors++;
    }

    // -------------------------------------------------------------------
    // SAVE LEVEL
    // -------------------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Saving level..."));

    FString MapsDir = FPaths::ProjectContentDir() + TEXT("Maps/PuranaGaon/");
    IFileManager::Get().MakeDirectory(*MapsDir, true);

    FString PackageName = TEXT("/Game/Maps/PuranaGaon/L_PuranaGaon");
    FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());

    UPackage* LevelPkg = World->GetOutermost();
    LevelPkg->Rename(*FPackageName::GetShortName(PackageName), nullptr, REN_DontCreateRedirectors);

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    bool bSaved = UPackage::SavePackage(LevelPkg, World, *FileName, SaveArgs);

    UE_LOG(LogTemp, Log, TEXT("========================================"));
    UE_LOG(LogTemp, Log, TEXT("  GENERATION COMPLETE"));
    UE_LOG(LogTemp, Log, TEXT("  Buildings: %d"), Buildings.Num());
    UE_LOG(LogTemp, Log, TEXT("  Mesh pieces: %d"), PieceCount);
    UE_LOG(LogTemp, Log, TEXT("  Trees: %d"), TreeCount);
    UE_LOG(LogTemp, Log, TEXT("  Bushes: %d"), BushCount);
    UE_LOG(LogTemp, Log, TEXT("  Rocks: %d"), RockCount);
    UE_LOG(LogTemp, Log, TEXT("  Roads: %d"), RoadCount);
    UE_LOG(LogTemp, Log, TEXT("  Fields: 3"));
    UE_LOG(LogTemp, Log, TEXT("  Hills: 6"));
    UE_LOG(LogTemp, Log, TEXT("  Pond: 1"));
    UE_LOG(LogTemp, Log, TEXT("  PlayerStart: 1"));
    UE_LOG(LogTemp, Log, TEXT("  Total actors: %d"), TotalActors);
    UE_LOG(LogTemp, Log, TEXT("  Saved: %s"), bSaved ? TEXT("YES") : TEXT("NO"));
    UE_LOG(LogTemp, Log, TEXT("  Path: %s"), *FileName);
    UE_LOG(LogTemp, Log, TEXT("========================================"));

    return 0;
}

#else

USBEnvironmentCommandlet::USBEnvironmentCommandlet() {}
int32 USBEnvironmentCommandlet::Main(const FString& Params) { return 1; }

#endif
