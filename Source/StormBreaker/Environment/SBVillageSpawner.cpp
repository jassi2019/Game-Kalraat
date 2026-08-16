// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBVillageSpawner.h"
#include "Environment/SBModularBuilding.h"
#include "Environment/SBLootSpawnPoint.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

// Mesh base path for PuranaGaon assets
static const FString PG_MESH_PATH = TEXT("/Game/Environment/PuranaGaon/Meshes/");

ASBVillageSpawner::ASBVillageSpawner()
{
    PrimaryActorTick.bCanEverTick = false;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
}

// ============================================================================
// MESH LOADING
// ============================================================================

UStaticMesh* ASBVillageSpawner::LoadPGMesh(const FString& MeshName) const
{
    // Construct path: /Game/Environment/PuranaGaon/Meshes/SM_PG_Wall.SM_PG_Wall
    FString FullPath = PG_MESH_PATH + MeshName + TEXT(".") + MeshName;
    UStaticMesh* Mesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, *FullPath));
    if (!Mesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("VillageSpawner: Failed to load mesh '%s' from '%s'"), *MeshName, *FullPath);
    }
    return Mesh;
}

// ============================================================================
// HELPERS
// ============================================================================

void ASBVillageSpawner::AddPiece(FSBBuildingDefinition& Def, const FString& MeshName, FVector Loc, float YawDeg)
{
    FSBBuildingPiece Piece;
    Piece.Mesh = LoadPGMesh(MeshName);
    Piece.RelativeLocation = Loc;
    Piece.RelativeRotation = FRotator(0.f, YawDeg, 0.f);
    Def.Pieces.Add(Piece);
}

FSBBuildingDefinition ASBVillageSpawner::MakeBuilding(const FName& ID, ESBBuildingType Type,
    FVector Loc, float YawDeg, int32 LootCount, bool bRooftop, int32 Entries)
{
    FSBBuildingDefinition B;
    B.BuildingID = ID;
    B.BuildingType = Type;
    B.WorldLocation = Loc;
    B.WorldRotation = FRotator(0.f, YawDeg, 0.f);
    B.LootSpawnCount = LootCount;
    B.bHasRooftopAccess = bRooftop;
    B.EntryExitCount = Entries;
    return B;
}

// ============================================================================
// BUILDING ASSEMBLERS — exact copies of Phase 3B Blender layout
// ============================================================================

void ASBVillageSpawner::AssembleHouseSmall1(FSBBuildingDefinition& B)
{
    // PG_House_S_1: 1-room, 600x500, tile roof, 2 doors
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 500, 0),     0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 500, 0),   0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall",         FVector(600, 0, 0),     90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(100, 50, 0),    0);
    AddPiece(B, "SM_PG_Roof_Tile",    FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_WallCorner",   FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_WallCorner",   FVector(600, 0, 0),     90);
}

void ASBVillageSpawner::AssembleHouseSmall2(FSBBuildingDefinition& B)
{
    // PG_House_S_2: 1-room variant, 500x600, windows on two sides
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 600, 0),     0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(500, 0, 0),     90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(50, 50, 0),     0);
    AddPiece(B, "SM_PG_Roof_Thatch",  FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(200, 0, 0),     0);
}

void ASBVillageSpawner::AssembleHouseSmall3(FSBBuildingDefinition& B)
{
    // PG_House_S_3: Mud wall, single door, thatch roof
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 500, 0),     0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall",         FVector(400, 0, 0),     90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(0, 50, 0),      0);
    AddPiece(B, "SM_PG_Roof_Thatch",  FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(150, 0, 0),     0);
}

