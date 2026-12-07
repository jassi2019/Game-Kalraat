// Copyright StormBreaker Games. All Rights Reserved.

#include "Gameplay/SBBots.h"

#include "Gameplay/SBLoot.h"
#include "Gameplay/SBShipDrop.h"
#include "Environment/SBRideable.h"
#include "UI/FrontEnd/SBProfileSave.h"

#include "AIController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "NavigationInvokerComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"

// ============================================================================ BOT
ASBBotCharacter::ASBBotCharacter()
{
    AIControllerClass = AAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    NavInvoker = CreateDefaultSubobject<UNavigationInvokerComponent>(TEXT("NavInvoker"));
    NavInvoker->SetGenerationRadii(4500.0f, 6500.0f);
}

void ASBBotCharacter::StopNav()
{
    if (AAIController* AI = Cast<AAIController>(GetController()))
    {
        if (AI->GetMoveStatus() != EPathFollowingStatus::Idle) { AI->StopMovement(); }
    }
    NavGoal = FVector(1e9f);
}

void ASBBotCharacter::BeginPlay()
{
    Super::BeginPlay();
    // alag-alag kapde
    const int32 N = USBProfileSave::NumOutfits();
    if (N > 0)
    {
        if (USkeletalMesh* M = Cast<USkeletalMesh>(USBProfileSave::OutfitMesh(FMath::RandRange(0, N - 1)).TryLoad()))
        {
            GetMesh()->SetSkeletalMeshAsset(M);
        }
    }
    // camera ki zaroorat nahi (sasta)
    if (USpringArmComponent* Arm = FindComponentByClass<USpringArmComponent>())
    {
        Arm->bDoCollisionTest = false;
        Arm->SetComponentTickEnabled(false);
    }
    if (UCameraComponent* Cam = FindComponentByClass<UCameraComponent>()) { Cam->Deactivate(); }
    StuckPos = GetActorLocation();
    NextSense = GetWorld()->GetTimeSeconds() + FMath::FRand() * 0.3;
}

float ASBBotCharacter::ReactTime() const
{
    return FMath::Lerp(0.8f, 0.22f, Skill) + FMath::FRand() * 0.15f;
}

ASBLootDirector* ASBBotCharacter::Loot() const
{
    if (!LootDir)
    {
        for (TActorIterator<ASBLootDirector> It(GetWorld()); It; ++It) { LootDir = *It; break; }
    }
    return LootDir;
}

void ASBBotCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsDead() || !GetController()) { return; }
    const double Now = GetWorld()->GetTimeSeconds();
    bMovedThisTick = false;

    if (bWarmup)
    {
        // island par timepass: kisi random jagah chalo, kabhi koodo, kabhi ruko
        if (!bHasRoam || Now > RoamGiveUp || FVector::Dist2D(GetActorLocation(), RoamGoal) < 200.0f)
        {
            const float A = FMath::FRandRange(0.0f, 2.0f * PI);
            const float R = WarmupRadius * FMath::Sqrt(FMath::FRand());
            RoamGoal = WarmupCenter + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.0f);
            bHasRoam = true;
            RoamGiveUp = Now + 8.0;
            RoamPauseUntil = Now + (FMath::FRand() < 0.35f ? FMath::FRandRange(1.0, 3.5) : 0.0);
        }
        if (Now >= RoamPauseUntil)
        {
            GetCharacterMovement()->bOrientRotationToMovement = true;
            Steer((RoamGoal - GetActorLocation()).GetSafeNormal2D(), FMath::FRand() < 0.5f, Now);
            if (FMath::FRand() < DeltaSeconds * 0.25f) { Jump(); }
        }
        return;
    }

    if (Now >= NextSense)
    {
        NextSense = Now + 0.15 + FMath::FRand() * 0.1;
        Sense(Now);
    }
    ASBWalkerCharacter* T = Target.Get();
    if (T && T->IsDead()) { Target = nullptr; T = nullptr; BurstLeft = 0; }

    if (T)
    {
        HealUntil = -1.0;
        Fight(DeltaSeconds, Now);
    }
    else
    {
        TrackTime = 0.0f;
        GetCharacterMovement()->bOrientRotationToMovement = true;
        if (bHasMac10 && Mag < MagSize / 2 && Ammo > 0 && !IsReloading()) { StartReload(); }

        const bool bNeedHeal = (Health < 75.0f && FirstAids + Bandages > 0) || (Boost < 40.0f && Drinks > 0 && Health < 95.0f);
        if (HealUntil > 0.0)
        {
            if (Now >= HealUntil) { UseMed(); HealUntil = -1.0; }        // khade hokar dawai
        }
        else if (bNeedHeal && Now - LastAttackedTime > 3.0)
        {
            HealUntil = Now + 2.5;
        }
        else if (NoiseUntil > Now)
        {
            MoveTo(NoisePos, true, Now);                                 // awaaz ki taraf
            if (FVector::Dist2D(GetActorLocation(), NoisePos) < 400.0f) { NoiseUntil = -1.0; }
        }
        else if (!UpdateLoot(Now))
        {
            Roam(Now);
        }
    }

    // atak gaya? kood kar/ghoom kar nikalo
    if (Now >= NextStuckCheck)
    {
        NextStuckCheck = Now + 1.2;
        if (bMovedThisTick && FVector::Dist2D(StuckPos, GetActorLocation()) < 60.0f)
        {
            ++StuckCount;
            Jump();
            DetourDir = GetActorForwardVector().RotateAngleAxis(FMath::RandBool() ? 110.0f : -110.0f, FVector::UpVector);
            DetourDir.Z = 0.0f;
            DetourUntil = Now + 0.9;
        }
        else if (FVector::Dist2D(StuckPos, GetActorLocation()) > 150.0f)
        {
            StuckCount = 0;
        }
        StuckPos = GetActorLocation();
        if (StuckCount >= 4)                                             // yahan nahi pahunch sakte: kuch aur karo
        {
            if (LootTarget.IsValid()) { IgnoreLoot.Add(LootTarget); }
            LootTarget = nullptr;
            bHasRoam = false;
            NoiseUntil = -1.0;
            Path.Reset();
            PathGoal = FVector(1e9f);
            StuckCount = 0;
        }
    }
}

