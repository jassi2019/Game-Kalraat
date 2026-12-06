// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBFireLight.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/**
 * Jalti lau (mashaal / diya / alaav): chamakta lau-mesh + timtimaati narangi roshni.
 * Lobby aur spawn island mein. Size se chhota diya ya bada alaav.
 */
UCLASS()
class STORMBREAKER_API ASBFireLight : public AActor
{
    GENERATED_BODY()

public:
    ASBFireLight();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnConstruction(const FTransform& Transform) override;

    /** 1 = mashaal, 0.4 = diya, 3 = alaav. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Fire")
    float Size = 1.0f;

    /** Roshni (candela). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Fire")
    float Brightness = 30.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Fire")
    FLinearColor FireColor = FLinearColor(1.0f, 0.42f, 0.12f, 1.0f);

    /** Kohre mein roshni ki kirnein. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Fire")
    float FogGlow = 2.0f;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT|Fire")
    TObjectPtr<UStaticMeshComponent> Flame = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT|Fire")
    TObjectPtr<UStaticMeshComponent> Core = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT|Fire")
    TObjectPtr<UPointLightComponent> Light = nullptr;

private:
    void Apply();
    float Seed = 0.0f;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> FlameMat = nullptr;
};
