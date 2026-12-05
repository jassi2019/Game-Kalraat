// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBAnimalDirector.h"

#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

ASBAnimalDirector::ASBAnimalDirector()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.0f;
}

void ASBAnimalDirector::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<ASkeletalMeshActor> It(GetWorld()); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Animal"))) { continue; }
        FSBAnimal A;
        A.Actor = *It;
        A.Home = It->GetActorLocation();
        A.Heading = It->GetActorRotation().Yaw;
        for (const FName& Tag : It->Tags)
        {
            FString Key, Value;
            if (!Tag.ToString().Split(TEXT("="), &Key, &Value))
            {
                if (Tag == TEXT("Bird")) { A.bBird = true; }
                if (Tag == TEXT("Stay")) { A.bStays = true; }
                continue;
            }
            if (Key == TEXT("Walk")) { A.Walk = LoadObject<UAnimSequence>(nullptr, *Value); }
            else if (Key == TEXT("Run")) { A.Run = LoadObject<UAnimSequence>(nullptr, *Value); }
            else if (Key == TEXT("Idle")) { A.Idle = LoadObject<UAnimSequence>(nullptr, *Value); }
            else if (Key == TEXT("Yaw")) { A.YawOffset = FCString::Atof(*Value); }
            else if (Key == TEXT("Speed"))
            {
                FString W, R;
                if (Value.Split(TEXT(","), &W, &R)) { A.WalkSpeed = FCString::Atof(*W); A.RunSpeed = FCString::Atof(*R); }
            }
        }
        A.Heading = It->GetActorRotation().Yaw - A.YawOffset;
        A.Timer = FMath::FRandRange(1.0f, 8.0f);
        if (USkeletalMeshComponent* C = It->GetSkeletalMeshComponent())
        {
            C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // gaadi/khiladi atke nahi
        }
        Animals.Add(A);
    }
    UE_LOG(LogTemp, Log, TEXT("AnimalDirector: %d janwar"), Animals.Num());
}

void ASBAnimalDirector::Play(FSBAnimal& A, UAnimSequence* Anim)
{
    if (!Anim || Anim == A.Current || !A.Actor) { return; }
    A.Current = Anim;
    if (USkeletalMeshComponent* C = A.Actor->GetSkeletalMeshComponent())
    {
        C->PlayAnimation(Anim, true);
        C->SetPlayRate(FMath::FRandRange(0.9f, 1.1f));
    }
}

bool ASBAnimalDirector::Ground(const FVector& At, float& OutZ) const
{
    FHitResult Hit;
    FCollisionQueryParams P(SCENE_QUERY_STAT(SBAnimalGround), false);
    if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0)) { P.AddIgnoredActor(Pawn); }
    if (GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 400), At - FVector(0, 0, 3000), ECC_Visibility, P))
    {
        OutZ = Hit.ImpactPoint.Z;
        return true;
    }
    return false;
}

FVector ASBAnimalDirector::PickTarget(const FSBAnimal& A) const
{
    for (int32 Try = 0; Try < 6; ++Try)
    {
        const FVector2D R = FVector2D(FMath::VRand()).GetSafeNormal() * FMath::FRandRange(WanderRadius * 0.3f, WanderRadius);
        FVector T = A.Home + FVector(R.X, R.Y, 0.0f);
        float Z;
        if (Ground(T, Z) && Z > SeaLevelZ + 60.0f) { T.Z = Z; return T; }
    }
    return A.Home;
}

void ASBAnimalDirector::Tick(float Dt)
{
    Super::Tick(Dt);
    const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Player) { return; }
    const FVector P = Player->GetActorLocation();
    const float Active2 = ActiveRadius * ActiveRadius;

    for (FSBAnimal& A : Animals)
    {
        if (!A.Actor || A.bStays) { continue; }
        FVector Loc = A.Actor->GetActorLocation();
        const float D2 = FVector::DistSquared2D(Loc, P);
        if (D2 > Active2) { continue; }                     // door: so jao (koi kharcha nahi)
        const float Dist = FMath::Sqrt(D2);

        // --- dar: khiladi paas
        if (A.State != 2 && A.State != 3)
        {
            if (A.bBird && Dist < BirdFleeRadius && A.Run)
            {
                A.State = 3; A.Timer = FMath::FRandRange(4.0f, 6.0f); A.Lift = 0.0f;
                const FVector Away = (Loc - P).GetSafeNormal2D();
                A.Heading = FMath::RadiansToDegrees(FMath::Atan2(Away.Y, Away.X)) + FMath::FRandRange(-30.0f, 30.0f);
                Play(A, A.Run);
            }
            else if (!A.bBird && Dist < FleeRadius && A.Run)
            {
                A.State = 2; A.Timer = FMath::FRandRange(3.0f, 5.0f);
                const FVector Away = (Loc - P).GetSafeNormal2D();
                A.Heading = FMath::RadiansToDegrees(FMath::Atan2(Away.Y, Away.X)) + FMath::FRandRange(-25.0f, 25.0f);
                Play(A, A.Run);
            }
        }

        A.Timer -= Dt;
        float Speed = 0.0f;
        switch (A.State)
        {
        case 0:   // idle
            Play(A, A.Idle);
            if (A.Timer <= 0.0f && A.Walk)
            {
                A.Target = PickTarget(A);
                A.State = 1; A.Timer = 25.0f;
            }
            break;
        case 1:   // ghar ke paas chalna
        {
            const FVector To = A.Target - Loc;
            if (To.Size2D() < 60.0f || A.Timer <= 0.0f)
            {
                A.State = 0; A.Timer = FMath::FRandRange(4.0f, 12.0f);
                break;
            }
            const float Want = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
            A.Heading = FMath::FixedTurn(A.Heading, Want, 90.0f * Dt);
            Speed = A.WalkSpeed;
            Play(A, A.Walk);
            break;
        }
        case 2:   // bhaagna
            Speed = A.RunSpeed;
            if (A.Timer <= 0.0f)
            {
                A.Home = Loc;                                // naya ghar wahin
                A.State = 0; A.Timer = FMath::FRandRange(3.0f, 8.0f);
            }
            break;
        case 3:   // kauwa: udo, door jaa kar baitho
        {
            Speed = A.RunSpeed;
            const float Total = 5.0f;
            A.Lift = 900.0f * FMath::Sin(PI * FMath::Clamp(1.0f - A.Timer / Total, 0.0f, 1.0f));
            if (A.Timer <= 0.0f)
            {
                A.Lift = 0.0f; A.Home = Loc;
                A.State = 0; A.Timer = FMath::FRandRange(5.0f, 15.0f);
            }
            break;
        }
        default: break;
        }

        if (Speed > 0.0f)
        {
            const float R = FMath::DegreesToRadians(A.Heading);
            FVector Next = Loc + FVector(FMath::Cos(R), FMath::Sin(R), 0.0f) * Speed * Dt;
            float Z;
            if (Ground(Next, Z))
            {
                if (Z < SeaLevelZ + 40.0f && A.State != 3)
                {
                    A.Heading += 150.0f;                       // paani: palat jao
                    continue;
                }
                Next.Z = Z + A.Lift;
            }
            A.Actor->SetActorLocationAndRotation(Next, FRotator(0.0f, A.Heading + A.YawOffset, 0.0f));
        }
    }
}