// ---------------------------------------------------------------- dekhna
bool ASBBotCharacter::HasLOS(const ASBWalkerCharacter* Other) const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBBotLOS), false, this);
    Q.AddIgnoredActor(Other);
    if (Other->GetRiding()) { Q.AddIgnoredActor(Other->GetRiding()); }
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation() + FVector(0, 0, 60.0f), Other->GetActorLocation() + FVector(0, 0, 40.0f), ECC_Visibility, Q);
}

void ASBBotCharacter::Sense(double Now)
{
    const FVector L = GetActorLocation();
    const FVector Fwd = GetActorForwardVector();
    ASBWalkerCharacter* Best = nullptr;
    float BestScore = 1e9f;
    bool bBestAttacker = false;
    for (TActorIterator<ASBWalkerCharacter> It(GetWorld()); It; ++It)
    {
        ASBWalkerCharacter* W = *It;
        if (W == this || W->IsDead()) { continue; }
        const FVector To = W->GetActorLocation() - L;
        const float D = To.Size();
        if (D > SightRange || D < 1.0f) { continue; }
        const bool bAttacker = LastAttacker.Get() == W && Now - LastAttackedTime < 4.0;
        // saamne ~70 degree, ya bahut paas, ya jisne abhi maara
        const bool bAware = W == Target.Get() || bAttacker || D < 1500.0f || FVector::DotProduct(Fwd, To / D) > 0.35f;
        if (!bAware || !HasLOS(W)) { continue; }
        const float Score = D * (W == Target.Get() ? 0.7f : 1.0f) * (bAttacker ? 0.5f : 1.0f);
        if (Score < BestScore) { BestScore = Score; Best = W; bBestAttacker = bAttacker; }
    }
    if (Best)
    {
        if (Best != Target.Get())
        {
            Target = Best;
            ReactUntil = Now + ReactTime() * (bBestAttacker ? 0.6f : 1.0f);
            TrackTime = 0.0f;
            BurstLeft = 0;
        }
        bTargetVisible = true;
        LastSeenPos = Best->GetActorLocation();
        LastSeenTime = Now;
    }
    else
    {
        bTargetVisible = false;
        if (Target.IsValid() && Now - LastSeenTime > 6.0) { Target = nullptr; }   // kho gaya
    }
}

void ASBBotCharacter::OnNoise(ASBWalkerCharacter* Shooter, const FVector& At)
{
    if (bWarmup) { return; }
    if (Shooter == this || IsDead() || (Target.IsValid() && bTargetVisible)) { return; }
    NoisePos = At;
    NoiseUntil = GetWorld()->GetTimeSeconds() + 8.0;
}

void ASBBotCharacter::OnDamaged(ASBWalkerCharacter* From)
{
    if (!From || From == this) { return; }
    const double Now = GetWorld()->GetTimeSeconds();
    HealUntil = -1.0;
    if (!Target.IsValid() || !bTargetVisible)
    {
        Target = From;                                                   // palat kar jawab
        LastSeenPos = From->GetActorLocation();
        LastSeenTime = Now;
        ReactUntil = Now + ReactTime() * 0.6f;
        TrackTime = 0.0f;
    }
}

// ---------------------------------------------------------------- ladna
void ASBBotCharacter::Face(const FVector& Point, float Dt)
{
    const float Want = (Point - GetActorLocation()).Rotation().Yaw;
    const float New = FMath::FixedTurn(GetActorRotation().Yaw, Want, FMath::Lerp(300.0f, 720.0f, Skill) * Dt);
    SetActorRotation(FRotator(0.0f, New, 0.0f));
}

