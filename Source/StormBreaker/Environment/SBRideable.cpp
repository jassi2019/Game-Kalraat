// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBRideable.h"

#include "Character/SBRuntimeInput.h"
#include "Character/SBWalkerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"

ASBRideable::ASBRideable()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    RootComponent = Body;
    Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Body->SetMobility(EComponentMobility::Movable);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(Body);
    CameraBoom->SetUsingAbsoluteRotation(true);         // gaadi ke jhatkon se camera na hile
    CameraBoom->SetUsingAbsoluteScale(true);            // chhote kiye gaye model (bike) ke saath camera chhota na ho
    CameraBoom->TargetArmLength = 600.0f;
    CameraBoom->SocketOffset = FVector::ZeroVector;
    CameraBoom->TargetOffset = FVector(0.0f, 0.0f, 230.0f);      // duniya ke units mein: bike ke scale se asar nahi -> TPP, gaadi ke peeche-upar
    CameraBoom->SetUsingAbsoluteLocation(false);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 8.0f;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeSize = 18.0f;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

    EngineAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudio"));
    EngineAudio->SetupAttachment(Body);
    EngineAudio->bAutoActivate = false;
    EngineAudio->SetUsingAbsoluteScale(true);
}

void ASBRideable::BeginPlay()
{
    Super::BeginPlay();
    Heading = GetActorRotation().Yaw + ForwardYawOffset;

    // pahiye banao
    for (int32 i = 0; i < WheelMeshes.Num(); ++i)
    {
        if (!WheelMeshes[i]) { continue; }
        UStaticMeshComponent* W = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Wheel%d"), i));
        W->SetStaticMesh(WheelMeshes[i]);
        W->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        W->SetupAttachment(Body);
        W->SetRelativeLocation(WheelOffsets.IsValidIndex(i) ? WheelOffsets[i] : FVector::ZeroVector);
        W->RegisterComponent();
        WheelComps.Add(W);
    }
    if (EngineSound)
    {
        EngineAudio->SetSound(EngineSound);
    }
    FVector Ground, Normal;
    if (TraceGround(GetActorLocation(), Ground, Normal))
    {
        GroundOffset = GetActorLocation().Z - Ground.Z;
    }
}

FVector ASBRideable::ForwardDir() const
{
    const float Rad = FMath::DegreesToRadians(Heading);
    return FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);
}

bool ASBRideable::TraceGround(const FVector& At, FVector& OutPoint, FVector& OutNormal) const
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SBRideableGround), false, this);
    TArray<AActor*> Attached;
    GetAttachedActors(Attached, true, true);
    Params.AddIgnoredActors(Attached);
    if (Rider) { Params.AddIgnoredActor(Rider); }

    FHitResult Hit;
    const FVector Start = At + FVector(0.0f, 0.0f, 130.0f);      // sirf thoda upar se: ped ki daal/patte zameen na samjhe jayein
    const FVector End = At - FVector(0.0f, 0.0f, 1500.0f);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
    {
        OutPoint = Hit.ImpactPoint;
        OutNormal = Hit.ImpactNormal;
        return true;
    }
    return false;
}

void ASBRideable::EnsureInput()
{
    if (Context)
    {
        return;
    }
    Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Rideable"), RF_Transient);
    IA_Drive = SBRuntimeInput::MakeAxis2D(this, TEXT("IA_Ride_Drive"));
    IA_Look = SBRuntimeInput::MakeAxis2D(this, TEXT("IA_Ride_Look"));
    IA_Exit = SBRuntimeInput::MakeButton(this, TEXT("IA_Ride_Exit"));
    SBRuntimeInput::MapWASD(Context, IA_Drive);
    SBRuntimeInput::Map(Context, IA_Look, EKeys::Mouse2D);
    SBRuntimeInput::Map(Context, IA_Look, EKeys::Gamepad_Right2D);
    SBRuntimeInput::Map(Context, IA_Exit, EKeys::E);
    SBRuntimeInput::Map(Context, IA_Exit, EKeys::Gamepad_FaceButton_Left);
}

void ASBRideable::PawnClientRestart()
{
    Super::PawnClientRestart();
    EnsureInput();
    SBRuntimeInput::Apply(this, Context);
}

void ASBRideable::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    EnsureInput();
    if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EIC->BindAction(IA_Drive, ETriggerEvent::Triggered, this, &ASBRideable::Input_Drive);
        EIC->BindAction(IA_Drive, ETriggerEvent::Completed, this, &ASBRideable::Input_DriveStop);
        EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ASBRideable::Input_Look);
        EIC->BindAction(IA_Exit, ETriggerEvent::Started, this, &ASBRideable::Input_Exit);
    }
}

