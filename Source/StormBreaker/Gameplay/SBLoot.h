// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBLoot.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

/** Loot ki cheezein. */
UENUM(BlueprintType)
enum class ESBItem : uint8
{
    Mac10,
    Ammo,
    Helmet,
    Vest,
    Bag,
    Bandage,
    FirstAid,
    EnergyDrink,
};

/** Zameen par pada saaman. Paas jaake F dabao to utha lo. */
UCLASS()
class STORMBREAKER_API ASBLootPickup : public AActor
{
    GENERATED_BODY()

public:
    ASBLootPickup();

    /** Kaunsi cheez, kaunsa level (helmet/vest/bag: 1-3), kitni (ammo/meds). */
    void Setup(ESBItem InItem, int32 InLevel, int32 InAmount);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT")
    ESBItem Item = ESBItem::Bandage;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT")
    int32 Level = 1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT")
    int32 Amount = 1;

    /** HUD par: "MAC-10", "Helmet (Lv.2)", "Bandage x3" */
    FString DisplayName() const;

    static FString ItemName(ESBItem Item, int32 Level);

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT")
    TObjectPtr<UStaticMeshComponent> Mesh = nullptr;

    /** Andhere ghar mein dikhe: halki roshni (sirf paas se). */
    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT")
    TObjectPtr<UPointLightComponent> Glow = nullptr;
};

/** Ek mitti ka ghar: andar ka naap aur darwaza (bots ke raste ke liye). Unreal mein saamna +Y. */
struct FSBHouse
{
    FTransform T;
    FVector2D Size = FVector2D::ZeroVector;     // poora naap (cm)
    FVector2D Half = FVector2D::ZeroVector;     // andar chalne layak aadha naap
    float DoorX() const { return -0.14f * Size.X; }
    FVector Outside() const { return T.TransformPosition(FVector(DoorX(), Size.Y * 0.5f + 380.0f, 0.0f)); }
    FVector Inside() const { return T.TransformPosition(FVector(DoorX(), Size.Y * 0.5f - 140.0f, 0.0f)); }
    FVector Center() const { return T.GetLocation(); }
    bool Contains(const FVector& P) const
    {
        const FVector L = T.InverseTransformPosition(P);
        return FMath::Abs(L.X) < Size.X * 0.5f && FMath::Abs(L.Y) < Size.Y * 0.5f && L.Z > -150.0f && L.Z < 450.0f;
    }
};

/**
 * Match shuru hote hi gaon ke gharon (SM_Mud_House_*) ke andar thoda-thoda loot rakh deta hai.
 * SBGameModeBase ise khud spawn karta hai.
 */
UCLASS()
class STORMBREAKER_API ASBLootDirector : public AActor
{
    GENERATED_BODY()

public:
    ASBLootDirector();
    virtual void BeginPlay() override;

    /** Har ghar mein kitni cheezein (kam se kam / zyada se zyada). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Loot")
    int32 MinPerHouse = 1;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Loot")
    int32 MaxPerHouse = 3;

    /** Kitne pratishat ghar khaali (kuch nahi). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Loot")
    float EmptyChance = 0.2f;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT|Loot")
    int32 Spawned = 0;

    /** Saare ghar (khaali bhi). */
    TArray<FSBHouse> Houses;
    const FSBHouse* HouseAt(const FVector& P) const;
};