void ASBBotCharacter::Fight(float Dt, double Now)
{
    ASBWalkerCharacter* T = Target.Get();
    const FVector L = GetActorLocation();
    const FVector TL = T->GetActorLocation();
    const float D = FVector::Dist(L, TL);
    UCharacterMovementComponent* Mv = GetCharacterMovement();

    // bina bandook: dushman bhi khaali haath ho to mukke se lado, warna bhaago aur loot dhoondho
    if (!bHasMac10 && !T->bHasMac10 && bTargetVisible && D < 1800.0f && Health > 30.0f)
    {
        Mv->bOrientRotationToMovement = false;
        Face(TL, Dt);
        if (D > 150.0f) { Steer((TL - L).GetSafeNormal2D(), true, Now); }
        else if (Now >= ReactUntil && FMath::FRand() < Dt * (2.0f + 2.0f * Skill)) { Punch(); }
        return;
    }
    if (!bHasMac10 || Mag + Ammo <= 0)
    {
        Mv->bOrientRotationToMovement = true;
        if (T->bHasMac10 && D < 3500.0f && bTargetVisible) { Steer((L - TL).GetSafeNormal2D(), true, Now); }
        else
        {
            Target = nullptr;
            if (!UpdateLoot(Now)) { Roam(Now); }
        }
        return;
    }
    if (Mag == 0 && !IsReloading()) { StartReload(); }

    Mv->bOrientRotationToMovement = false;
    Face(bTargetVisible ? TL : LastSeenPos, Dt);
    TrackTime = bTargetVisible ? TrackTime + Dt : FMath::Max(0.0f, TrackTime - 2.0f * Dt);

    if (!bTargetVisible)
    {
        // aakhri dekhi jagah tak (health kam ho to dheere)
        if (FVector::Dist2D(L, LastSeenPos) > 200.0f) { MoveTo(LastSeenPos, Health > 50.0f, Now); }
        return;
    }

    // chalna: strafe (left-right), door ho to paas, bahut paas ho to peeche
    const FVector ToT = (TL - L).GetSafeNormal2D();
    const FVector Right = FVector::CrossProduct(FVector::UpVector, ToT);
    if (Now >= StrafeUntil)
    {
        StrafeSign = FMath::RandBool() ? 1.0f : -1.0f;
        StrafeUntil = Now + FMath::FRandRange(0.45f, 1.3f);
        if (FMath::FRand() < 0.15f * Skill && !IsReloading()) { Jump(); }
    }
    FVector Move;
    bool bRun = false;
    if (IsReloading() || (Health < 35.0f && D < 2500.0f)) { Move = -ToT * 0.8f + Right * StrafeSign * 0.6f; bRun = true; }
    else if (D > 3200.0f)                                     { Move = ToT + Right * StrafeSign * 0.35f; bRun = true; }
    else if (D < 600.0f)                                      { Move = -ToT * 0.7f + Right * StrafeSign; }
    else                                                      { Move = Right * StrafeSign + ToT * (D > 1800.0f ? 0.3f : 0.0f); }
    Steer(Move.GetSafeNormal(), bRun, Now);

    // goli: reaction ke baad, nishane par munh ho tab, burst mein
    if (Now < ReactUntil || IsReloading() || D > 5500.0f) { return; }
    const float YawErr = FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, (TL - L).Rotation().Yaw));
    if (YawErr > 12.0f) { return; }
    if (BurstLeft <= 0)
    {
        if (Now < BurstPauseUntil) { return; }
        BurstLeft = D < 1500.0f ? FMath::RandRange(8, 14) : FMath::RandRange(4, 8);
        bAimHead = FMath::FRand() < FMath::Lerp(0.05f, 0.3f, Skill);
    }
    if (!CanFire()) { return; }
    // nishana: pehle bikhra, jitni der dekhe utna pakka (insaan jaisa "settle")
    const float Settle = FMath::Clamp(TrackTime / FMath::Lerp(2.2f, 0.9f, Skill), 0.0f, 1.0f);
    float Err = FMath::Lerp(FMath::Lerp(7.0f, 3.0f, Skill), FMath::Lerp(2.6f, 0.7f, Skill), Settle);
    if (T->GetVelocity().Size2D() > 150.0f) { Err += 0.7f; }
    if (GetVelocity().Size2D() > 150.0f) { Err += 0.5f; }
    const FVector AimP = TL + FVector(0, 0, bAimHead ? 72.0f : 20.0f) - T->GetVelocity() * 0.06f;
    const FVector Start = L + FVector(0, 0, 55.0f);
    FireShot(Start, FMath::VRandCone((AimP - Start).GetSafeNormal(), FMath::DegreesToRadians(Err)));
    if (--BurstLeft <= 0) { BurstPauseUntil = Now + FMath::FRandRange(0.2f, 0.5f); }
}

// ---------------------------------------------------------------- loot / ghoomna
bool ASBBotCharacter::UpdateLoot(double Now)
{
    ASBLootPickup* Pick = LootTarget.Get();
    if (!Pick || Now >= NextLootPick)
    {
        NextLootPick = Now + 1.5;
        auto Want = [this](const ASBLootPickup* P) -> float
        {
            switch (P->Item)
            {
            case ESBItem::Mac10:       return bHasMac10 ? 0.0f : 100.0f;
            case ESBItem::Ammo:        return Ammo >= AmmoCap() ? 0.0f : (bHasMac10 ? (Ammo < 60 ? 70.0f : 30.0f) : 20.0f);
            case ESBItem::Helmet:      return P->Level > HelmetLv ? 35.0f + 10.0f * P->Level : 0.0f;
            case ESBItem::Vest:        return P->Level > VestLv ? 35.0f + 10.0f * P->Level : 0.0f;
            case ESBItem::Bag:         return P->Level > BagLv ? 25.0f + 8.0f * P->Level : 0.0f;
            case ESBItem::Bandage:     return Bandages < FMath::Min(MedCap(), 8) ? 18.0f : 0.0f;
            case ESBItem::FirstAid:    return FirstAids < FMath::Min(MedCap(), 4) ? 30.0f : 0.0f;
            case ESBItem::EnergyDrink: return Drinks < 3 ? 15.0f : 0.0f;
            }
            return 0.0f;
        };
        const float Radius = bHasMac10 ? 5000.0f : 10000.0f;
        const FVector L = GetActorLocation();
        ASBLootPickup* Best = nullptr;
        float BestScore = 0.0f;
        for (TActorIterator<ASBLootPickup> It(GetWorld()); It; ++It)
        {
            const float D = FVector::Dist(It->GetActorLocation(), L);
            if (D > Radius || IgnoreLoot.Contains(TWeakObjectPtr<ASBLootPickup>(*It))) { continue; }
            const float W = Want(*It);
            if (W <= 0.0f) { continue; }
            const float Score = W * 100.0f - D + 20000.0f;
            if (Score > BestScore) { BestScore = Score; Best = *It; }
        }
        LootTarget = Best;
        Pick = Best;
    }
    if (!Pick) { return false; }

    const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector P = Pick->GetActorLocation();
    if (FVector::Dist2D(P, Feet) < 120.0f && FMath::Abs(P.Z - Feet.Z) >= 150.0f)
    {
        IgnoreLoot.Add(Pick);                                            // upar/neeche: pahunch nahi
        LootTarget = nullptr;
        return false;
    }
    if (FVector::Dist2D(P, Feet) < 120.0f && FMath::Abs(P.Z - Feet.Z) < 150.0f)
    {
        if (!PickUp(Pick)) { IgnoreLoot.Add(Pick); }
        LootTarget = nullptr;
        NextLootPick = Now;                                              // agla turant
        return true;
    }
    MoveTo(P, FVector::Dist2D(P, Feet) > 400.0f, Now);            // BGMI jaisa: daud kar loot
    return true;
}

