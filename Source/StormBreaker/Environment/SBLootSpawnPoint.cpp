// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBLootSpawnPoint.h"
#include "Components/SphereComponent.h"

#if WITH_EDITORONLY_DATA
#include "Components/BillboardComponent.h"
#endif

ASBLootSpawnPoint::ASBLootSpawnPoint()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    SpawnRadius = CreateDefaultSubobject<USphereComponent>(TEXT("SpawnRadius"));
    SpawnRadius->SetupAttachment(SceneRoot);
    SpawnRadius->SetSphereRadius(50.0f);
    SpawnRadius->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SpawnRadius->SetHiddenInGame(true);
    SpawnRadius->ShapeColor = FColor::Green;

#if WITH_EDITORONLY_DATA
    EditorSprite = CreateDefaultSubobject<UBillboardComponent>(TEXT("EditorSprite"));
    EditorSprite->SetupAttachment(SceneRoot);
    EditorSprite->bHiddenInGame = true;
#endif
}
