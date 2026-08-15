// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBRoadSpline.generated.h"

class USplineComponent;
class USplineMeshComponent;

UENUM(BlueprintType)
enum class ESBRoadType : uint8
{
    MainRoad,
    SecondaryRoad,
    DirtPath,
    CoastalPath,
    HillRoute,
    RiverAccess
};

/**
 * Spline-based road actor for the path network.
 * Place in level and edit spline points to define roads.
 * Road type determines width and future material.
 */
UCLASS()
class STORMBREAKER_API ASBRoadSpline : public AActor
{
    GENERATED_BODY()

public:
    ASBRoadSpline();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USplineComponent> RoadSpline = nullptr;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Road")
    ESBRoadType RoadType = ESBRoadType::MainRoad;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Road")
    float RoadWidth = 800.0f;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Road")
    FName RoadID;

    /** Gets width based on road type defaults. */
    float GetDefaultWidth() const;
};