void ASBBotCharacter::Roam(double Now)
{
    if (Now < RoamPauseUntil) { return; }                                // thoda ruk kar
    const FVector L = GetActorLocation();
    if (!bHasRoam || Now > RoamGiveUp)
    {
        bHasRoam = false;
        if (ASBLootDirector* LD = Loot())
        {
            const TArray<FSBHouse>& Hs = LD->Houses;
            if (Hs.Num() > 0)
            {
                FVector Center = FVector::ZeroVector;
                for (const FSBHouse& H : Hs) { Center += H.Center(); }
                Center /= Hs.Num();
                float BestScore = 1e12f;
                for (int32 i = 0; i < 8; ++i)
                {
                    const FSBHouse& H = Hs[FMath::RandRange(0, Hs.Num() - 1)];
                    const float D = FVector::Dist2D(H.Center(), L);
                    if (D < 1500.0f) { continue; }
                    const float Score = D * 0.6f + FVector::Dist2D(H.Center(), Center) * 0.4f;   // beech ki taraf jhukaav
                    if (Score < BestScore) { BestScore = Score; RoamGoal = H.Inside(); bHasRoam = true; }
                }
            }
        }
        if (!bHasRoam)
        {
            RoamGoal = L + FVector(FMath::FRandRange(-4000.0f, 4000.0f), FMath::FRandRange(-4000.0f, 4000.0f), 0.0f);
            bHasRoam = true;
        }
        RoamGiveUp = Now + 60.0;
    }
    if (FVector::Dist2D(L, RoamGoal) < 250.0f)
    {
        bHasRoam = false;
        RoamPauseUntil = Now + FMath::FRandRange(2.0f, 6.0f);
        return;
    }
    MoveTo(RoamGoal, FVector::Dist2D(L, RoamGoal) > 500.0f, Now);
}

// ---------------------------------------------------------------- chalna
void ASBBotCharacter::MoveTo(const FVector& Goal, bool bRun, double Now)
{
    // 1) asli rasta (NavMesh): gate, darwaza, deewar sab ke aas-paas se
    AAIController* AI = Cast<AAIController>(GetController());
    if (AI && Now >= NavFailUntil && Now >= DetourUntil)
    {
        GetCharacterMovement()->MaxWalkSpeed = bRun ? RunSpeed : WalkSpeed;
        bMovedThisTick = true;
        const bool bIdle = AI->GetMoveStatus() == EPathFollowingStatus::Idle;
        if (FVector::DistSquared2D(Goal, NavGoal) > FMath::Square(100.0f) || Now >= NextRepath || bIdle)
        {
            if (bIdle && FVector::DistSquared2D(Goal, NavGoal) <= FMath::Square(100.0f) && FVector::Dist2D(GetActorLocation(), Goal) < 90.0f)
            {
                return;                                                  // pahunch gaye
            }
            NavGoal = Goal;
            NextRepath = Now + 2.5;
            const EPathFollowingRequestResult::Type R = AI->MoveToLocation(Goal, 50.0f, false, true, true, true, nullptr, true);
            if (R == EPathFollowingRequestResult::Failed)
            {
                NavFailUntil = Now + 2.0;                                // naksha abhi nahi: purana tarika
                NavGoal = FVector(1e9f);
            }
            else
            {
                return;
            }
        }
        else
        {
            return;
        }
    }
    // 2) backup: ghar ke darwaze wale points + seedha chalna
    if (Path.Num() == 0 || FVector::DistSquared2D(Goal, PathGoal) > FMath::Square(150.0f))
    {
        // ghar ke andar/bahar: darwaze se hote hue
        Path.Reset();
        PathIndex = 0;
        PathGoal = Goal;
        if (ASBLootDirector* LD = Loot())
        {
            const FSBHouse* Mine = LD->HouseAt(GetActorLocation());
            const FSBHouse* Theirs = LD->HouseAt(Goal);
            if (Mine && Mine != Theirs) { Path.Add(Mine->Inside()); Path.Add(Mine->Outside()); }
            if (Theirs && Theirs != Mine) { Path.Add(Theirs->Outside()); Path.Add(Theirs->Inside()); }
        }
        Path.Add(Goal);
    }
    const FVector L = GetActorLocation();
    while (PathIndex < Path.Num() - 1 && FVector::Dist2D(L, Path[PathIndex]) < 110.0f) { ++PathIndex; }
    const FVector Wp = Path[PathIndex];
    if (PathIndex == Path.Num() - 1 && FVector::Dist2D(L, Wp) < 40.0f) { return; }
    Steer((Wp - L).GetSafeNormal2D(), bRun, Now);
}

