// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBFixMaterials.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Engine/World.h"

ASBFixMaterials::ASBFixMaterials()
{
    PrimaryActorTick.bCanEverTick = false;
    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
}

static UMaterialInstanceDynamic* MakeColor(UObject* Outer, const FString& Name, FLinearColor C)
{
    UMaterial* Base = (UMaterial*)StaticLoadObject(UMaterial::StaticClass(), nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Base) return nullptr;
    UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Outer, FName(*Name));
    if (M) M->SetVectorParameterValue(TEXT("Color"), C);
    return M;
}

void ASBFixMaterials::FixAllMaterials()
{
    UWorld* W = GetWorld();
    if (!W) return;

    // Create all materials
    auto Mat_Plaster    = MakeColor(this, "Plaster",    FLinearColor(0.82f, 0.75f, 0.65f));
    auto Mat_Brick      = MakeColor(this, "Brick",      FLinearColor(0.65f, 0.30f, 0.18f));
    auto Mat_Concrete   = MakeColor(this, "Concrete",   FLinearColor(0.50f, 0.48f, 0.45f));
    auto Mat_Wood       = MakeColor(this, "Wood",       FLinearColor(0.40f, 0.25f, 0.15f));
    auto Mat_Metal      = MakeColor(this, "Metal",      FLinearColor(0.30f, 0.28f, 0.25f));
    auto Mat_RoofTile   = MakeColor(this, "RoofTile",   FLinearColor(0.70f, 0.35f, 0.18f));
    auto Mat_Thatch     = MakeColor(this, "Thatch",     FLinearColor(0.60f, 0.50f, 0.30f));
    auto Mat_Ground     = MakeColor(this, "Ground",     FLinearColor(0.35f, 0.28f, 0.18f));
    auto Mat_Road       = MakeColor(this, "Road",       FLinearColor(0.45f, 0.35f, 0.22f));
    auto Mat_TreeTrunk  = MakeColor(this, "TreeTrunk",  FLinearColor(0.30f, 0.20f, 0.10f));
    auto Mat_TreeCanopy = MakeColor(this, "TreeCanopy", FLinearColor(0.15f, 0.40f, 0.12f));
    auto Mat_Bush       = MakeColor(this, "Bush",       FLinearColor(0.20f, 0.45f, 0.15f));
    auto Mat_Rock       = MakeColor(this, "Rock",       FLinearColor(0.40f, 0.38f, 0.35f));
    auto Mat_Water      = MakeColor(this, "Water",      FLinearColor(0.10f, 0.25f, 0.35f));
    auto Mat_Field      = MakeColor(this, "Field",      FLinearColor(0.30f, 0.40f, 0.15f));
    auto Mat_Hill       = MakeColor(this, "Hill",       FLinearColor(0.25f, 0.35f, 0.18f));
    auto Mat_FenceStone = MakeColor(this, "FenceStone", FLinearColor(0.45f, 0.42f, 0.38f));

    int32 Fixed = 0;

    for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
    {
        AStaticMeshActor* A = *It;
        if (!A || !A->GetStaticMeshComponent()) continue;

        UStaticMeshComponent* SMC = A->GetStaticMeshComponent();
#if WITH_EDITOR
        FString Label = A->GetActorLabel();
#else
        FString Label = A->GetName();   // phone build mein actor label nahi hota
#endif
        FString MeshName;
        if (SMC->GetStaticMesh())
        {
            MeshName = SMC->GetStaticMesh()->GetName();
        }

        // Combine label + mesh name for matching
        FString Match = Label + TEXT(" ") + MeshName;

        UMaterialInterface* Mat = nullptr;

        // Building pieces
        if (Match.Contains("Wall") && !Match.Contains("Broken"))        Mat = Mat_Plaster;
        else if (Match.Contains("WallBroken"))                           Mat = Mat_Brick;
        else if (Match.Contains("WallCorner"))                           Mat = Mat_Plaster;
        else if (Match.Contains("Floor_Stone"))                          Mat = Mat_Concrete;
        else if (Match.Contains("Floor_Wood"))                           Mat = Mat_Wood;
        else if (Match.Contains("Roof_Tile"))                            Mat = Mat_RoofTile;
        else if (Match.Contains("Roof_Thatch"))                          Mat = Mat_Thatch;
        else if (Match.Contains("Roof_Flat"))                            Mat = Mat_Concrete;
        else if (Match.Contains("Door") || Match.Contains("ShopFront")) Mat = Mat_Wood;
        else if (Match.Contains("Window") || Match.Contains("Gate"))    Mat = Mat_Metal;
        else if (Match.Contains("Stair_Stone") || Match.Contains("Pillar_Stone")) Mat = Mat_Concrete;
        else if (Match.Contains("Stair_Wood") || Match.Contains("Pillar_Wood"))   Mat = Mat_Wood;
        else if (Match.Contains("Fence_Stone"))                          Mat = Mat_FenceStone;
        else if (Match.Contains("Fence_Wood"))                           Mat = Mat_Wood;
        // Environment
        else if (Match.Contains("Tree_Trunk"))   Mat = Mat_TreeTrunk;
        else if (Match.Contains("Tree_Canopy"))  Mat = Mat_TreeCanopy;
        else if (Match.Contains("Bush"))         Mat = Mat_Bush;
        else if (Match.Contains("Rock"))         Mat = Mat_Rock;
        else if (Match.Contains("Pond_Water"))   Mat = Mat_Water;
        else if (Match.Contains("Road") || Match.Contains("Path")) Mat = Mat_Road;
        else if (Match.Contains("Field"))        Mat = Mat_Field;
        else if (Match.Contains("Hill"))         Mat = Mat_Hill;
        else if (Match.Contains("Ground") || Match.Contains("Terrain")) Mat = Mat_Ground;

        if (Mat)
        {
            for (int32 i = 0; i < SMC->GetNumMaterials(); ++i)
            {
                SMC->SetMaterial(i, Mat);
            }
            Fixed++;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("FixAllMaterials: Applied materials to %d actors"), Fixed);

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Green,
            FString::Printf(TEXT("Materials applied to %d actors"), Fixed));
    }
}

void ASBFixMaterials::FixLighting()
{
    UWorld* W = GetWorld();
    if (!W) return;

    bool bFirst = true;
    int32 Removed = 0;

    for (TActorIterator<ADirectionalLight> It(W); It; ++It)
    {
        ADirectionalLight* DL = *It;
        if (bFirst)
        {
            bFirst = false;
            DL->GetLightComponent()->SetIntensity(8.0f);
            DL->GetLightComponent()->SetLightColor(FColor(255, 240, 220));
            DL->SetActorRotation(FRotator(-50, 160, 0));
#if WITH_EDITOR
            DL->SetActorLabel(TEXT("Sun_Primary"));
#endif
        }
        else
        {
            DL->Destroy();
            Removed++;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("FixLighting: Removed %d duplicate lights"), Removed);

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Yellow,
            FString::Printf(TEXT("Removed %d duplicate DirectionalLights"), Removed));
    }
}