void ASBRideable::Input_Drive(const FInputActionValue& Value) { DriveInput = Value.Get<FVector2D>(); }
void ASBRideable::Input_DriveStop(const FInputActionValue& Value) { DriveInput = FVector2D::ZeroVector; }

void ASBRideable::Input_Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X);
    AddControllerPitchInput(-Axis.Y);
}

void ASBRideable::Input_Exit(const FInputActionValue& Value) { Dismount(); }

bool ASBRideable::DebugMountNearestPlayer()
{
    for (TActorIterator<ASBWalkerCharacter> It(GetWorld()); It; ++It)
    {
        if (It->GetController())
        {
            Mount(*It);
            return Rider != nullptr;
        }
    }
    return false;
}

void ASBRideable::Mount(ASBWalkerCharacter* NewRider)
{
    if (!NewRider || Rider)
    {
        return;
    }
    AController* PC = NewRider->GetController();
    if (!PC)
    {
        return;
    }
    Rider = NewRider;
    Rider->SetRiding(this);
    Rider->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Rider->SetActorRelativeLocation(SeatOffset);
    Rider->SetActorRelativeRotation(FRotator(0.0f, SeatYaw, 0.0f));
    Rider->SetActorHiddenInGame(!bShowRider);

    const FRotator ViewRot = PC->GetControlRotation();
    PC->Possess(this);
    PC->SetControlRotation(FRotator(-16.0f, Heading, 0.0f));
    (void)ViewRot;
    if (EngineAudio->Sound && !EngineAudio->IsPlaying())
    {
        EngineAudio->Play();
    }
}