bool ASBBotCharacter::Blocked(const FVector& Dir) const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBBotAvoid), false, this);
    const FVector L = GetActorLocation();
    for (const float Z : { -35.0f, 15.0f })                          // ghutna + kamar (chhat ka kinara na pakde)
    {
        if (GetWorld()->LineTraceTestByChannel(L + FVector(0, 0, Z), L + FVector(0, 0, Z) + Dir * 120.0f, ECC_Visibility, Q)) { return true; }
    }
    return false;
}

bool ASBBotCharacter::WaterAhead(const FVector& Dir) const
{
    const FVector P = GetActorLocation() + Dir * 300.0f;
    FHitResult H;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBBotWater), false, this);
    if (!GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 200.0f), FVector(P.X, P.Y, SeaLevelZ - 50.0f), ECC_Visibility, Q)) { return true; }
    return H.ImpactPoint.Z < SeaLevelZ + 30.0f;
}

void ASBBotCharacter::Steer(FVector Dir, bool bRun, double Now)
{
    bMovedThisTick = true;
    StopNav();                                                           // haath se chala rahe hain
    Dir.Z = 0.0f;
    Dir = Dir.GetSafeNormal();
    if (Dir.IsNearlyZero()) { return; }
    if (Now < DetourUntil)
    {
        Dir = DetourDir;
    }
    else if (!bSwimming && (Blocked(Dir) || WaterAhead(Dir)))
    {
        bool bFound = false;
        for (const float A : { 35.0f, 70.0f, 105.0f, 140.0f })
        {
            for (int32 S = 0; S < 2 && !bFound; ++S)
            {
                const float Sign = S == 0 ? AvoidSide : -AvoidSide;
                const FVector D2 = Dir.RotateAngleAxis(A * Sign, FVector::UpVector);
                if (!Blocked(D2) && !WaterAhead(D2)) { Dir = D2; AvoidSide = Sign; bFound = true; }
            }
            if (bFound) { break; }
        }
        if (!bFound) { Dir = -Dir; }
    }
    GetCharacterMovement()->MaxWalkSpeed = bRun ? RunSpeed : WalkSpeed;
    AddMovementInput(Dir, 1.0f);
}

// ============================================================================ MATCH DIRECTOR
namespace
{
    TWeakObjectPtr<ASBMatchDirector> GDirector;

    ASBWalkerCharacter* PlayerWalker(const UWorld* World)
    {
        APawn* P = UGameplayStatics::GetPlayerPawn(World, 0);
        if (ASBWalkerCharacter* W = Cast<ASBWalkerCharacter>(P)) { return W; }
        if (ASBRideable* V = Cast<ASBRideable>(P)) { return V->GetRider(); }
        return nullptr;
    }
}

ASBMatchDirector::ASBMatchDirector()
{
    PrimaryActorTick.bCanEverTick = true;
}

ASBMatchDirector* ASBMatchDirector::Get(const UWorld* World)
{
    if (!World) { return nullptr; }
    if (ASBMatchDirector* D = GDirector.Get())
    {
        if (D->GetWorld() == World) { return D; }
    }
    for (TActorIterator<ASBMatchDirector> It(const_cast<UWorld*>(World)); It; ++It)
    {
        GDirector = *It;
        return *It;
    }
    return nullptr;
}

void ASBMatchDirector::BeginPlay()
{
    Super::BeginPlay();
    GDirector = this;
    FParse::Value(FCommandLine::Get(), TEXT("Bots="), BotCount);
    FParse::Value(FCommandLine::Get(), TEXT("BotSkill="), BotSkill);
    BotCount = FMath::Clamp(BotCount, 0, 60);
    BotSkill = FMath::Clamp(BotSkill, 0.0f, 1.0f);
    Total = 1;
}

void ASBMatchDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Age += DeltaSeconds;
    const double Now = GetWorld()->GetTimeSeconds();

    // waiting island par kuch "khiladi" ghoomte dikhein; ship chalte hi gayab
    {
        ASBShipDrop* Ship = nullptr;
        for (TActorIterator<ASBShipDrop> It(GetWorld()); It; ++It) { Ship = *It; break; }
        if (Ship && Ship->GetPhase() == 0 && !bWarmupSpawned && PlayerWalker(GetWorld()) && Age > 1.0f) { SpawnWarmupBots(); }
        if (bWarmupSpawned && (!Ship || Ship->GetPhase() >= 1) && WarmupBots.Num()) { ClearWarmupBots(); }
    }

    // gaadiyan: ship chalte hi kinare par; aur jab khiladi tair kar bahar aaye to uske paas ek pakki
    {
        ASBShipDrop* Ship = nullptr;
        for (TActorIterator<ASBShipDrop> It(GetWorld()); It; ++It) { Ship = *It; break; }
        if (!bCoastVehicles && (!Ship || Ship->GetPhase() >= 1)) { SpawnCoastVehicles(); }
        if (ASBWalkerCharacter* Me = PlayerWalker(GetWorld()))
        {
            const float Feet = Me->GetActorLocation().Z - Me->GetSimpleCollisionHalfHeight();
            if (bPlayerWasSwimming && !Me->bSwimming && Feet > -400.0f + 15.0f && !bGaveShoreVehicle && !Me->IsDead())
            {
                bGaveShoreVehicle = true;
                bool bNear = false;
                for (TActorIterator<ASBRideable> It(GetWorld()); It; ++It) { if (FVector::Dist2D(It->GetActorLocation(), Me->GetActorLocation()) < 4000.0f) { bNear = true; break; } }
                const FVector In = (-Me->GetActorLocation()).GetSafeNormal2D();
                const FVector Side(-In.Y, In.X, 0.0f);
                for (int32 Try = 0; Try < 32 && !bNear; ++Try)
                {
                    // aage (zameen ki taraf) aur daayen-baayen, dheere-dheere door
                    const float Ang = (Try % 8) * (PI / 4.0f) * 0.5f - PI / 4.0f;
                    const FVector Dir = In.RotateAngleAxis(FMath::RadiansToDegrees(Ang), FVector::UpVector);
                    const FVector P = Me->GetActorLocation() + Dir * (500.0f + 300.0f * (Try / 8));
                    bNear = SpawnVehicleAt(P, In.Rotation().Yaw);
                }
                if (bNear) { Me->ShowMessage(TEXT("A vehicle is waiting near the shore - press E to ride")); }
                // kinare par ek bandook + goli bhi (khaali haath na rahe)
                {
                    FHitResult G; FCollisionQueryParams GQ(SCENE_QUERY_STAT(SBShoreGun), false, Me);
                    const FVector GP = Me->GetActorLocation() + In * 350.0f - Side * 250.0f;
                    if (GetWorld()->LineTraceSingleByChannel(G, GP + FVector(0, 0, 1500.0f), GP - FVector(0, 0, 1500.0f), ECC_Visibility, GQ) && G.ImpactPoint.Z > -400.0f + 20.0f)
                    {
                        FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                        if (ASBLootPickup* Gun = GetWorld()->SpawnActor<ASBLootPickup>(G.ImpactPoint + FVector(0, 0, 5.0f), FRotator::ZeroRotator, SP)) { Gun->Setup(ESBItem::Mac10, 1, 1); }
                        if (ASBLootPickup* Box = GetWorld()->SpawnActor<ASBLootPickup>(G.ImpactPoint + Side * 80.0f + FVector(0, 0, 5.0f), FRotator::ZeroRotator, SP)) { Box->Setup(ESBItem::Ammo, 1, 60); }
                    }
                }
            }
            if (Me->bSwimming) { bPlayerWasSwimming = true; }
        }
    }

    // bots: jab khiladi ship se kood jaaye, taaki sab saath island par pahunchein (ship na ho to 2 s baad)
    if (!bSpawned)
    {
        bool bReady = Age > 2.0f;
        for (TActorIterator<ASBShipDrop> It(GetWorld()); It; ++It) { bReady = It->GetPhase() >= 2 && !It->IsBoarded(); }
        if (bReady) { SpawnBots(); }
    }

    Tracers.RemoveAll([Now](const FSBTracer& T) { return Now - T.Time > 0.08; });
    Feed.RemoveAll([Now](const FSBKillLine& K) { return Now - K.Time > 8.0; });

    // jeet: sirf aap bache
    ASBWalkerCharacter* Me = PlayerWalker(GetWorld());
    if (bSpawned && Total > 1 && PlayerRank == 0 && Me && !Me->IsDead() && AliveCount() <= 1)
    {
        PlayerRank = 1;
        EndAt = Now + 10.0;
    }
    if (EndAt > 0.0 && Now >= EndAt) { FinishMatch(); }
}

float ASBMatchDirector::SecondsToLobby() const
{
    return EndAt < 0.0 ? 0.0f : FMath::Max(0.0f, float(EndAt - GetWorld()->GetTimeSeconds()));
}

int32 ASBMatchDirector::AliveCount() const
{
    int32 N = 0;
    for (TActorIterator<ASBWalkerCharacter> It(GetWorld()); It; ++It) { if (!It->IsDead()) { ++N; } }
    return N;
}

