// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBPCGExclusionHelper.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

USBPCGExclusionHelper::USBPCGExclusionHelper()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void USBPCGExclusionHelper::CollectExclusionData()
{
    BuildingBoxes.Empty();
    PathBoxes.Empty();

    UWorld* World = GetWorld();
    if (!World) return;

    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* Actor = *It;
        if (!Actor) continue;

        // Building exclusion
        if (Actor->ActorHasTag(FName(TEXT("VillageBuilding"))))
        {
            FBox Bounds = Actor->GetComponentsBoundingBox(true);
            // Expand by buffer
            Bounds = Bounds.ExpandBy(BuildingBuffer);
            BuildingBoxes.Add(Bounds);
        }

        // Path exclusion
        if (Actor->ActorHasTag(FName(TEXT("VillagePath"))))
        {
            FBox Bounds = Actor->GetComponentsBoundingBox(true);
            Bounds = Bounds.ExpandBy(PathClearance);
            PathBoxes.Add(Bounds);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("PCGExclusionHelper: %d building zones, %d path zones"),
        BuildingBoxes.Num(), PathBoxes.Num());
}

bool USBPCGExclusionHelper::IsExcluded(FVector WorldPosition) const
{
    // Check building exclusion
    for (const FBox& Box : BuildingBoxes)
    {
        if (Box.IsInsideOrOn(WorldPosition))
        {
            return true;
        }
    }

    // Check path exclusion
    for (const FBox& Box : PathBoxes)
    {
        if (Box.IsInsideOrOn(WorldPosition))
        {
            return true;
        }
    }

    return false;
}
