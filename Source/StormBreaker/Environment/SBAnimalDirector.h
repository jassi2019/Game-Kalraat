// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBAnimalDirector.generated.h"

class ASkeletalMeshActor;
class UAnimSequence;

/** Ek janwar ki halat. */
USTRUCT()
struct FSBAnimal
{
    GENERATED_BODY()

    UPROPERTY() TObjectPtr<ASkeletalMeshActor> Actor = nullptr;
    UPROPERTY() TObjectPtr<UAnimSequence> Idle = nullptr;
    UPROPERTY() TObjectPtr<UAnimSequence> Walk = nullptr;
    UPROPERTY() TObjectPtr<UAnimSequence> Run = nullptr;
    UPROPERTY() TObjectPtr<UAnimSequence> Current = nullptr;

    FVector Home = FVector::ZeroVector;
    FVector Target = FVector::ZeroVector;
    float WalkSpeed = 110.0f;
    float RunSpeed = 520.0f;
    float YawOffset = 0.0f;
    float Timer = 0.0f;
    float GroundTimer = 0.0f;
    float Heading = 0.0f;
    float Lift = 0.0f;             // kauwa: zameen se oonchai
    uint8 State = 0;               // 0 idle, 1 walk, 2 flee, 3 fly
    bool bBird = false;
    bool bStays = false;           // magarmachh jaisa: hilta nahi
};

/**
 * Janwaron ko zinda karta hai (bina AI ke, sasta):
 *  - "Animal" tag wale SkeletalMeshActors: idle -> ghar ke paas kahin chalo -> ruko ...
 *  - khiladi paas aaye to bhaago (Run anim); kauwe ud kar door baith jaate hain
 *  - sirf khiladi ke ActiveRadius ke andar wale janwar chalte hain (lag kam)
 * Tags (Tools/ue_tag_animals.py lagata hai): "Walk=/Game/..", "Run=/Game/..", "Idle=/Game/..",
 *   "Speed=110,520", "Yaw=-90", "Bird", "Stay"
 * SBGameModeBase match shuru hote hi ise khud spawn karta hai.
 */
UCLASS()
class STORMBREAKER_API ASBAnimalDirector : public AActor
{
    GENERATED_BODY()

public:
    ASBAnimalDirector();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Animals")
    float ActiveRadius = 15000.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Animals")
    float WanderRadius = 1500.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Animals")
    float FleeRadius = 1100.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Animals")
    float BirdFleeRadius = 900.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Animals")
    float SeaLevelZ = -400.0f;

private:
    void Play(FSBAnimal& A, UAnimSequence* Anim);
    bool Ground(const FVector& At, float& OutZ) const;
    FVector PickTarget(const FSBAnimal& A) const;

    UPROPERTY()
    TArray<FSBAnimal> Animals;
};