void ASBMatchDirector::SpawnBots()
{
    bSpawned = true;
    UWorld* World = GetWorld();
    ASBLootDirector* LD = nullptr;
    for (TActorIterator<ASBLootDirector> It(World); It; ++It) { LD = *It; break; }
    if (!LD || LD->Houses.Num() == 0 || BotCount <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("MatchDirector: bots nahi (ghar %d)"), LD ? LD->Houses.Num() : -1);
        return;
    }
    static const TCHAR* Names[] = {
        TEXT("Raju"), TEXT("Sonu"), TEXT("Vikram"), TEXT("Bunty"), TEXT("Pinky"), TEXT("Golu"), TEXT("Monu"), TEXT("Arjun"),
        TEXT("Kabir"), TEXT("Ishaan"), TEXT("Rohit"), TEXT("Neha"), TEXT("Simran"), TEXT("Aman"), TEXT("Deepak"), TEXT("Manish"),
        TEXT("Tinku"), TEXT("Bablu"), TEXT("Sunny"), TEXT("Lucky"), TEXT("Guddu"), TEXT("Rinku"), TEXT("Jaggu"), TEXT("Heera"),
        TEXT("Moti"), TEXT("Kajal"), TEXT("Pooja"), TEXT("Shera"), TEXT("Veeru"), TEXT("Chintu") };
    static const TCHAR* NameTags[] = { TEXT(""), TEXT("_07"), TEXT("Bhai"), TEXT("_OP"), TEXT("_YT"), TEXT("King"), TEXT("_x"), TEXT("99"), TEXT("Gamer") };

    // alag-alag gharon ke darwaze par utaro, ek-doosre se door
    TArray<int32> Order;
    for (int32 i = 0; i < LD->Houses.Num(); ++i) { Order.Add(i); }
    for (int32 i = Order.Num() - 1; i > 0; --i) { Order.Swap(i, FMath::RandRange(0, i)); }
    TArray<FVector> Used;
    TSet<FString> UsedNames;
    const ASBWalkerCharacter* Me = PlayerWalker(World);
    int32 Made = 0;
    for (int32 Pass = 0; Pass < 2 && Made < BotCount; ++Pass)
    {
        const float MinGap = Pass == 0 ? 2500.0f : 600.0f;
        for (int32 Idx : Order)
        {
            if (Made >= BotCount) { break; }
            const FSBHouse& H = LD->Houses[Idx];
            FVector P = H.Outside() + FVector(FMath::FRandRange(-150.0f, 150.0f), FMath::FRandRange(-150.0f, 150.0f), 0.0f);
            bool bClose = false;
            for (const FVector& U : Used) { if (FVector::Dist2D(U, P) < MinGap) { bClose = true; break; } }
            if (Me && FVector::Dist2D(Me->GetActorLocation(), P) < 3000.0f) { bClose = true; }
            if (bClose) { continue; }
            FHitResult Hit;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(SBBotSpawn), false);
            // ghar ki zameen se thoda upar se neeche (upar se karte to chhat mil jaati)
            const FVector From(P.X, P.Y, H.Center().Z + 250.0f);
            if (!World->LineTraceSingleByChannel(Hit, From, From - FVector(0, 0, 1500.0f), ECC_Visibility, Q)) { continue; }
            if (Hit.ImpactPoint.Z > H.Center().Z + 120.0f) { continue; }    // chhat/kuch upar: chhodo
            if (Hit.ImpactPoint.Z < -400.0f + 60.0f) { continue; }        // paani
            FActorSpawnParameters SP;
            SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
            ASBBotCharacter* Bot = World->SpawnActor<ASBBotCharacter>(ASBBotCharacter::StaticClass(), Hit.ImpactPoint + FVector(0, 0, 100.0f), FRotator(0, FMath::FRandRange(0.0f, 360.0f), 0), SP);
            if (!Bot) { continue; }
            Bot->Skill = FMath::Clamp(BotSkill + FMath::FRandRange(-0.12f, 0.12f), 0.0f, 1.0f);
            FString Name;
            for (int32 Try = 0; Try < 20 && (Name.IsEmpty() || UsedNames.Contains(Name)); ++Try)       // har naam alag
            {
                Name = FString(Names[FMath::RandRange(0, UE_ARRAY_COUNT(Names) - 1)]) + NameTags[FMath::RandRange(0, UE_ARRAY_COUNT(NameTags) - 1)];
            }
            if (UsedNames.Contains(Name)) { Name += FString::FromInt(Made); }
            UsedNames.Add(Name);
            Bot->FighterName = Name;
            Used.Add(P);
            ++Made;
        }
    }
    Total = Made + 1;
    UE_LOG(LogTemp, Warning, TEXT("MatchDirector: %d bots utaare (skill %.2f)"), Made, BotSkill);
}

