// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBFixMaterials.generated.h"

/**
 * Drop this actor into the level and click "Fix All Materials" in Details.
 * It will iterate every StaticMeshActor in the current level and apply
 * colored materials based on the actor label / mesh name.
 *
 * Also removes duplicate DirectionalLights.
 */
UCLASS()
class STORMBREAKER_API ASBFixMaterials : public AActor
{
    GENERATED_BODY()

public:
    ASBFixMaterials();

    /** Applies proper colored materials to ALL actors in the level. */
    UFUNCTION(CallInEditor, Category = "Purana Gaon")
    void FixAllMaterials();

    /** Removes duplicate DirectionalLights (keeps only one sun). */
    UFUNCTION(CallInEditor, Category = "Purana Gaon")
    void FixLighting();
};
