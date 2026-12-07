// Copyright StormBreaker Games. All Rights Reserved.

#include "Gameplay/SBLoot.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
    const TCHAR* MeshPath(ESBItem Item, int32 Level)
    {
        static FString S;
        switch (Item)
        {
        case ESBItem::Mac10:       return TEXT("/Game/MAC10/Meshes/SM_Mac10_Non_Rigged.SM_Mac10_Non_Rigged");
        case ESBItem::Ammo:        return TEXT("/Game/Environment/Loot/SM_Loot_AmmoBox.SM_Loot_AmmoBox");
        case ESBItem::Bandage:     return TEXT("/Game/Environment/Loot/SM_Loot_Bandage.SM_Loot_Bandage");
        case ESBItem::FirstAid:    return TEXT("/Game/Environment/Loot/SM_Loot_FirstAid.SM_Loot_FirstAid");
        case ESBItem::EnergyDrink: return TEXT("/Game/Environment/Loot/SM_Loot_EnergyDrink.SM_Loot_EnergyDrink");
        default: break;
        }
        const TCHAR* Kind = Item == ESBItem::Helmet ? TEXT("Helmet") : (Item == ESBItem::Vest ? TEXT("Vest") : TEXT("Bag"));
        S = FString::Printf(TEXT("/Game/Environment/Loot/SM_Loot_%s_%d.SM_Loot_%s_%d"), Kind, Level, Kind, Level);
        return *S;
    }

    /** Ghar ka andar ka aadha naap (cm, model ke hisaab se): build_mud_kit.py ke w/2 - deewar - 45cm. */
    bool HouseInterior(const FString& MeshName, FVector2D& Half)
    {
        static const TMap<FString, FVector2D> Sizes =
        {
            { TEXT("SM_Mud_House_A"), FVector2D(600.0f, 500.0f) },
            { TEXT("SM_Mud_House_B"), FVector2D(650.0f, 500.0f) },
            { TEXT("SM_Mud_House_C"), FVector2D(500.0f, 420.0f) },
            { TEXT("SM_Mud_House_D"), FVector2D(900.0f, 550.0f) },
            { TEXT("SM_Mud_House_E"), FVector2D(800.0f, 600.0f) },
            { TEXT("SM_Mud_House_F"), FVector2D(700.0f, 450.0f) },
        };
        const FVector2D* WD = Sizes.Find(MeshName);
        if (!WD) { return false; }
        Half = FVector2D(WD->X * 0.5f - 32.0f - 45.0f, WD->Y * 0.5f - 32.0f - 45.0f);
        return true;
    }
}

// ---------------------------------------------------------------- PICKUP
ASBLootPickup::ASBLootPickup()
{
    PrimaryActorTick.bCanEverTick = false;
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    RootComponent = Mesh;

    Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
    Glow->SetupAttachment(Mesh);
    Glow->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
    Glow->SetIntensityUnits(ELightUnits::Unitless);
    Glow->SetIntensity(6.0f);
    Glow->SetAttenuationRadius(170.0f);
    Glow->SetLightColor(FLinearColor(1.0f, 0.78f, 0.45f));
    Glow->SetCastShadows(false);
    Glow->MaxDrawDistance = 2200.0f;          // door se roshni band (sasta)
}

void ASBLootPickup::Setup(ESBItem InItem, int32 InLevel, int32 InAmount)
{
    Item = InItem;
    Level = FMath::Clamp(InLevel, 1, 3);
    Amount = FMath::Max(InAmount, 1);
    if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, MeshPath(Item, Level)))
    {
        Mesh->SetStaticMesh(M);
    }
}

FString ASBLootPickup::ItemName(ESBItem Item, int32 Level)
{
    switch (Item)
    {
    case ESBItem::Mac10:       return TEXT("MAC-10");
    case ESBItem::Ammo:        return TEXT("Ammo");
    case ESBItem::Helmet:      return FString::Printf(TEXT("Helmet (Lv.%d)"), Level);
    case ESBItem::Vest:        return FString::Printf(TEXT("Vest (Lv.%d)"), Level);
    case ESBItem::Bag:         return FString::Printf(TEXT("Bag (Lv.%d)"), Level);
    case ESBItem::Bandage:     return TEXT("Bandage");
    case ESBItem::FirstAid:    return TEXT("First Aid Kit");
    case ESBItem::EnergyDrink: return TEXT("Energy Drink");
    }
    return TEXT("Item");
}

