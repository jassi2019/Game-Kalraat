// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBBridgeBase.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class UNavModifierComponent;

/**
 * Base bridge actor for EK PUL and future crossings.
 * Vehicle-compatible, AI-navigable, with future destruction support.
 */
UCLASS()
class STORMBREAKER_API ASBBridgeBase : public AActor
{
    GENERATED_BODY()

public:
    ASBBridgeBase();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BridgeMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> TraversalVolume = nullptr;

    // --- Config ---

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Bridge")
    FName BridgeID = FName("EkPul");

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "StormBreaker|Bridge")
    FText DisplayName = FText::FromString("Ek Pul");

    /** Width in cm — must support vehicles. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Bridge")
    float BridgeWidth = 1200.0f;

    /** Length in cm. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Bridge")
    float BridgeLength = 5000.0f;

    /** Whether this bridge can be destroyed in future phases. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StormBreaker|Bridge")
    bool bSupportsDestruction = true;

    UFUNCTION(BlueprintPure, Category = "StormBreaker|Bridge")
    bool IsIntact() const { return bIsIntact; }

protected:
    UPROPERTY(Replicated)
    uint8 bIsIntact : 1;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