void ASBVillageSpawner::AssembleHouseSmall4(FSBBuildingDefinition& B)
{
    // PG_House_S_4: Damaged, broken wall, 2 doors
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_WallBroken",   FVector(0, 500, 0),     0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(500, 0, 0),     90);
    AddPiece(B, "SM_PG_Wall_Door",    FVector(500, 200, 0),   90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(50, 50, 0),     0);
    AddPiece(B, "SM_PG_Roof_Tile",    FVector(-30, -30, 300), 0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_Door_Broken",  FVector(200, 0, 0),     0);
}

void ASBVillageSpawner::AssembleHouseMedium1(FSBBuildingDefinition& B)
{
    // PG_House_M_1: 2-room, 800x600, 3 entries, interior wall
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall_Door",    FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 600, 0),     0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(400, 600, 0),   0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(0, 400, 0),     90);
    AddPiece(B, "SM_PG_Wall",         FVector(800, 0, 0),     90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(800, 400, 0),   90);
    AddPiece(B, "SM_PG_Wall_Door",    FVector(400, 0, 0),     90);  // Interior
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Roof_Tile",    FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_Roof_Tile",    FVector(400, 0, 300),   0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(600, 0, 0),     0);
    AddPiece(B, "SM_PG_Door",         FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(800, 300, 0),   90);  // Side entry
    AddPiece(B, "SM_PG_Pillar_Stone", FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Pillar_Stone", FVector(800, 0, 0),     0);
}

void ASBVillageSpawner::AssembleHouseMedium2(FSBBuildingDefinition& B)
{
    // PG_House_M_2: 2-room variant, thatch roof
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall",         FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 600, 0),     0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(400, 600, 0),   0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(0, 400, 0),     90);
    AddPiece(B, "SM_PG_Wall",         FVector(800, 0, 0),     90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(800, 400, 0),   90);
    AddPiece(B, "SM_PG_Wall_Door",    FVector(400, 100, 0),   90);  // Interior
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Floor_Wood",   FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Roof_Thatch",  FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_Roof_Thatch",  FVector(400, 0, 300),   0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_Door",         FVector(200, 0, 0),     0);
}

void ASBVillageSpawner::AssembleHouseTwoStory(FSBBuildingDefinition& B)
{
    // PG_House_2S_1: 2-story, 700x700, rooftop access
    // --- Ground floor ---
    AddPiece(B, "SM_PG_Wall_Door",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 0, 0),     0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 700, 0),     0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 700, 0),   0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 400, 0),     90);
    AddPiece(B, "SM_PG_Wall_Door",    FVector(700, 0, 0),     90);
    AddPiece(B, "SM_PG_Wall",         FVector(700, 400, 0),   90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(150, 150, 0),   0);
    // --- First floor (Z=300) ---
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 0, 300),   0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 700, 300),   0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(400, 700, 300), 0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 0, 300),     90);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 400, 300),   90);
    AddPiece(B, "SM_PG_Wall",         FVector(700, 0, 300),   90);
    AddPiece(B, "SM_PG_Wall",         FVector(700, 400, 300), 90);
    AddPiece(B, "SM_PG_Floor_Wood",   FVector(150, 150, 300), 0);
    // --- Stair ---
    AddPiece(B, "SM_PG_Stair_Stone",  FVector(500, 100, 0),   0);
    // --- Flat roof ---
    AddPiece(B, "SM_PG_Roof_Flat",    FVector(0, 0, 600),     0);
    AddPiece(B, "SM_PG_Roof_Flat",    FVector(400, 0, 600),   0);
    // --- Door frames ---
    AddPiece(B, "SM_PG_DoorFrame",    FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_DoorFrame",    FVector(700, 200, 0),   90);
    AddPiece(B, "SM_PG_Door",         FVector(200, 0, 0),     0);
    AddPiece(B, "SM_PG_Door",         FVector(700, 200, 0),   90);
    // --- Balcony ---
    AddPiece(B, "SM_PG_Roof_Flat",    FVector(-50, 0, 300),   0);
    // --- Corner pillars ---
    AddPiece(B, "SM_PG_Pillar_Stone", FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Pillar_Stone", FVector(700, 0, 0),     0);
    AddPiece(B, "SM_PG_Pillar_Stone", FVector(0, 700, 0),     0);
    AddPiece(B, "SM_PG_Pillar_Stone", FVector(700, 700, 0),   0);
}

void ASBVillageSpawner::AssembleShop1(FSBBuildingDefinition& B)
{
    // PG_Shop_1: Open front counter
    AddPiece(B, "SM_PG_ShopFront",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 400, 0),     0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall",         FVector(400, 0, 0),     90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Roof_Flat",    FVector(0, 0, 300),     0);
    AddPiece(B, "SM_PG_Pillar_Wood",  FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Pillar_Wood",  FVector(400, 0, 0),     0);
}

void ASBVillageSpawner::AssembleShop2(FSBBuildingDefinition& B)
{
    // PG_Shop_2: Shop variant with tile roof
    AddPiece(B, "SM_PG_ShopFront",    FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Wall_Window",  FVector(0, 400, 0),     0);
    AddPiece(B, "SM_PG_Wall",         FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(500, 0, 0),     90);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(500, 200, 0),   90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(50, 0, 0),      0);
    AddPiece(B, "SM_PG_Roof_Tile",    FVector(-30, -50, 300), 0);
    AddPiece(B, "SM_PG_Pillar_Wood",  FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Pillar_Wood",  FVector(500, 0, 0),     0);
}

void ASBVillageSpawner::AssembleWell(FSBBuildingDefinition& B)
{
    // PG_Well: Central courtyard well
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-100, 100, 0),  0);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-100, -100, 0), 0);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(100, -100, 0),  90);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-100, -100, 0), 90);
    AddPiece(B, "SM_PG_Pillar_Wood",  FVector(-100, -100, 0), 0);
    AddPiece(B, "SM_PG_Pillar_Wood",  FVector(100, -100, 0),  0);
    AddPiece(B, "SM_PG_Fence_Wood",   FVector(-100, 0, 200),  0);
}