FString ASBLootPickup::DisplayName() const
{
    const FString N = ItemName(Item, Level);
    return Amount > 1 ? FString::Printf(TEXT("%s x%d"), *N, Amount) : N;
}

// ---------------------------------------------------------------- DIRECTOR
ASBLootDirector::ASBLootDirector()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ASBLootDirector::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    FRandomStream R(FMath::Rand());           // har match alag loot

    auto PickLevel = [&R]() { const float V = R.FRand(); return V < 0.6f ? 1 : (V < 0.9f ? 2 : 3); };
    auto Spawn = [&](ESBItem Item, int32 Level, int32 Amount, const FVector& At, float Yaw)
    {
        FActorSpawnParameters P;
        P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (ASBLootPickup* L = World->SpawnActor<ASBLootPickup>(ASBLootPickup::StaticClass(), At, FRotator(0.0f, Yaw, 0.0f), P))
        {
            L->Setup(Item, Level, Amount);
            ++Spawned;
        }
    };

    int32 NumHouses = 0;
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        UStaticMeshComponent* C = It->GetStaticMeshComponent();
        if (!C || !C->GetStaticMesh()) { continue; }
        FVector2D Half;
        if (!HouseInterior(C->GetStaticMesh()->GetName(), Half)) { continue; }
        ++NumHouses;
        const FTransform T = It->GetActorTransform();
        {
            FSBHouse H;
            H.T = FTransform(T.GetRotation(), T.GetLocation());           // scale 1 maan kar (naap cm mein)
            H.Half = Half;
            H.Size = FVector2D(Half.X + 77.0f, Half.Y + 77.0f) * 2.0f;
            Houses.Add(H);
        }
        if (R.FRand() < EmptyChance) { continue; }
        const int32 Count = R.RandRange(MinPerHouse, MaxPerHouse);
        for (int32 i = 0; i < Count; ++i)
        {
            // andar koi jagah. Unreal mein ghar ka saamna (darwaza) +Y hai; chulha peeche (-Y) -> wo hissa chhodo
            FVector Local(R.FRandRange(-Half.X, Half.X), R.FRandRange(-Half.Y * 0.4f, Half.Y), 160.0f);
            const FVector Top = T.TransformPosition(Local);
            FHitResult Hit;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(SBLoot), true);
            if (!World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0, 0, 400.0f), ECC_Visibility, Q)) { continue; }
            const FVector At = Hit.ImpactPoint + FVector(0, 0, 1.0f);
            const float Yaw = R.FRandRange(0.0f, 360.0f);

            const float V = R.FRand();
            if (V < 0.30f)      { Spawn(ESBItem::Mac10, 1, 1, At, Yaw); Spawn(ESBItem::Ammo, 1, 30, At + FVector(30, 25, 0), Yaw); }
            else if (V < 0.44f) { Spawn(ESBItem::Ammo, 1, R.RandRange(1, 2) * 30, At, Yaw); }
            else if (V < 0.52f) { Spawn(ESBItem::Helmet, PickLevel(), 1, At, Yaw); }
            else if (V < 0.60f) { Spawn(ESBItem::Vest, PickLevel(), 1, At, Yaw); }
            else if (V < 0.67f) { Spawn(ESBItem::Bag, PickLevel(), 1, At, Yaw); }
            else if (V < 0.84f) { Spawn(ESBItem::Bandage, 1, R.RandRange(2, 5), At, Yaw); }
            else if (V < 0.93f) { Spawn(ESBItem::FirstAid, 1, 1, At, Yaw); }
            else                { Spawn(ESBItem::EnergyDrink, 1, R.RandRange(1, 2), At, Yaw); }
        }
    }
    UE_LOG(LogTemp, Log, TEXT("LootDirector: %d ghar, %d cheezein"), NumHouses, Spawned);
}

const FSBHouse* ASBLootDirector::HouseAt(const FVector& P) const
{
    for (const FSBHouse& H : Houses)
    {
        if (FVector::DistSquared2D(H.Center(), P) < 900.0f * 900.0f && H.Contains(P)) { return &H; }
    }
    return nullptr;
}
