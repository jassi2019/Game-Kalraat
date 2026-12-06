// Copyright StormBreaker Games. All Rights Reserved.

#include "Gameplay/SBShipDrop.h"

#include "Character/SBWalkerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/CommandLine.h"
#include "Gameplay/SBLoot.h"
#include "EngineUtils.h"

ASBShipDrop::ASBShipDrop()
{
    PrimaryActorTick.bCanEverTick = true;
    Hull = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hull"));
    Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);     // khiladi deck par code se rakha jaata hai
    Hull->SetMobility(EComponentMobility::Movable);
    RootComponent = Hull;
}

bool ASBShipDrop::IsWater(const FVector2D& P) const
{
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBShipWater), false);
    Q.AddIgnoredActor(this);
    const FVector A(P.X, P.Y, 60000.0f), B(P.X, P.Y, -20000.0f);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, A, B, ECC_WorldStatic, Q)) { return true; }
    return Hit.ImpactPoint.Z < SeaLevelZ + 30.0f;
}

void ASBShipDrop::BuildRoute()
{
    // island ke ird-gird: har disha mein kinara dhoondo (bahar se andar aate hue pehli zameen), usse Offshore door
    const float Start = FMath::FRandRange(0.0f, 360.0f);
    const float Dir = FMath::RandBool() ? 1.0f : -1.0f;
    const int32 Steps = FMath::Max(8, int32(ArcDegrees / 2.5f));
    TArray<float> Radii;
    for (int32 i = 0; i <= Steps; ++i)
    {
        const float A = FMath::DegreesToRadians(Start + Dir * ArcDegrees * i / Steps);
        const FVector2D D(FMath::Cos(A), FMath::Sin(A));
        float Coast = 60000.0f;
        for (float R = 290000.0f; R > 20000.0f; R -= 2500.0f)
        {
            if (!IsWater(D * R)) { Coast = R; break; }
        }
        Radii.Add(FMath::Min(Coast + Offshore, 300000.0f));
    }
    // halka smooth (ship tedha-medha na chale)
    for (int32 Pass = 0; Pass < 2; ++Pass)
    {
        TArray<float> S = Radii;
        for (int32 i = 1; i + 1 < Radii.Num(); ++i) { S[i] = FMath::Max(Radii[i], (Radii[i - 1] + Radii[i] * 2.0f + Radii[i + 1]) * 0.25f); }
        Radii = S;
    }
    Route.Reset(); RouteDist.Reset();
    for (int32 i = 0; i <= Steps; ++i)
    {
        const float A = FMath::DegreesToRadians(Start + Dir * ArcDegrees * i / Steps);
        Route.Add(FVector(FMath::Cos(A) * Radii[i], FMath::Sin(A) * Radii[i], SeaLevelZ));
        RouteDist.Add(i == 0 ? 0.0f : RouteDist.Last() + FVector::Dist2D(Route[i], Route[i - 1]));
    }
    UE_LOG(LogTemp, Log, TEXT("ShipDrop: raasta %.0f m, %d points"), RouteDist.Last() / 100.0f, Route.Num());
}

FVector ASBShipDrop::RoutePoint(float Dist, FVector* OutDir) const
{
    if (Route.Num() < 2) { return GetActorLocation(); }
    int32 i = 1;
    while (i < RouteDist.Num() - 1 && RouteDist[i] < Dist) { ++i; }
    const float Seg = FMath::Max(RouteDist[i] - RouteDist[i - 1], 1.0f);
    const float T = FMath::Clamp((Dist - RouteDist[i - 1]) / Seg, 0.0f, 1.5f);
    const FVector D = (Route[i] - Route[i - 1]).GetSafeNormal2D();
    if (OutDir) { *OutDir = D; }
    return Route[i - 1] + (Route[i] - Route[i - 1]) * T;
}

void ASBShipDrop::BeginPlay()
{
    Super::BeginPlay();
    if (UStaticMesh* M = Cast<UStaticMesh>(ShipMesh.TryLoad()))
    {
        Hull->SetStaticMesh(M);
        const FBox B = M->GetBoundingBox();
        const FVector Size = B.GetSize();
        const float S = ShipLength / FMath::Max(FMath::Max(Size.X, Size.Y), 1.0f);
        Hull->SetWorldScale3D(FVector(S));
        // dragon boat: deck tale se ~235 units upar, cabin beech mein -> khiladi aage (mesh +Y) deck par
        const float Bottom = B.Min.Z * S;
        const float Draft = DeckHeight * S * 0.45f;                      // deck ka ~45% paani ke neeche
        Hull->SetRelativeLocation(FVector::ZeroVector);
        DeckOffset = FVector(0.0f, DeckForward * S, DeckHeight * S - Draft + 190.0f);
        SetActorLocation(FVector(0, 0, SeaLevelZ - (Bottom + Draft)));
    }
    BuildRoute();
    FVector Dir;
    const FVector P = RoutePoint(0.0f, &Dir);
    BaseZ = GetActorLocation().Z;
    SetActorLocationAndRotation(FVector(P.X, P.Y, BaseZ), FRotator(0.0f, Dir.Rotation().Yaw + MeshYawOffset, 0.0f));
    if (FParse::Param(FCommandLine::Get(), TEXT("QuickStart"))) { WaitSeconds = 3.0f; }
    SetActorHiddenInGame(true);                 // waiting ke dauran ship nahi dikhta
}

