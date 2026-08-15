// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBRoadSpline.h"
#include "Components/SplineComponent.h"

ASBRoadSpline::ASBRoadSpline()
{
    PrimaryActorTick.bCanEverTick = false;

    RoadSpline = CreateDefaultSubobject<USplineComponent>(TEXT("RoadSpline"));
    RootComponent = RoadSpline;
    RoadSpline->SetClosedLoop(false);
}

float ASBRoadSpline::GetDefaultWidth() const
{
    switch (RoadType)
    {
    case ESBRoadType::MainRoad:      return 1000.0f;
    case ESBRoadType::SecondaryRoad: return 600.0f;
    case ESBRoadType::DirtPath:      return 300.0f;
    case ESBRoadType::CoastalPath:   return 400.0f;
    case ESBRoadType::HillRoute:     return 350.0f;
    case ESBRoadType::RiverAccess:   return 250.0f;
    default:                         return 500.0f;
    }
}