void ASBRideable::Dismount()
{
    if (!Rider)
    {
        return;
    }
    AController* PC = GetController();
    ASBWalkerCharacter* Leaving = Rider;
    Rider = nullptr;
    DriveInput = FVector2D::ZeroVector;
    Speed = 0.0f;
    EngineAudio->FadeOut(0.6f, 0.0f);

    Leaving->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Leaving->SetActorHiddenInGame(false);

    // gaadi ke daayin taraf zameen par utaro
    const FVector Side = FVector::CrossProduct(FVector::UpVector, ForwardDir()) * -1.0f;
    FVector Spot = GetActorLocation() + Side * 220.0f;
    FVector Ground, Normal;
    if (TraceGround(Spot, Ground, Normal))
    {
        Spot = Ground + FVector(0.0f, 0.0f, 100.0f);
    }
    Leaving->SetActorLocationAndRotation(Spot, FRotator(0.0f, Heading, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
    Leaving->SetRiding(nullptr);

    if (PC)
    {
        PC->Possess(Leaving);
        PC->SetControlRotation(FRotator(-10.0f, Heading, 0.0f));
    }
}

void ASBRideable::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // camera ko neeche/aage jaane se roko: pitch ki seema
    if (Rider && Controller)
    {
        FRotator CR = Controller->GetControlRotation(); CR.Pitch = FRotator::NormalizeAxis(CR.Pitch);
        const float Clamped = FMath::Clamp(CR.Pitch, -50.0f, -5.0f);      // hamesha thoda upar se neeche dekhe (TPP)
        if (!FMath::IsNearlyEqual(Clamped, CR.Pitch)) { CR.Pitch = Clamped; Controller->SetControlRotation(CR); }
    }
    if (!Rider && FMath::IsNearlyZero(Speed))
    {
        return;
    }

    // --- raftaar ---
    const float Throttle = Rider ? DriveInput.Y : 0.0f;
    const float Target = Throttle > 0.0f ? Throttle * MaxSpeed : Throttle * ReverseSpeed;
    const float Rate = FMath::IsNearlyZero(Throttle) ? Acceleration * 1.6f : Acceleration;      // chhodne par dheere ruke
    Speed = FMath::FInterpConstantTo(Speed, Target, DeltaSeconds, Rate);

    // --- mudna (chalte hue hi) ---
    const float Steer = Rider ? DriveInput.X : 0.0f;
    const float SpeedFactor = FMath::Clamp(FMath::Abs(Speed) / 250.0f, 0.0f, 1.0f) * FMath::Sign(Speed);
    Heading += Steer * TurnRate * SpeedFactor * DeltaSeconds;

    // --- aage ka rasta: deewar/ghar/pathar se takkar ---
    const FVector Dir = ForwardDir();
    const FVector Here = GetActorLocation();
    const FVector Step = Dir * Speed * DeltaSeconds;
    FVector Next = Here + Step;

    FCollisionQueryParams Params(SCENE_QUERY_STAT(SBRideableMove), false, this);
    TArray<AActor*> Attached;
    GetAttachedActors(Attached, true, true);
    Params.AddIgnoredActors(Attached);
    if (Rider) { Params.AddIgnoredActor(Rider); }
    FHitResult Block;
    const FVector Probe = Here + FVector(0.0f, 0.0f, 90.0f - GroundOffset);
    const FVector ProbeEnd = Probe + Dir * FMath::Sign(Speed) * (HalfLength + FMath::Abs(Speed) * DeltaSeconds + 20.0f);
    if (!FMath::IsNearlyZero(Speed) &&
        GetWorld()->SweepSingleByChannel(Block, Probe, ProbeEnd, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(45.0f), Params) &&
        Block.ImpactNormal.Z < MinGroundNormalZ)
    {
        Speed = 0.0f;           // takkar: ruk jao
        Next = Here;
    }

    // --- zameen ke saath chipakna: aage-peeche se dhalaan ---
    FVector FrontPt, FrontN, BackPt, BackN;
    const bool bFront = TraceGround(Next + Dir * HalfLength, FrontPt, FrontN);
    const bool bBack = TraceGround(Next - Dir * HalfLength, BackPt, BackN);
    FRotator Rot(0.0f, Heading - ForwardYawOffset, 0.0f);
    // paani / samundar / zameen khatam: aage mat jao
    const bool bAheadWet = (Speed > 0.0f) ? (!bFront || FrontPt.Z < SeaLevelZ + 40.0f) : (Speed < 0.0f ? (!bBack || BackPt.Z < SeaLevelZ + 40.0f) : false);
    if (bAheadWet)
    {
        Speed = 0.0f;
        Next = Here;
        SetActorRotation(FRotator(GetActorRotation().Pitch, Heading - ForwardYawOffset, GetActorRotation().Roll));
        return;
    }
    if (bFront && bBack)
    {
        const FVector Mid = (FrontPt + BackPt) * 0.5f;
        const FVector Slope = (FrontPt - BackPt).GetSafeNormal();
        if (FrontN.Z < MinGroundNormalZ && Speed > 0.0f)
        {
            Speed = 0.0f;       // bahut khadi chadhaai
        }
        else
        {
            Next.Z = Mid.Z + GroundOffset;
            const float PitchDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Slope.Z, -1.0, 1.0)));
            // mesh ka aage +Y hai (ForwardYawOffset 90) to dhalaan 'Roll' mein aati hai
            if (FMath::IsNearlyEqual(ForwardYawOffset, 90.0f, 1.0f)) { Rot.Roll = -PitchDeg; }
            else if (FMath::IsNearlyEqual(ForwardYawOffset, -90.0f, 1.0f)) { Rot.Roll = PitchDeg; }
            else { Rot.Pitch = PitchDeg; }
        }
    }
    SetActorLocationAndRotation(Next, Rot, false, nullptr, ETeleportType::None);

    // --- pahiye ghumao (local X aksh) ---
    if (WheelComps.Num() > 0 && WheelRadius > 1.0f)
    {
        const float Turn = FMath::RadiansToDegrees(Speed * DeltaSeconds / WheelRadius);
        WheelAngle = FMath::Fmod(WheelAngle + Turn, 360.0f);
        PedalAngle = FMath::Fmod(PedalAngle + Turn / 2.5f, 360.0f);     // cycle: pedal ka ek chakkar ~ pahiye ke 2.5
        for (UStaticMeshComponent* W : WheelComps)
        {
            if (W) { W->SetRelativeRotation(FRotator(0.0f, 0.0f, -WheelAngle * WheelSpinSign)); }
        }
    }

    // --- awaaz: raftaar ke saath pitch/volume ---
    if (EngineAudio->Sound)
    {
        const float Frac = FMath::Clamp(FMath::Abs(Speed) / FMath::Max(MaxSpeed, 1.0f), 0.0f, 1.0f);
        const bool bWant = Rider && (bSoundWhenIdle || FMath::Abs(Speed) > 15.0f);
        if (bWant && !EngineAudio->IsPlaying()) { EngineAudio->Play(); }
        if (!bWant && EngineAudio->IsPlaying() && !Rider) { EngineAudio->FadeOut(0.5f, 0.0f); }
        EngineAudio->SetPitchMultiplier(FMath::Lerp(IdlePitch, MaxPitch, Frac));
        EngineAudio->SetVolumeMultiplier(bSoundWhenIdle ? FMath::Lerp(0.55f, 1.0f, Frac) : FMath::Clamp(Frac * 3.0f, 0.0f, 1.0f));
    }
}