bool ASBShipDrop::IsWarmup(const UWorld* World)
{
    if (!World) { return false; }
    for (TActorIterator<ASBShipDrop> It(World); It; ++It) { if (It->Phase == 0) { return true; } }
    return false;
}

void ASBShipDrop::Board(ASBWalkerCharacter* W)
{
    // BGMI jaisa: island ka saaman island par hi chhoot jaata hai, sab khaali haath shuru karte hain
    W->bHasMac10 = false; W->Mag = 0; W->Ammo = 0; W->HelmetLv = 0; W->VestLv = 0; W->Bandages = 0;
    W->Health = W->MaxHealth;
    Passenger = W;
    bEverBoarded = true;
    W->GetCharacterMovement()->StopMovementImmediately();
    W->GetCharacterMovement()->SetMovementMode(MOVE_None);
    W->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    W->SetActorLocation(GetActorTransform().TransformPositionNoScale(DeckOffset), false, nullptr, ETeleportType::TeleportPhysics);
}

void ASBShipDrop::StartCinematic()
{
    Phase = 1; PhaseTime = 0.0f;
    SetActorHiddenInGame(false);
    if (ASBWalkerCharacter* W = Cast<ASBWalkerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) { Board(W); }
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        CineCam = GetWorld()->SpawnActor<ACameraActor>(GetActorLocation() + FVector(0, 0, 1500), FRotator::ZeroRotator, SP);
        PC->SetViewTargetWithBlend(CineCam, 0.0f);
        if (PC->PlayerCameraManager) { PC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 1.2f, FLinearColor::Black, false, false); }
    }
}

float ASBShipDrop::TimeLeft() const
{
    return RouteDist.Num() ? FMath::Max(0.0f, (RouteDist.Last() - Travelled) / FMath::Max(Speed, 1.0f)) : 0.0f;
}

float ASBShipDrop::DistanceToShore() const
{
    return Offshore;
}

void ASBShipDrop::JumpOff()
{
    if (!Passenger) { return; }
    ASBWalkerCharacter* P = Passenger;
    Passenger = nullptr;
    // island ki taraf (beech = 0,0) kinare se koodo
    const FVector ToIsland = (-GetActorLocation()).GetSafeNormal2D();
    P->SetActorLocation(GetActorLocation() + ToIsland * 500.0f + FVector(0, 0, DeckOffset.Z + 60.0f), false, nullptr, ETeleportType::TeleportPhysics);
    P->SetActorRotation(FRotator(0.0f, ToIsland.Rotation().Yaw, 0.0f));
    P->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    P->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    P->LaunchCharacter(ToIsland * 650.0f + FVector(0, 0, 450.0f), true, true);
    if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
    {
        PC->SetControlRotation(FRotator(-10.0f, ToIsland.Rotation().Yaw, 0.0f));
    }
    P->ShowMessage(TEXT("Swim to the shore!"));
}

