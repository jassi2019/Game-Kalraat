// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBFireLight.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASBFireLight::ASBFireLight()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlameM(TEXT("/Game/Environment/FX/M_KR_Flame.M_KR_Flame"));

    // bahar ki lau (narangi, adhi-paardarshi) + andar ka safed-peela garam hissa
    Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flame"));
    Flame->SetupAttachment(RootComponent);
    Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
    Core->SetupAttachment(RootComponent);
    for (UStaticMeshComponent* C : { Flame.Get(), Core.Get() })
    {
        if (Sphere.Succeeded()) { C->SetStaticMesh(Sphere.Object); }
        if (FlameM.Succeeded()) { C->SetMaterial(0, FlameM.Object); }
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
    }

    Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
    Light->SetupAttachment(RootComponent);
    Light->SetCastShadows(true);
}

void ASBFireLight::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Apply();
}

void ASBFireLight::Apply()
{
    const float S = FMath::Max(Size, 0.1f);
    Flame->SetRelativeLocation(FVector(0, 0, 14.0f * S));
    Flame->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.34f) * S);
    Core->SetRelativeLocation(FVector(0, 0, 9.0f * S));
    Core->SetRelativeScale3D(FVector(0.07f, 0.07f, 0.15f) * S);
    Light->SetRelativeLocation(FVector(0, 0, 25.0f * S));
    Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(Brightness);
    Light->SetAttenuationRadius(700.0f * FMath::Sqrt(S) * FMath::Sqrt(Brightness / 30.0f));
    Light->SetLightColor(FireColor);
    Light->SetVolumetricScatteringIntensity(FogGlow);
    Light->SetSourceRadius(4.0f * S);
}

void ASBFireLight::BeginPlay()
{
    Super::BeginPlay();
    Apply();
    Seed = FMath::FRandRange(0.0f, 100.0f);
    if (UMaterialInterface* M = Flame->GetMaterial(0))
    {
        FlameMat = UMaterialInstanceDynamic::Create(M, this);
        Flame->SetMaterial(0, FlameMat);
        FlameMat->SetVectorParameterValue(TEXT("Color"), FireColor);
        UMaterialInstanceDynamic* CoreMat = UMaterialInstanceDynamic::Create(M, this);
        CoreMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.85f, 0.45f, 1.0f));
        CoreMat->SetScalarParameterValue(TEXT("Intensity"), 1.6f);
        Core->SetMaterial(0, CoreMat);
    }
}

void ASBFireLight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // aag ki tarah: do alag raftaar ke noise mila kar timtimana
    const float T = GetWorld()->GetTimeSeconds() + Seed;
    const float N = 0.5f * FMath::PerlinNoise1D(T * 4.1f) + 0.3f * FMath::PerlinNoise1D(T * 11.3f + 7.0f) + 0.2f * FMath::Sin(T * 23.0f);
    const float K = FMath::Clamp(0.82f + 0.35f * N, 0.45f, 1.2f);
    Light->SetIntensity(Brightness * K);
    const float S = FMath::Max(Size, 0.1f);
    Flame->SetRelativeScale3D(FVector(0.16f * (1.0f + 0.08f * N), 0.16f * (1.0f - 0.06f * N), 0.34f * K) * S);
    Flame->SetRelativeLocation(FVector(1.5f * FMath::PerlinNoise1D(T * 3.0f), 1.5f * FMath::PerlinNoise1D(T * 3.3f + 4.0f), 14.0f * S));
    if (FlameMat) { FlameMat->SetScalarParameterValue(TEXT("Intensity"), 0.9f * K); }
}