void ASBVillageSpawner::AssembleRuin(FSBBuildingDefinition& B)
{
    // PG_Ruin_1: Collapsed building, no roof
    AddPiece(B, "SM_PG_WallBroken",   FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_WallBroken",   FVector(0, 400, 0),     0);
    AddPiece(B, "SM_PG_Wall_Half",    FVector(0, 0, 0),       90);
    AddPiece(B, "SM_PG_WallBroken",   FVector(400, 0, 0),     90);
    AddPiece(B, "SM_PG_Floor_Stone",  FVector(0, 0, 0),       0);
    AddPiece(B, "SM_PG_Fence_Wood",   FVector(50, 200, 0),    35);   // Debris
    AddPiece(B, "SM_PG_Door_Broken",  FVector(150, 100, 0),   -20);  // Debris
}

void ASBVillageSpawner::AssembleCompound(FSBBuildingDefinition& B)
{
    // PG_Compound: Boundary walls + gate
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-800, 400, 0),  0);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-400, 400, 0),  0);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-800, -400, 0), 0);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-400, -400, 0), 0);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-800, -400, 0), 90);
    AddPiece(B, "SM_PG_Fence_Stone",  FVector(-800, 0, 0),    90);
    AddPiece(B, "SM_PG_Gate",         FVector(0, -400, 0),    0);
}

// ============================================================================
// GENERATE COMPLETE VILLAGE — ONE CLICK
// ============================================================================

