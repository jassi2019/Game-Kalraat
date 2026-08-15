// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBBridgeBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Net/UnrealNetwork.h"

ASBBridgeBase::ASBBridgeBase()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    bIsIntact = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    BridgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeMesh"));
    BridgeMesh->SetupAttachment(SceneRoot);
    BridgeMesh->SetCollisionProfileName(TEXT("BlockAll"));

    TraversalVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("TraversalVolume"));
    TraversalVolume->SetupAttachment(SceneRoot);
    TraversalVolume->SetBoxExtent(FVector(BridgeLength * 0.5f, BridgeWidth * 0.5f, 200.0f));
    TraversalVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TraversalVolume->SetHiddenInGame(true);
}

void ASBBridgeBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASBBridgeBase, bIsIntact);
}
