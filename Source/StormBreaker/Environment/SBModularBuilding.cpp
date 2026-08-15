// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBModularBuilding.h"
#include "Components/BoxComponent.h"

ASBModularBuilding::ASBModularBuilding()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    BuildingBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("BuildingBounds"));
    BuildingBounds->SetupAttachment(SceneRoot);
    BuildingBounds->SetBoxExtent(FVector(400.0f, 400.0f, 350.0f));
    BuildingBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BuildingBounds->SetHiddenInGame(true);
    BuildingBounds->ShapeColor = FColor::Cyan;
}

FBox ASBModularBuilding::GetBuildingBounds() const
{
    if (BuildingBounds)
    {
        return FBox(
            BuildingBounds->GetComponentLocation() - BuildingBounds->GetScaledBoxExtent(),
            BuildingBounds->GetComponentLocation() + BuildingBounds->GetScaledBoxExtent()
        );
    }
    return FBox(GetActorLocation() - FVector(400.0f), GetActorLocation() + FVector(400.0f));
}