bool ASBMatchDirector::SpawnVehicleAt(const FVector& Spot, float Yaw)
{
    UWorld* World = GetWorld();
    // level mein rakhi gaadiyon ko saancha (template) bana kar nayi banao
    TArray<ASBRideable*> Templates;
    for (TActorIterator<ASBRideable> It(World); It; ++It) { if (!It->GetRider() && !It->bPedal) { Templates.Add(*It); } }
    if (Templates.Num() == 0) { for (TActorIterator<ASBRideable> It(World); It; ++It) { if (!It->GetRider()) { Templates.Add(*It); } } }
    if (Templates.Num() == 0) { return false; }
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBVehSpot), false);
    // neeche ki taraf saari cheezein dekho: ped/jhaadi (foliage) chhod kar asli zameen
    TArray<FHitResult> Hits;
    World->LineTraceMultiByObjectType(Hits, Spot + FVector(0, 0, 3000.0f), Spot - FVector(0, 0, 3000.0f), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
    bool bGround = false;
    for (const FHitResult& H : Hits)
    {
        if (H.GetComponent() && H.GetComponent()->IsA<UInstancedStaticMeshComponent>()) { continue; }   // ped
        Hit = H; bGround = true; break;
    }
    if (!bGround) { UE_LOG(LogTemp, Log, TEXT("Vehicle spot: zameen nahi")); return false; }
    if (Hit.ImpactPoint.Z < -400.0f + 40.0f || Hit.ImpactNormal.Z < 0.7f) { UE_LOG(LogTemp, Log, TEXT("Vehicle spot: paani/dhalaan z=%.0f n=%.2f"), Hit.ImpactPoint.Z, Hit.ImpactNormal.Z); return false; }
    // aas-paas ped ka tana to nahi (2.5 m)
    TArray<FHitResult> Blocks;
    World->SweepMultiByObjectType(Blocks, Hit.ImpactPoint + FVector(0, 0, 170.0f), Hit.ImpactPoint + FVector(0, 0, 171.0f), FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(130.0f), Q);
    for (const FHitResult& B : Blocks)
    {
        if (!B.GetActor() || B.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"))) { continue; }      // zameen khud rukawat nahi
        UE_LOG(LogTemp, Log, TEXT("Vehicle spot: rukawat %s"), *GetNameSafe(B.GetActor()));
        return false;
    }
    ASBRideable* T = Templates[FMath::RandRange(0, Templates.Num() - 1)];
    FActorSpawnParameters SP;
    SP.Template = T;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ASBRideable* V = World->SpawnActor<ASBRideable>(T->GetClass(), FTransform(FRotator(0, Yaw, 0), Hit.ImpactPoint + FVector(0, 0, 60.0f)), SP);
    if (V)
    {
        // template wali jagah copy ho jaati hai: seedha sahi jagah bhejo
        V->SetActorLocationAndRotation(Hit.ImpactPoint + FVector(0, 0, 60.0f), FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    }
    UE_LOG(LogTemp, Log, TEXT("Vehicle spot: gaadi %s at %s"), V ? TEXT("bani") : TEXT("nahi bani"), V ? *V->GetActorLocation().ToCompactString() : TEXT("-"));
    return V != nullptr;
}

void ASBMatchDirector::SpawnCoastVehicles()
{
    bCoastVehicles = true;
    int32 Made = 0;
    const int32 Want = 10;
    for (int32 i = 0; i < Want; ++i)
    {
        const float A = 2.0f * PI * (i + FMath::FRandRange(0.2f, 0.8f)) / Want;
        const FVector D(FMath::Cos(A), FMath::Sin(A), 0.0f);
        // bahar (samundar) se andar aate hue pehli zameen = kinara
        for (float R = 260000.0f; R > 20000.0f; R -= 1500.0f)
        {
            FHitResult Hit;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(SBCoast), false);
            const FVector P = D * R;
            if (GetWorld()->LineTraceSingleByChannel(Hit, P + FVector(0, 0, 60000.0f), P - FVector(0, 0, 20000.0f), ECC_WorldStatic, Q) && Hit.ImpactPoint.Z > -400.0f + 40.0f)
            {
                for (int32 k = 0; k < 4; ++k)
                {
                    if (SpawnVehicleAt(D * (R - 1500.0f - 600.0f * k), FMath::RadiansToDegrees(A) + 90.0f)) { ++Made; break; }
                }
                break;
            }
        }
    }
    UE_LOG(LogTemp, Warning, TEXT("MatchDirector: kinare par %d gaadiyan"), Made);
}

void ASBMatchDirector::SpawnWarmupBots()
{
    bWarmupSpawned = true;
    ASBShipDrop* Ship = nullptr;
    for (TActorIterator<ASBShipDrop> It(GetWorld()); It; ++It) { Ship = *It; break; }
    if (!Ship) { return; }
    const int32 N = FMath::Min(BotCount, 12);
    for (int32 i = 0; i < N; ++i)
    {
        const float A = FMath::FRandRange(0.0f, 2.0f * PI);
        const FVector XY = Ship->WaitSpot + FVector(FMath::Cos(A), FMath::Sin(A), 0.0f) * FMath::FRandRange(600.0f, Ship->WaitRadius * 0.6f);
        FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(SBWarm), false);
        if (!GetWorld()->LineTraceSingleByObjectType(Hit, XY + FVector(0, 0, 2500.0f), XY - FVector(0, 0, 3000.0f), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) { continue; }
        if (Hit.ImpactPoint.Z < -400.0f + 40.0f) { continue; }
        FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
        ASBBotCharacter* Bot = GetWorld()->SpawnActor<ASBBotCharacter>(ASBBotCharacter::StaticClass(), Hit.ImpactPoint + FVector(0, 0, 100.0f), FRotator(0, FMath::FRandRange(0.0f, 360.0f), 0), SP);
        if (!Bot) { continue; }
        Bot->bWarmup = true;
        Bot->WarmupCenter = Ship->WaitSpot;
        Bot->WarmupRadius = Ship->WaitRadius * 0.6f;
        Bot->FighterName = FString::Printf(TEXT("Player_%d"), 1000 + FMath::RandRange(0, 8999));
        WarmupBots.Add(Bot);
    }
}

void ASBMatchDirector::ClearWarmupBots()
{
    for (const TWeakObjectPtr<ASBBotCharacter>& B : WarmupBots) { if (B.IsValid()) { B->Destroy(); } }
    WarmupBots.Reset();
}

void ASBMatchDirector::ReportKill(ASBWalkerCharacter* Killer, ASBWalkerCharacter* Victim)
{
    if (!Victim) { return; }
    FSBKillLine K;
    K.Time = GetWorld()->GetTimeSeconds();
    K.Text = (Killer && Killer != Victim)
        ? FString::Printf(TEXT("%s   [%s]   %s"), *Killer->FighterName, Killer->bHasMac10 ? TEXT("MAC-10") : TEXT("FIST"), *Victim->FighterName)
        : FString::Printf(TEXT("%s died"), *Victim->FighterName);
    K.bPlayer = Victim->IsPlayerControlled() || (Killer && Killer->IsPlayerControlled());
    Feed.Add(K);
    if (Feed.Num() > 5) { Feed.RemoveAt(0); }

    if (Victim->IsPlayerControlled() && PlayerRank == 0)
    {
        PlayerRank = AliveCount() + 1;
        EndAt = K.Time + 8.0;
    }
}

void ASBMatchDirector::ReportNoise(ASBWalkerCharacter* Shooter, const FVector& At)
{
    for (TActorIterator<ASBBotCharacter> It(GetWorld()); It; ++It)
    {
        if (*It != Shooter && FVector::DistSquared(It->GetActorLocation(), At) < FMath::Square(6000.0f)) { It->OnNoise(Shooter, At); }
    }
}

void ASBMatchDirector::AddTracer(const FVector& A, const FVector& B)
{
    FSBTracer T;
    T.A = A;
    T.B = B;
    T.Time = GetWorld()->GetTimeSeconds();
    Tracers.Add(T);
}

void ASBMatchDirector::FinishMatch()
{
    EndAt = -1.0;
    if (!bRewarded)
    {
        bRewarded = true;
        const ASBWalkerCharacter* Me = PlayerWalker(GetWorld());
        if (USBProfileSave* Profile = USBProfileSave::Load())
        {
            const int32 Kills = Me ? Me->Kills : 0;
            Profile->Gold += Kills * 25 + (PlayerRank == 1 ? 300 : FMath::Max(0, Total - PlayerRank) * 3);
            Profile->MatchesPlayed += 1;
            Profile->SaveNow();
        }
    }
    UGameplayStatics::OpenLevel(this, FName(*LobbyMap));
}
