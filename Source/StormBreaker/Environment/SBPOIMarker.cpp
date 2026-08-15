// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBPOIMarker.h"
#include "Components/BoxComponent.h"

#if WITH_EDITORONLY_DATA
#include "Components/BillboardComponent.h"
#endif

ASBPOIMarker::ASBPOIMarker()
{
    PrimaryActorTick.bCanEverTick = false;

    POIBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("POIBounds"));
    POIBounds->SetBoxExtent(FVector(5000.0f, 5000.0f, 2000.0f));
    POIBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    POIBounds->SetHiddenInGame(true);
    POIBounds->ShapeColor = FColor::Yellow;
    RootComponent = POIBounds;

#if WITH_EDITORONLY_DATA
    EditorSprite = CreateDefaultSubobject<UBillboardComponent>(TEXT("EditorSprite"));
    EditorSprite->SetupAttachment(RootComponent);
    EditorSprite->bHiddenInGame = true;
#endif
}
