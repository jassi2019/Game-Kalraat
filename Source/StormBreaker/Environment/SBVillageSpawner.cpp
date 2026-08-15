// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBVillageSpawner.h"
#include "Environment/SBModularBuilding.h"
#include "Environment/SBLootSpawnPoint.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

ASBVillageSpawner::ASBVillageSpawner()
{
    PrimaryActorTick.bCanEverTick = false;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
}

void ASBVillageSpawner::SpawnVillage()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    ClearVillage();

    const FVector SpawnerOrigin = GetActorLocation();

    // Spawn buildings
    for (const FSBBuildingDefinition& Def : Buildings)
    {
        ASBModularBuilding* Building = SpawnBuilding(Def);
        if (Building)
        {
            SpawnedActors.Add(Building);
        }
    }

    // Spawn loot points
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

ASBModularBuilding* ASBVillageSpawner::SpawnBuilding(const FSBBuildingDefinition& Def)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    const FVector SpawnLocation = GetActorLocation() + Def.WorldLocation;
    const FRotator SpawnRotation = GetActorRotation() + Def.WorldRotation;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASBModularBuilding* Building = World->SpawnActor<ASBModularBuilding>(
        ASBModularBuilding::StaticClass(), SpawnLocation, SpawnRotation, Params);

    if (!Building)
    {
        return nullptr;
    }

    Building->BuildingID = Def.BuildingID;
    Building->BuildingType = Def.BuildingType;
    Building->OwningPOIID = POIID;
    Building->LootSpawnCount = Def.LootSpawnCount;
    Building->bHasRooftopAccess = Def.bHasRooftopAccess;
    Building->EntryExitCount = Def.EntryExitCount;

    // Attach modular pieces as static mesh components
    for (int32 i = 0; i < Def.Pieces.Num(); ++i)
    {
        const FSBBuildingPiece& Piece = Def.Pieces[i];
        if (!Piece.Mesh)
        {
            continue;
        }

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

#if WITH_EDITOR
    Building->SetFolderPath(FName(TEXT("PuranaGaon/Buildings")));
#endif

    return Building;
}

ASBLootSpawnPoint* ASBVillageSpawner::SpawnLootPoint(const FSBLootSpawnDefinition& Def)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    const FVector SpawnLocation = GetActorLocation() + Def.WorldLocation;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASBLootSpawnPoint* LootPoint = World->SpawnActor<ASBLootSpawnPoint>(
        ASBLootSpawnPoint::StaticClass(), SpawnLocation, FRotator::ZeroRotator, Params);

    if (!LootPoint)
    {
        return nullptr;
    }

    LootPoint->OwningPOIID = POIID;
    LootPoint->OwningBuildingID = Def.OwningBuildingID;
    LootPoint->LootTier = Def.LootTier;
    LootPoint->bIsFloorSpawn = Def.bIsFloorSpawn;
    LootPoint->MaxItems = Def.MaxItems;
    LootPoint->SpawnChance = Def.SpawnChance;

#if WITH_EDITOR
    LootPoint->SetFolderPath(FName(TEXT("PuranaGaon/LootSpawns")));
    LootPoint->SetActorLabel(*Def.MarkerID.ToString());
#endif

    return LootPoint;
}