void ASBShipDrop::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    PhaseTime += DeltaSeconds;
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

    // ---------- 0: waiting island (Pratiksha Tapu), countdown
    if (Phase == 0)
    {
        ASBWalkerCharacter* W = Cast<ASBWalkerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
        if (W && !bPlacedInWait)
        {
            bPlacedInWait = true;
            FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(SBWait), false, W);
            FVector At = WaitSpot + FVector(0, 0, 2000.0f);
            if (GetWorld()->LineTraceSingleByObjectType(Hit, At, WaitSpot - FVector(0, 0, 3000.0f), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) { At = Hit.ImpactPoint + FVector(0, 0, 100.0f); }
            W->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
            W->ShowMessage(TEXT("Pratiksha Tapu - pick a gun and warm up! (no damage here)"));
            // island par bandook + goli bikhero (gol ghere mein)
            for (int32 i = 0; i < WaitGuns; ++i)
            {
                const float A = 2.0f * PI * (i + 0.5f) / FMath::Max(WaitGuns, 1);
                const FVector XY = WaitSpot + FVector(FMath::Cos(A), FMath::Sin(A), 0.0f) * 1800.0f;
                FHitResult G;
                if (!GetWorld()->LineTraceSingleByObjectType(G, XY + FVector(0, 0, 2500.0f), XY - FVector(0, 0, 3000.0f), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) { continue; }
                FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                if (ASBLootPickup* Gun = GetWorld()->SpawnActor<ASBLootPickup>(G.ImpactPoint + FVector(0, 0, 8.0f), FRotator(0, FMath::RadiansToDegrees(A), 0), SP)) { Gun->Setup(ESBItem::Mac10, 1, 1); }
                const FVector Side(FMath::Cos(A + 0.08f), FMath::Sin(A + 0.08f), 0.0f);
                if (ASBLootPickup* Box = GetWorld()->SpawnActor<ASBLootPickup>(G.ImpactPoint + Side * 0.0f + FVector(FMath::Cos(A + 1.57f) * 120.0f, FMath::Sin(A + 1.57f) * 120.0f, 8.0f), FRotator::ZeroRotator, SP)) { Box->Setup(ESBItem::Ammo, 1, 90); }
            }
        }
        if (W && W->GetCharacterMovement()->MovementMode != MOVE_None)
        {
            const FVector D = W->GetActorLocation() - WaitSpot;
            if (D.Size2D() > WaitRadius)                       // ghere se bahar mat jao
            {
                const FVector Back = WaitSpot + D.GetSafeNormal2D() * (WaitRadius - 50.0f);
                W->SetActorLocation(FVector(Back.X, Back.Y, W->GetActorLocation().Z), true);
                W->ShowMessage(TEXT("Stay in the waiting area"));
            }
        }
        if (PhaseTime >= WaitSeconds)
        {
            if (PC && PC->PlayerCameraManager) { PC->PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false); }
            StartCinematic();
        }
        return;
    }

    // aage badho
    Travelled += Speed * DeltaSeconds;
    FVector Dir;
    const FVector P = RoutePoint(Travelled, &Dir);
    const float Bob = 25.0f * FMath::Sin(GetWorld()->GetTimeSeconds() * 0.8f);
    const FRotator Want(FMath::Sin(GetWorld()->GetTimeSeconds() * 0.6f) * 1.5f, Dir.Rotation().Yaw + MeshYawOffset, FMath::Sin(GetWorld()->GetTimeSeconds() * 0.9f) * 2.0f);
    const FRotator Rot = FMath::RInterpTo(GetActorRotation(), Want, DeltaSeconds, 1.5f);
    SetActorLocationAndRotation(FVector(P.X, P.Y, BaseZ + Bob), Rot);

    if (Passenger)
    {
        Passenger->SetActorLocation(GetActorTransform().TransformPositionNoScale(DeckOffset), false, nullptr, ETeleportType::TeleportPhysics);
    }

    // ---------- 1: cinematic - camera ship ke ird-gird ghoomta hai
    if (Phase == 1)
    {
        if (CineCam)
        {
            const float A = FMath::DegreesToRadians(GetActorRotation().Yaw + 150.0f + 55.0f * (PhaseTime / CinematicSeconds));
            const float Rad = FMath::Lerp(5200.0f, 3000.0f, PhaseTime / CinematicSeconds);
            const FVector Cam = GetActorLocation() + FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, FMath::Lerp(1600.0f, 700.0f, PhaseTime / CinematicSeconds));
            CineCam->SetActorLocationAndRotation(Cam, (GetActorLocation() + FVector(0, 0, 300.0f) - Cam).Rotation());
        }
        if (PhaseTime >= CinematicSeconds && PC)
        {
            Phase = 2; PhaseTime = 0.0f;
            if (Passenger)
            {
                PC->SetViewTargetWithBlend(Passenger, 1.0f, VTBlend_Cubic);
                PC->SetControlRotation(FRotator(-12.0f, (-GetActorLocation()).Rotation().Yaw, 0.0f));
                Passenger->ShowMessage(TEXT("Press F to jump off the ship"));
            }
            if (CineCam) { CineCam->SetLifeSpan(2.0f); }
        }
        return;
    }

    // ---------- 2: ship par - khiladi jab chahe F se koode
    if (Passenger && PC && (PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))) { JumpOff(); }

    // raasta khatam: apne aap koodo, ship aage nikal kar gaayab
    if (!bDone && RouteDist.Num() && Travelled >= RouteDist.Last())
    {
        bDone = true; Phase = 3;
        JumpOff();
        SetLifeSpan(40.0f);
    }
}