void ASBVillageSpawner::GenerateCompleteVillage()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("GenerateCompleteVillage: No world!"));
        return;
    }

    ClearGeneratedVillage();

    UE_LOG(LogTemp, Log, TEXT("=== Generating Complete Purana Gaon Village ==="));

    // ---------------------------------------------------------------
    // 1. Define all 12 buildings with exact Phase 3B positions
    // ---------------------------------------------------------------

    struct FBuildingEntry
    {
        FName ID;
        ESBBuildingType Type;
        FVector Location;
        float Yaw;
        int32 LootCount;
        bool bRooftop;
        int32 Entries;
        void (ASBVillageSpawner::*Assembler)(FSBBuildingDefinition&);
    };

    const FBuildingEntry BuildingTable[] = {
        { "PG_House_S_1",  ESBBuildingType::House_Small,    FVector(-2500, -2000, 0),  15,  2, false, 2, &ASBVillageSpawner::AssembleHouseSmall1 },
        { "PG_House_S_2",  ESBBuildingType::House_Small,    FVector( 1500, -1000, 0), -20,  2, false, 2, &ASBVillageSpawner::AssembleHouseSmall2 },
        { "PG_House_S_3",  ESBBuildingType::House_Small,    FVector(-2000,  2000, 0),  45,  2, false, 1, &ASBVillageSpawner::AssembleHouseSmall3 },
        { "PG_House_S_4",  ESBBuildingType::House_Small,    FVector(-1500,  3500, 0), -10,  3, false, 2, &ASBVillageSpawner::AssembleHouseSmall4 },
        { "PG_House_M_1",  ESBBuildingType::House_Medium,   FVector(-2000,  -500, 0),   5,  4, false, 3, &ASBVillageSpawner::AssembleHouseMedium1 },
        { "PG_House_M_2",  ESBBuildingType::House_Medium,   FVector( 1000,  2500, 0), -30,  4, false, 2, &ASBVillageSpawner::AssembleHouseMedium2 },
        { "PG_House_2S_1", ESBBuildingType::House_TwoStory, FVector( 1500,  1000, 0),   0,  5, true,  3, &ASBVillageSpawner::AssembleHouseTwoStory },
        { "PG_Shop_1",     ESBBuildingType::Shop,           FVector( 1000, -2500, 0),  -5,  3, false, 1, &ASBVillageSpawner::AssembleShop1 },
        { "PG_Shop_2",     ESBBuildingType::Shop,           FVector(-2500,  1500, 0),  25,  3, false, 1, &ASBVillageSpawner::AssembleShop2 },
        { "PG_Well",       ESBBuildingType::Compound,       FVector(    0,     0, 0),   0,  1, false, 4, &ASBVillageSpawner::AssembleWell },
        { "PG_Ruin_1",     ESBBuildingType::Ruin,           FVector( 1500,  3500, 0),  60,  2, false, 3, &ASBVillageSpawner::AssembleRuin },
        { "PG_Compound",   ESBBuildingType::Compound,       FVector(    0,  3000, 0),   0,  0, false, 2, &ASBVillageSpawner::AssembleCompound },
    };

    int32 BuildingCount = 0;
    for (const FBuildingEntry& Entry : BuildingTable)
    {
        FSBBuildingDefinition Def = MakeBuilding(Entry.ID, Entry.Type, Entry.Location,
            Entry.Yaw, Entry.LootCount, Entry.bRooftop, Entry.Entries);

        // Call the assembler to populate pieces
        (this->*(Entry.Assembler))(Def);

        ASBModularBuilding* Building = SpawnBuilding(Def);
        if (Building)
        {
#if WITH_EDITOR
            Building->SetFolderPath(FName(TEXT("PuranaGaon/Generated/Buildings")));
#endif
            GeneratedActors.Add(Building);
            BuildingCount++;
            UE_LOG(LogTemp, Log, TEXT("  Built: %s (%d pieces)"), *Entry.ID.ToString(), Def.Pieces.Num());
        }
    }

    // ---------------------------------------------------------------
    // 2. Spawn all 40 loot markers from Phase 3B design
    // ---------------------------------------------------------------

    struct FLootEntry
    {
        FName MarkerID;
        FVector Location;
        FName BuildingID;
        ESBLootTier Tier;
        bool bFloor;
        int32 MaxItems;
        float Chance;
    };

    const FLootEntry LootTable[] = {
        // Inside PG_House_S_1
        { "PG_Loot_001", FVector(-2300, -1800, 10), "PG_House_S_1", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_002", FVector(-2400, -1900, 10), "PG_House_S_1", ESBLootTier::High, true, 2, 0.7f },
        // Inside PG_House_S_2
        { "PG_Loot_003", FVector( 1600,  -900, 10), "PG_House_S_2", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_004", FVector( 1700,  -800, 10), "PG_House_S_2", ESBLootTier::High, true, 2, 0.7f },
        // Inside PG_House_S_3
        { "PG_Loot_005", FVector(-1900,  2100, 10), "PG_House_S_3", ESBLootTier::High, true, 2, 0.7f },
        { "PG_Loot_006", FVector(-1800,  2200, 10), "PG_House_S_3", ESBLootTier::High, true, 2, 0.6f },
        // Inside PG_House_S_4
        { "PG_Loot_007", FVector(-1400,  3600, 10), "PG_House_S_4", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_008", FVector(-1500,  3700, 10), "PG_House_S_4", ESBLootTier::High, true, 2, 0.7f },
        { "PG_Loot_009", FVector(-1300,  3550, 10), "PG_House_S_4", ESBLootTier::High, true, 2, 0.6f },
        // Inside PG_House_M_1
        { "PG_Loot_010", FVector(-1900,  -400, 10), "PG_House_M_1", ESBLootTier::High, true, 2, 0.9f },
        { "PG_Loot_011", FVector(-1800,  -300, 10), "PG_House_M_1", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_012", FVector(-1700,  -500, 10), "PG_House_M_1", ESBLootTier::High, true, 2, 0.7f },
        { "PG_Loot_013", FVector(-2000,  -200, 10), "PG_House_M_1", ESBLootTier::High, true, 2, 0.7f },
        // Inside PG_House_M_2
        { "PG_Loot_014", FVector( 1100,  2600, 10), "PG_House_M_2", ESBLootTier::High, true, 2, 0.9f },
        { "PG_Loot_015", FVector( 1200,  2700, 10), "PG_House_M_2", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_016", FVector( 1000,  2800, 10), "PG_House_M_2", ESBLootTier::High, true, 2, 0.7f },
        { "PG_Loot_017", FVector( 1300,  2550, 10), "PG_House_M_2", ESBLootTier::High, true, 2, 0.7f },
        // Inside PG_House_2S_1 ground floor
        { "PG_Loot_018", FVector( 1600,  1100, 10), "PG_House_2S_1", ESBLootTier::High, true, 3, 0.9f },
        { "PG_Loot_019", FVector( 1700,  1200, 10), "PG_House_2S_1", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_020", FVector( 1800,  1050, 10), "PG_House_2S_1", ESBLootTier::High, true, 2, 0.8f },
        // Inside PG_House_2S_1 upper floor
        { "PG_Loot_021", FVector( 1600,  1100, 310), "PG_House_2S_1", ESBLootTier::High, true, 3, 0.9f },
        { "PG_Loot_022", FVector( 1700,  1200, 310), "PG_House_2S_1", ESBLootTier::High, true, 2, 0.8f },
        // Inside PG_Shop_1
        { "PG_Loot_023", FVector( 1100, -2400, 10),  "PG_Shop_1", ESBLootTier::High, true,  2, 0.8f },
        { "PG_Loot_024", FVector( 1200, -2350, 95),  "PG_Shop_1", ESBLootTier::High, false, 2, 0.7f },
        { "PG_Loot_025", FVector( 1050, -2300, 10),  "PG_Shop_1", ESBLootTier::High, true,  2, 0.7f },
        // Inside PG_Shop_2
        { "PG_Loot_026", FVector(-2400,  1600, 10),  "PG_Shop_2", ESBLootTier::High, true,  2, 0.8f },
        { "PG_Loot_027", FVector(-2350,  1700, 95),  "PG_Shop_2", ESBLootTier::High, false, 2, 0.7f },
        { "PG_Loot_028", FVector(-2450,  1550, 10),  "PG_Shop_2", ESBLootTier::High, true,  2, 0.7f },
        // At PG_Well
        { "PG_Loot_029", FVector(   50,    50, 10),  "PG_Well", ESBLootTier::Medium, true, 1, 0.5f },
        // Inside PG_Ruin_1
        { "PG_Loot_030", FVector( 1600,  3600, 10),  "PG_Ruin_1", ESBLootTier::High, true, 2, 0.8f },
        { "PG_Loot_031", FVector( 1550,  3650, 10),  "PG_Ruin_1", ESBLootTier::High, true, 2, 0.7f },
        // Outdoor spawns
        { "PG_Loot_032", FVector(  150,  -150,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.5f },
        { "PG_Loot_033", FVector(    0, -2800,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.5f },
        { "PG_Loot_034", FVector( -200,  3200,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.4f },
        { "PG_Loot_035", FVector(  900, -2500, 95),  NAME_None, ESBLootTier::Medium, false, 1, 0.5f },
        { "PG_Loot_036", FVector(-2600,  1450, 75),  NAME_None, ESBLootTier::Medium, false, 1, 0.5f },
        { "PG_Loot_037", FVector(-2800, -1500,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.4f },
        { "PG_Loot_038", FVector( 2500,   500,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.4f },
        { "PG_Loot_039", FVector(-2200, -1200,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.5f },
        { "PG_Loot_040", FVector(  200,  4000,  5),  NAME_None, ESBLootTier::Medium, true, 2, 0.4f },
    };

    int32 LootCount = 0;
    for (const FLootEntry& Entry : LootTable)
    {
        FSBLootSpawnDefinition Def;
        Def.MarkerID = Entry.MarkerID;
        Def.WorldLocation = Entry.Location;
        Def.OwningBuildingID = Entry.BuildingID;
        Def.LootTier = Entry.Tier;
        Def.bIsFloorSpawn = Entry.bFloor;
        Def.MaxItems = Entry.MaxItems;
        Def.SpawnChance = Entry.Chance;

        ASBLootSpawnPoint* Loot = SpawnLootPoint(Def);
        if (Loot)
        {
#if WITH_EDITOR
            Loot->SetFolderPath(FName(TEXT("PuranaGaon/Generated/LootSpawns")));
#endif
            GeneratedActors.Add(Loot);
            LootCount++;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("=== Purana Gaon Complete ==="));
    UE_LOG(LogTemp, Log, TEXT("  Buildings: %d"), BuildingCount);
    UE_LOG(LogTemp, Log, TEXT("  Loot spawns: %d"), LootCount);
    UE_LOG(LogTemp, Log, TEXT("  Total actors: %d"), GeneratedActors.Num());

#if WITH_EDITOR
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Green,
            FString::Printf(TEXT("Purana Gaon Generated: %d buildings, %d loot spawns"), BuildingCount, LootCount));
    }
#endif
}

// ============================================================================
// CLEAR GENERATED VILLAGE
// ============================================================================

void ASBVillageSpawner::ClearGeneratedVillage()
{
    for (TObjectPtr<AActor>& Actor : GeneratedActors)
    {
        if (Actor && IsValid(Actor))
        {
            Actor->Destroy();
        }
    }
    GeneratedActors.Empty();

    UE_LOG(LogTemp, Log, TEXT("Purana Gaon: Cleared all generated actors."));

#if WITH_EDITOR
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Purana Gaon: Village cleared."));
    }
#endif
}

// ============================================================================
// EXISTING SpawnVillage / ClearVillage (manual mode — unchanged)
// ============================================================================

void ASBVillageSpawner::SpawnVillage()
{
    UWorld* World = GetWorld();
    if (!World) return;

    ClearVillage();

    for (const FSBBuildingDefinition& Def : Buildings)
    {
        ASBModularBuilding* Building = SpawnBuilding(Def);
        if (Building)
        {
            SpawnedActors.Add(Building);
        }
    }

    for (const FSBLootSpawnDefinition& Def : LootSpawns)
    {
        ASBLootSpawnPoint* Loot = SpawnLootPoint(Def);
        if (Loot)
        {
            SpawnedActors.Add(Loot);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("SBVillageSpawner: Spawned %d buildings, %d loot points for %s"),
        Buildings.Num(), LootSpawns.Num(), *POIID.ToString());
}

void ASBVillageSpawner::ClearVillage()
{
    for (TObjectPtr<AActor>& Actor : SpawnedActors)
    {
        if (Actor && IsValid(Actor))
        {
            Actor->Destroy();
        }
    }
    SpawnedActors.Empty();
}

// ============================================================================
// SPAWN HELPERS (shared by both manual and auto modes)
// ============================================================================

ASBModularBuilding* ASBVillageSpawner::SpawnBuilding(const FSBBuildingDefinition& Def)
{
    UWorld* World = GetWorld();
    if (!World) return nullptr;

    const FVector SpawnLocation = GetActorLocation() + Def.WorldLocation;
    const FRotator SpawnRotation = GetActorRotation() + Def.WorldRotation;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASBModularBuilding* Building = World->SpawnActor<ASBModularBuilding>(
        ASBModularBuilding::StaticClass(), SpawnLocation, SpawnRotation, Params);

    if (!Building) return nullptr;

    Building->BuildingID = Def.BuildingID;
    Building->BuildingType = Def.BuildingType;
    Building->OwningPOIID = POIID;
    Building->LootSpawnCount = Def.LootSpawnCount;
    Building->bHasRooftopAccess = Def.bHasRooftopAccess;
    Building->EntryExitCount = Def.EntryExitCount;

    for (int32 i = 0; i < Def.Pieces.Num(); ++i)
    {
        const FSBBuildingPiece& Piece = Def.Pieces[i];
        if (!Piece.Mesh) continue;

        FName CompName = *FString::Printf(TEXT("Piece_%s_%d"), *Def.BuildingID.ToString(), i);
        UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(Building, CompName);
        MeshComp->SetStaticMesh(Piece.Mesh);
        MeshComp->SetRelativeLocation(Piece.RelativeLocation);
        MeshComp->SetRelativeRotation(Piece.RelativeRotation);
        MeshComp->SetMobility(EComponentMobility::Static);
        MeshComp->SetCollisionProfileName(TEXT("BlockAll"));
        MeshComp->RegisterComponent();
        MeshComp->AttachToComponent(Building->GetRootComponent(),
            FAttachmentTransformRules::KeepRelativeTransform);
    }

    return Building;
}

ASBLootSpawnPoint* ASBVillageSpawner::SpawnLootPoint(const FSBLootSpawnDefinition& Def)
{
    UWorld* World = GetWorld();
    if (!World) return nullptr;

    const FVector SpawnLocation = GetActorLocation() + Def.WorldLocation;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASBLootSpawnPoint* LootPoint = World->SpawnActor<ASBLootSpawnPoint>(
        ASBLootSpawnPoint::StaticClass(), SpawnLocation, FRotator::ZeroRotator, Params);

    if (!LootPoint) return nullptr;

    LootPoint->OwningPOIID = POIID;
    LootPoint->OwningBuildingID = Def.OwningBuildingID;
    LootPoint->LootTier = Def.LootTier;
    LootPoint->bIsFloorSpawn = Def.bIsFloorSpawn;
    LootPoint->MaxItems = Def.MaxItems;
    LootPoint->SpawnChance = Def.SpawnChance;

#if WITH_EDITOR
    LootPoint->SetFolderPath(FName(TEXT("PuranaGaon/Generated/LootSpawns")));
    LootPoint->SetActorLabel(*Def.MarkerID.ToString());
#endif

    return LootPoint;
}
