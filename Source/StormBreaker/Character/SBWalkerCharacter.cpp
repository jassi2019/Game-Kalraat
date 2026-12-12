// Copyright StormBreaker Games. All Rights Reserved.

#include "Character/SBWalkerCharacter.h"
#include "UI/FrontEnd/SBProfileSave.h"

#include "Character/SBRuntimeInput.h"
#include "Environment/SBRideable.h"
#include "Gameplay/SBLoot.h"
#include "Gameplay/SBBots.h"
#include "Gameplay/SBShipDrop.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/PoseableMeshComponent.h"

ASBWalkerCharacter::ASBWalkerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(38.0f, 92.0f);

    bUseControllerRotationYaw = false;
    UCharacterMovementComponent* Move = GetCharacterMovement();
    Move->bOrientRotationToMovement = true;
    Move->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    Move->MaxAcceleration = 1600.0f;
    Move->BrakingDecelerationWalking = 2000.0f;
    Move->GroundFriction = 8.0f;
    Move->bUseSeparateBrakingFriction = false;
    Move->MaxWalkSpeed = WalkSpeed;
    Move->JumpZVelocity = 520.0f;
    Move->AirControl = 0.3f;
    Move->MaxStepHeight = 55.0f;
    Move->SetWalkableFloorAngle(50.0f);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 360.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 45.0f, 70.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 12.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    // Bandit model ka pair capsule ke neeche, munh +X ki taraf
    GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -92.0f));
    GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

    // Bandit model ke kapdon mein cloth hai: Intel GPU par uska 'pichhle frame' wala buffer na milne se crash hota tha.
    // Isliye cloth band, aur pichhle frame ki haddiyon wala motion-blur data band.
    GetMesh()->bDisableClothSimulation = true;
    GetMesh()->bPerBoneMotionBlur = false;
    GetMesh()->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodyFinder(TEXT("/Game/Man/Mesh/Full/SK_Man_Full_03.SK_Man_Full_03"));
    if (BodyFinder.Succeeded())
    {
        GetMesh()->SetSkeletalMeshAsset(BodyFinder.Object);      // model shuru se hi lagao (Play ke beech mein badalne se bachao)
    }
}

void ASBWalkerCharacter::BeginPlay()
{
    Super::BeginPlay();

    // profile ka look (lobby mein chuna hua); female model maujood ho aur chuna ho to wo
    if (IsPlayerControlled())
    {
        if (USBProfileSave* Profile = USBProfileSave::Load())
        {
            USkeletalMesh* Chosen = nullptr;
            if (Profile->bFemale && !FemaleBodyMesh.IsNull()) { Chosen = Cast<USkeletalMesh>(FemaleBodyMesh.TryLoad()); }
            if (!Chosen) { Chosen = Cast<USkeletalMesh>(USBProfileSave::OutfitMesh(Profile->Outfit).TryLoad()); }
            if (Chosen && Chosen != GetMesh()->GetSkeletalMeshAsset()) { GetMesh()->SetSkeletalMeshAsset(Chosen); }
            if (!Profile->PlayerName.IsEmpty()) { FighterName = Profile->PlayerName; }
        }
    }
    if (!GetMesh()->GetSkeletalMeshAsset())
    {
        if (USkeletalMesh* Body = Cast<USkeletalMesh>(BodyMesh.TryLoad()))
        {
            GetMesh()->SetSkeletalMeshAsset(Body);
        }
    }
    AnimIdle = Cast<UAnimSequence>(IdleAnim.TryLoad());
    AnimWalk = Cast<UAnimSequence>(WalkAnim.TryLoad());
    AnimRun = Cast<UAnimSequence>(RunAnim.TryLoad());
    AnimJumpStart = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Man/Demo/Animations/ThirdPerson_Jump.ThirdPerson_Jump"));
    AnimFall = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Man/Demo/Animations/ThirdPersonJump_Loop.ThirdPersonJump_Loop"));
    LocoBS = Cast<UBlendSpace>(LocomotionBlendSpace.TryLoad());
    PlayLoop(AnimIdle);

    // bandook (haath mein) + nali ki chamak + awaaz
    GunMesh = NewObject<UStaticMeshComponent>(this, TEXT("Gun"));
    GunMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MAC10/Meshes/SM_Mac10_Non_Rigged.SM_Mac10_Non_Rigged")));
    GunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GunMesh->SetCastShadow(false);
    GunMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
    GunMesh->SetRelativeLocationAndRotation(GunOffset, GunRotation);
    GunMesh->RegisterComponent();
    GunMesh->SetVisibility(false);
    MuzzleLight = NewObject<UPointLightComponent>(this, TEXT("Muzzle"));
    MuzzleLight->SetupAttachment(GunMesh);
    MuzzleLight->SetIntensityUnits(ELightUnits::Unitless);
    MuzzleLight->SetIntensity(40.0f);
    MuzzleLight->SetAttenuationRadius(450.0f);
    MuzzleLight->SetLightColor(FLinearColor(1.0f, 0.7f, 0.35f));
    MuzzleLight->SetCastShadows(false);
    MuzzleLight->RegisterComponent();
    MuzzleLight->SetVisibility(false);
    ShotSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/FreeWeaponSFX/Cue/Handgun/Gunshots/sfx_wpn_hgn_gunshot_01_Cue.sfx_wpn_hgn_gunshot_01_Cue"));
    ReloadSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/FreeWeaponSFX/Cue/AssaultRifle/Reload/sfx_wpn_ar_reload_01_magOut_Cue.sfx_wpn_ar_reload_01_magOut_Cue"));
}

void ASBWalkerCharacter::EnsureInput()
{
    if (Context)
    {
        return;
    }
    Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Walker"), RF_Transient);
    IA_Move = SBRuntimeInput::MakeAxis2D(this, TEXT("IA_Walker_Move"));
    IA_Look = SBRuntimeInput::MakeAxis2D(this, TEXT("IA_Walker_Look"));
    IA_Jump = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Jump"));
    IA_Sprint = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Sprint"));
    IA_Interact = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Interact"));
    IA_Pickup = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Pickup"));
    IA_Heal = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Heal"));
    IA_Fire = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Fire"));
    IA_Aim = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Aim"));
    IA_Reload = SBRuntimeInput::MakeButton(this, TEXT("IA_Walker_Reload"));

    SBRuntimeInput::MapWASD(Context, IA_Move);
    SBRuntimeInput::Map(Context, IA_Look, EKeys::Mouse2D);
    SBRuntimeInput::Map(Context, IA_Look, EKeys::Gamepad_Right2D);
    SBRuntimeInput::Map(Context, IA_Jump, EKeys::SpaceBar);
    SBRuntimeInput::Map(Context, IA_Jump, EKeys::Gamepad_FaceButton_Bottom);
    SBRuntimeInput::Map(Context, IA_Sprint, EKeys::LeftShift);
    SBRuntimeInput::Map(Context, IA_Sprint, EKeys::Gamepad_LeftThumbstick);
    SBRuntimeInput::Map(Context, IA_Interact, EKeys::E);
    SBRuntimeInput::Map(Context, IA_Interact, EKeys::Gamepad_FaceButton_Left);
    SBRuntimeInput::Map(Context, IA_Pickup, EKeys::F);
    SBRuntimeInput::Map(Context, IA_Pickup, EKeys::Gamepad_FaceButton_Top);
    SBRuntimeInput::Map(Context, IA_Heal, EKeys::H);
    SBRuntimeInput::Map(Context, IA_Heal, EKeys::Gamepad_DPad_Up);
    SBRuntimeInput::Map(Context, IA_Fire, EKeys::LeftMouseButton);
    SBRuntimeInput::Map(Context, IA_Fire, EKeys::Gamepad_RightTrigger);
    SBRuntimeInput::Map(Context, IA_Aim, EKeys::RightMouseButton);
    SBRuntimeInput::Map(Context, IA_Aim, EKeys::Gamepad_LeftTrigger);
    SBRuntimeInput::Map(Context, IA_Reload, EKeys::R);
    SBRuntimeInput::Map(Context, IA_Reload, EKeys::Gamepad_FaceButton_Right);
}

void ASBWalkerCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();
    EnsureInput();
    SBRuntimeInput::Apply(this, Context);
}

void ASBWalkerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    EnsureInput();

    if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ASBWalkerCharacter::Input_Move);
        EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ASBWalkerCharacter::Input_Look);
        EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_JumpStart);
        EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ASBWalkerCharacter::Input_JumpStop);
        EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_SprintStart);
        EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &ASBWalkerCharacter::Input_SprintStop);
        EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_Interact);
        EIC->BindAction(IA_Pickup, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_Pickup);
        EIC->BindAction(IA_Heal, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_Heal);
        EIC->BindAction(IA_Fire, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_FireStart);
        EIC->BindAction(IA_Fire, ETriggerEvent::Completed, this, &ASBWalkerCharacter::Input_FireStop);
        EIC->BindAction(IA_Aim, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_AimStart);
        EIC->BindAction(IA_Aim, ETriggerEvent::Completed, this, &ASBWalkerCharacter::Input_AimStop);
        EIC->BindAction(IA_Reload, ETriggerEvent::Started, this, &ASBWalkerCharacter::Input_Reload);
    }
}

void ASBWalkerCharacter::Input_Move(const FInputActionValue& Value)
{
    if (!Controller || Riding || bDead)
    {
        return;
    }
    const FVector2D Axis = Value.Get<FVector2D>();
    const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
}

void ASBWalkerCharacter::Input_Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X);
    AddControllerPitchInput(-Axis.Y);
}

void ASBWalkerCharacter::Input_JumpStart(const FInputActionValue& Value) { if (!Riding && !bDead) { Jump(); } }
void ASBWalkerCharacter::Input_JumpStop(const FInputActionValue& Value) { StopJumping(); }

void ASBWalkerCharacter::Input_SprintStart(const FInputActionValue& Value)
{
    bSprinting = true;
    GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

void ASBWalkerCharacter::Input_SprintStop(const FInputActionValue& Value)
{
    bSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ASBWalkerCharacter::Input_Interact(const FInputActionValue& Value)
{
    if (Riding)
    {
        return;     // utarna gaadi khud sambhalti hai (wahan bhi E)
    }
    ASBRideable* Best = nullptr;
    float BestDist = InteractRange;
    for (TActorIterator<ASBRideable> It(GetWorld()); It; ++It)
    {
        const float Dist = FVector::Dist(It->GetActorLocation(), GetActorLocation());
        if (Dist < BestDist && !It->HasRider())
        {
            BestDist = Dist;
            Best = *It;
        }
    }
    if (Best)
    {
        Best->Mount(this);
    }
}

void ASBWalkerCharacter::SetRiding(ASBRideable* Vehicle)
{
    Riding = Vehicle;
    if (Vehicle)
    {
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PlayLoop(AnimIdle);
        ApplySitPose();
    }
    else
    {
        if (SitMesh) { SitMesh->SetVisibility(false); }
        GetMesh()->SetVisibility(true);
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    }
}

void ASBWalkerCharacter::ApplySitPose()
{
    if (EnsurePoseMesh()) { PoseSit(0.0f); }
}

bool ASBWalkerCharacter::EnsurePoseMesh()
{
    // Bandit pack mein baithne/tairne ki animation nahi hai: model ki ek nakal (poseable mesh) bana kar haddiyan mod do
    if (!GetMesh()->GetSkeletalMeshAsset())
    {
        return false;
    }
    if (!SitMesh)
    {
        SitMesh = NewObject<UPoseableMeshComponent>(this, TEXT("SitMesh"));
        SitMesh->SetupAttachment(GetCapsuleComponent());
        SitMesh->RegisterComponent();
    }
    SitMesh->SetSkinnedAssetAndUpdate(GetMesh()->GetSkeletalMeshAsset());
    SitMesh->SetRelativeTransform(GetMesh()->GetRelativeTransform());
    SitMesh->SetVisibility(true);
    SitMesh->SetHiddenInGame(false);
    for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i) { SitMesh->SetMaterial(i, GetMesh()->GetMaterial(i)); }
    GetMesh()->SetVisibility(false);
    return true;
}

void ASBWalkerCharacter::UpdateSwimPose(float Dt)
{
    if (!bSwimPose)
    {
        PlayLoop(AnimIdle);
        GetMesh()->SetPlayRate(1.0f);
        if (!EnsurePoseMesh()) { return; }
        bSwimPose = true;
        SwimBlend = 0.0f;
    }
    const float Speed = GetVelocity().Size2D();
    SwimBlend = FMath::FInterpTo(SwimBlend, FMath::Clamp(Speed / FMath::Max(SwimSpeed * 0.6f, 1.0f), 0.0f, 1.0f), Dt, 3.0f);
    SwimPhase += Dt * (2.2f + 3.0f * SwimBlend);                 // haath ka chakkar (rad/s)

    SitMesh->CopyPoseFromSkeletalComponent(GetMesh());
    auto Bend = [this](const FName Bone, float Deg)
    {
        const FRotator Old = SitMesh->GetBoneRotationByName(Bone, EBoneSpaces::ComponentSpace);
        const FQuat Delta(FVector::XAxisVector, FMath::DegreesToRadians(Deg));
        SitMesh->SetBoneRotationByName(Bone, (Delta * Old.Quaternion()).Rotator(), EBoneSpaces::ComponentSpace);
    };
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const TCHAR* S = Side == 0 ? TEXT("l") : TEXT("r");
        const float Ph = SwimPhase + (Side == 0 ? 0.0f : PI);
        // ruke hue: haath aage halke-halke (paani kaatna); chalte hue: poora gol chakkar (freestyle)
        const float Tread = -55.0f + 25.0f * FMath::Sin(Ph);
        const float Crawl = FMath::RadiansToDegrees(FMath::Fmod(Ph, 2.0f * PI));
        Bend(FName(*FString::Printf(TEXT("upperarm_%s"), S)), SwimArmSign * FMath::Lerp(-Tread, Crawl, SwimBlend));
        Bend(FName(*FString::Printf(TEXT("lowerarm_%s"), S)), SwimArmSign * (15.0f + 15.0f * FMath::Sin(Ph)));
        const float Kick = FMath::Sin(SwimPhase * 2.6f + (Side == 0 ? 0.0f : PI));
        Bend(FName(*FString::Printf(TEXT("thigh_%s"), S)), FMath::Lerp(10.0f * Kick, 16.0f * Kick, SwimBlend));
        Bend(FName(*FString::Printf(TEXT("calf_%s"), S)), -(12.0f + 10.0f * Kick));
    }
    // poori body jhukao (kamar ke paas se), aur thoda upar taaki peeth paani ki satah par rahe
    const FTransform Base = GetMesh()->GetRelativeTransform();
    const float TiltDeg = FMath::Lerp(18.0f, SwimTiltDeg, SwimBlend);
    const FQuat Tilt(FVector::YAxisVector, FMath::DegreesToRadians(TiltDeg));
    const FVector Hip = Base.GetLocation() + FVector(0.0f, 0.0f, 95.0f);
    const float Bob = 3.0f * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.0f);
    SitMesh->SetRelativeLocationAndRotation(Hip + Tilt.RotateVector(FVector(0.0f, 0.0f, -95.0f)) + FVector(0.0f, 0.0f, 44.0f * SwimBlend + Bob),
        Tilt * Base.GetRotation());
}

void ASBWalkerCharacter::EndSwimPose()
{
    bSwimPose = false;
    if (SitMesh) { SitMesh->SetVisibility(false); SitMesh->SetRelativeTransform(GetMesh()->GetRelativeTransform()); }
    GetMesh()->SetVisibility(true);
}

void ASBWalkerCharacter::PoseSit(float PedalDeg)
{
    if (!SitMesh) { return; }
    SitMesh->CopyPoseFromSkeletalComponent(GetMesh());
    auto Bend = [this](const FName Bone, float Deg)
    {
        const FRotator Old = SitMesh->GetBoneRotationByName(Bone, EBoneSpaces::ComponentSpace);
        const FQuat Delta(FVector::XAxisVector, FMath::DegreesToRadians(Deg));
        SitMesh->SetBoneRotationByName(Bone, (Delta * Old.Quaternion()).Rotator(), EBoneSpaces::ComponentSpace);
    };
    // gaadi apna pose de sakti hai (cycle: seedha baithna, pair pedal par)
    const bool bOwn = Riding && Riding->RiderThigh != 0.0f;
    const float Thigh = bOwn ? Riding->RiderThigh : SitThigh;
    const float Calf = bOwn ? Riding->RiderCalf : SitCalf;
    const float UpperArm = bOwn ? Riding->RiderUpperArm : SitUpperArm;
    const float LowerArm = bOwn ? Riding->RiderLowerArm : SitLowerArm;
    const bool bPedal = Riding && Riding->bPedal;
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const TCHAR* S = Side == 0 ? TEXT("l") : TEXT("r");
        // pedal: dono pair aadhe chakkar ke fark par upar-neeche
        const float P = bPedal ? FMath::Sin(FMath::DegreesToRadians(PedalDeg) + (Side == 0 ? 0.0f : PI)) : 0.0f;
        Bend(FName(*FString::Printf(TEXT("thigh_%s"), S)), Thigh + 18.0f * P);
        Bend(FName(*FString::Printf(TEXT("calf_%s"), S)), Calf - 22.0f * P);
        Bend(FName(*FString::Printf(TEXT("upperarm_%s"), S)), UpperArm);
        Bend(FName(*FString::Printf(TEXT("lowerarm_%s"), S)), LowerArm);
    }
    LastPedal = PedalDeg;
}

void ASBWalkerCharacter::PlayLoop(UAnimSequence* Anim)
{
    if (Anim && Anim != CurrentAnim && GetMesh()->GetSkeletalMeshAsset())
    {
        CurrentAnim = Anim;
        bLocoPlaying = false;
        GetMesh()->PlayAnimation(Anim, true);
    }
}

void ASBWalkerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bDead)
    {
        return;                                   // ragdoll: kuch nahi
    }
    UpdateGun(DeltaSeconds);
    UpdateFacing(DeltaSeconds);
    // boost: dheere-dheere health bharta hai, khud ghat-ta hai
    if (Boost > 0.0f)
    {
        Boost = FMath::Max(0.0f, Boost - 1.2f * DeltaSeconds);
        if (Health < MaxHealth) { Health = FMath::Min(MaxHealth, Health + (Boost > 60.0f ? 1.5f : 0.8f) * DeltaSeconds); }
    }

    // tairna: samundar ki satah par sir bahar, kinare par zameen mile to wapas chalna
    UCharacterMovementComponent* Mv = GetCharacterMovement();
    if (!Riding && Mv->MovementMode != MOVE_None)
    {
        const FVector L = GetActorLocation();
        const float SwimZ = SeaLevelZ - 45.0f;                      // capsule ka beech: kandhe paani mein
        const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        // gehra paani (pair 1.3 m se neeche) = tairo; 1.05 m se kam gehra mile tabhi wapas chalo (beech mein jhoolna band)
        if (!bSwimming && (L.Z - Half) < SeaLevelZ - 130.0f && (Mv->MovementMode == MOVE_Falling || Mv->MovementMode == MOVE_Walking))
        {
            bSwimming = true;
            Mv->SetMovementMode(MOVE_Flying);
            Mv->Velocity = FVector(Mv->Velocity.X * 0.3f, Mv->Velocity.Y * 0.3f, 0.0f);
            Mv->MaxFlySpeed = SwimSpeed;
            Mv->BrakingDecelerationFlying = 700.0f;
        }
        if (bSwimming)
        {
            SetActorLocation(FVector(L.X, L.Y, FMath::FInterpTo(L.Z, SwimZ, DeltaSeconds, 3.0f)));
            FHitResult Hit;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(SBSwimGround), false, this);
            if (GetWorld()->LineTraceSingleByChannel(Hit, L, L - FVector(0, 0, Half + 140.0f), ECC_Visibility, Q)
                && Hit.ImpactPoint.Z > SeaLevelZ - 105.0f)
            {
                bSwimming = false;                                   // pair zameen par: chalo
                Mv->SetMovementMode(MOVE_Walking);
                SetActorLocation(FVector(L.X, L.Y, Hit.ImpactPoint.Z + Half + 2.0f));
            }
        }
    }
    if (bSwimming && !Riding) { UpdateSwimPose(DeltaSeconds); return; }
    // mukka: haath aage (poseable nakal par), baaki body normal animation
    if (PunchLeft > 0.0f && !Riding)
    {
        PunchLeft -= DeltaSeconds;
        if (!bPunchPose) { bPunchPose = EnsurePoseMesh(); }
        if (bPunchPose)
        {
            SitMesh->SetRelativeTransform(GetMesh()->GetRelativeTransform());
            SitMesh->CopyPoseFromSkeletalComponent(GetMesh());
            const float K = FMath::Sin(FMath::Clamp(1.0f - PunchLeft / 0.28f, 0.0f, 1.0f) * PI);   // 0 -> 1 -> 0
            auto Bend = [this](const TCHAR* Bone, float Deg)
            {
                const FName B(Bone);
                const FRotator Old = SitMesh->GetBoneRotationByName(B, EBoneSpaces::ComponentSpace);
                SitMesh->SetBoneRotationByName(B, (FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Deg)) * Old.Quaternion()).Rotator(), EBoneSpaces::ComponentSpace);
            };
            const TCHAR* Hit = PunchSide ? TEXT("upperarm_r") : TEXT("upperarm_l");
            const TCHAR* HitLow = PunchSide ? TEXT("lowerarm_r") : TEXT("lowerarm_l");
            const TCHAR* Guard = PunchSide ? TEXT("upperarm_l") : TEXT("upperarm_r");
            const TCHAR* GuardLow = PunchSide ? TEXT("lowerarm_l") : TEXT("lowerarm_r");
            Bend(Hit, 85.0f * K + 30.0f);
            Bend(HitLow, 40.0f * (1.0f - K));
            Bend(Guard, 45.0f);
            Bend(GuardLow, 75.0f);
        }
    }
    else if (bPunchPose)
    {
        bPunchPose = false;
        EndSwimPose();
    }
    if (bSwimPose) { EndSwimPose(); }
    if (Riding)
    {
        // cycle: pedal ghoomte hi pair hilao (sirf jab kona badla ho)
        if (Riding->bPedal && SitMesh && FMath::Abs(Riding->GetPedalAngle() - LastPedal) > 2.0f)
        {
            PoseSit(Riding->GetPedalAngle());
        }
        return;
    }
    // hawa mein: koodne/girne ki animation (chhoti seedhi/patthar se 0.15 s se kam girna ho to nahi)
    if (GetCharacterMovement()->IsFalling())
    {
        AirTime += DeltaSeconds;
        const bool bJumped = GetVelocity().Z > 150.0f;
        if (bJumped && AirTime < 0.1f && AnimJumpStart && CurrentAnim != AnimJumpStart)
        {
            CurrentAnim = AnimJumpStart;
            bLocoPlaying = false;
            GetMesh()->PlayAnimation(AnimJumpStart, false);
            GetMesh()->SetPlayRate(1.0f);
            JumpStartLeft = AnimJumpStart->GetPlayLength();
        }
        JumpStartLeft -= DeltaSeconds;
        if (CurrentAnim == AnimJumpStart && JumpStartLeft > 0.0f) { return; }
        const bool bRealFall = AirTime > 0.3f && GetVelocity().Z < -250.0f;    // dhalaan par 1-2 frame hawa = girna nahi
        if ((bRealFall || CurrentAnim == AnimJumpStart) && AnimFall)
        {
            PlayLoop(AnimFall);
            GetMesh()->SetPlayRate(1.0f);
            return;
        }
    }
    else
    {
        AirTime = 0.0f;
    }
    const float Speed = GetVelocity().Size2D();
    if (LocoBS)
    {
        // ek hi blend space: raftaar badalte hi idle/walk/run aapas mein mil jaate hain
        if (!bLocoPlaying)
        {
            GetMesh()->PlayAnimation(LocoBS, true);
            bLocoPlaying = true;
            CurrentAnim = nullptr;
        }
        if (UAnimSingleNodeInstance* SI = GetMesh()->GetSingleNodeInstance())
        {
            SI->SetBlendSpacePosition(FVector(Speed, 0.0f, 0.0f));
            SI->SetPlayRate(bBackpedal ? -1.0f : 1.0f);
        }
        return;
    }
    // (purana tarika, agar blend space na mile) animation ki apni raftaar: walk ~165, run ~375 cm/s
    if (Speed < 20.0f)
    {
        PlayLoop(AnimIdle);
        GetMesh()->SetPlayRate(1.0f);
    }
    else if (Speed < (WalkSpeed + RunSpeed) * 0.5f && AnimWalk)
    {
        PlayLoop(AnimWalk);
        GetMesh()->SetPlayRate(FMath::Clamp(Speed / 165.0f, 0.6f, 1.8f));
    }
    else
    {
        PlayLoop(AnimRun ? AnimRun.Get() : AnimWalk.Get());
        GetMesh()->SetPlayRate(FMath::Clamp(Speed / 375.0f, 0.7f, 1.6f));
    }
}

bool ASBWalkerCharacter::RebuildBlendSpace(UBlendSpace* BlendSpace)
{
#if WITH_EDITOR
    if (!BlendSpace) { return false; }
    BlendSpace->Modify();
    BlendSpace->ValidateSampleData();
    BlendSpace->ResampleData();
    BlendSpace->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

void ASBWalkerCharacter::UpdateFacing(float DeltaSeconds)
{
    UCharacterMovementComponent* Mv = GetCharacterMovement();
    const bool bShooter = bShooterFacing && IsPlayerControlled() && !Riding && !bSwimming;
    const float Speed = GetVelocity().Size2D();
    float Target = 0.0f;
    bBackpedal = false;
    if (bShooter)
    {
        // body camera ki taraf mudti hai (dheere, 540 deg/s); pair chalne ki disha mein
        Mv->bOrientRotationToMovement = false;
        Mv->bUseControllerDesiredRotation = Speed > 10.0f;
        if (Speed > 10.0f)
        {
            const FVector V = GetVelocity().GetSafeNormal2D();
            const float A = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(V, GetActorRightVector()), FVector::DotProduct(V, GetActorForwardVector())));
            bBackpedal = FMath::Abs(A) > 100.0f;                  // S: peeche ki taraf ulte kadam
            Target = bBackpedal ? A - 180.0f * FMath::Sign(A) : A;
        }
    }
    else
    {
        Mv->bUseControllerDesiredRotation = false;
    }
    MeshYawOffset = FMath::FInterpTo(MeshYawOffset, Target, DeltaSeconds, 9.0f);
    GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f + MeshYawOffset, 0.0f));
}

// ---------------------------------------------------------------- LOOT / INVENTORY
void ASBWalkerCharacter::ShowMessage(const FString& Text)
{
    LastMessage = Text;
    MessageTime = FPlatformTime::Seconds();
}

ASBLootPickup* ASBWalkerCharacter::FindNearestLoot() const
{
    ASBLootPickup* Best = nullptr;
    float BestD = PickupRange;
    const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    for (TActorIterator<ASBLootPickup> It(GetWorld()); It; ++It)
    {
        const FVector L = It->GetActorLocation();
        if (FMath::Abs(L.Z - Feet.Z) > 150.0f) { continue; }          // upar/neeche ki manzil nahi
        const float D = FVector::Dist2D(L, Feet);
        if (D < BestD) { BestD = D; Best = *It; }
    }
    return Best;
}

bool ASBWalkerCharacter::PickUp(ASBLootPickup* Loot)
{
    if (!Loot) { return false; }
    const FString Name = Loot->DisplayName();
    auto TakeCount = [this, Loot](int32& Have, int32 Cap) -> bool
    {
        const int32 Room = Cap - Have;
        if (Room <= 0) { ShowMessage(TEXT("Not enough space - find a bigger bag")); return false; }
        const int32 Take = FMath::Min(Room, Loot->Amount);
        Have += Take;
        Loot->Amount -= Take;
        return true;
    };
    auto TakeGear = [this, Loot](int32& Have) -> bool
    {
        if (Have >= Loot->Level) { ShowMessage(FString::Printf(TEXT("You already have Lv.%d"), Have)); return false; }
        Have = Loot->Level;
        Loot->Amount = 0;
        return true;
    };
    bool bOk = false;
    switch (Loot->Item)
    {
    case ESBItem::Mac10:
        if (bHasMac10) { ShowMessage(TEXT("You already have a MAC-10")); return false; }
        bHasMac10 = true; Loot->Amount = 0; bOk = true;
        { const int32 Load = FMath::Min(MagSize - Mag, Ammo); Mag += Load; Ammo -= Load; }   // goli ho to turant bhari
        break;
    case ESBItem::Ammo:
        bOk = TakeCount(Ammo, AmmoCap());
        if (bOk && bHasMac10 && Mag == 0) { StartReload(); }
        break;
    case ESBItem::Helmet:      bOk = TakeGear(HelmetLv); break;
    case ESBItem::Vest:        bOk = TakeGear(VestLv); break;
    case ESBItem::Bag:         bOk = TakeGear(BagLv); break;
    case ESBItem::Bandage:     bOk = TakeCount(Bandages, MedCap()); break;
    case ESBItem::FirstAid:    bOk = TakeCount(FirstAids, MedCap()); break;
    case ESBItem::EnergyDrink: bOk = TakeCount(Drinks, MedCap()); break;
    }
    if (!bOk) { return false; }
    ShowMessage(FString::Printf(TEXT("Picked up %s"), *Name));
    if (Loot->Amount <= 0) { Loot->Destroy(); }
    return true;
}

void ASBWalkerCharacter::UseMed()
{
    if (Health < 75.0f && FirstAids > 0)       { --FirstAids; Health = FMath::Max(Health, 75.0f); ShowMessage(TEXT("Used First Aid Kit")); }
    else if (Health < 75.0f && Bandages > 0)   { --Bandages; Health = FMath::Min(75.0f, Health + 15.0f); ShowMessage(TEXT("Used Bandage")); }
    else if (Boost < 90.0f && Drinks > 0)      { --Drinks; Boost = FMath::Min(100.0f, Boost + 40.0f); ShowMessage(TEXT("Drank Energy Drink")); }
    else if (FirstAids + Bandages + Drinks == 0) { ShowMessage(TEXT("No meds - search the houses")); }
    else                                       { ShowMessage(TEXT("You don't need healing right now")); }
}

void ASBWalkerCharacter::Input_Pickup(const FInputActionValue& Value)
{
    if (!Riding) { PickUp(FindNearestLoot()); }
}

void ASBWalkerCharacter::Input_Heal(const FInputActionValue& Value)
{
    UseMed();
}

// ---------------------------------------------------------------- LADAI
bool ASBWalkerCharacter::CanPunch() const
{
    return !bDead && !bHasMac10 && !Riding && !bSwimming && GetWorld()->GetTimeSeconds() >= NextPunchTime;
}

bool ASBWalkerCharacter::Punch()
{
    if (!CanPunch()) { return false; }
    const double Now = GetWorld()->GetTimeSeconds();
    NextPunchTime = Now + 0.55;
    PunchLeft = 0.28f;
    PunchSide = 1 - PunchSide;                                     // baari-baari dayan/baayan
    // khiladi: jidhar camera dekh raha udhar mukka
    FVector Fwd = GetActorForwardVector();
    if (IsPlayerControlled() && Controller)
    {
        Fwd = FRotator(0.0f, Controller->GetControlRotation().Yaw, 0.0f).Vector();
        SetActorRotation(Fwd.Rotation());
    }
    const FVector Start = GetActorLocation() + FVector(0, 0, 45.0f);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBPunch), false, this);
    TArray<FHitResult> Hits;
    GetWorld()->SweepMultiByObjectType(Hits, Start, Start + Fwd * PunchRange, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(45.0f), Q);
    for (const FHitResult& H : Hits)
    {
        ASBWalkerCharacter* Victim = Cast<ASBWalkerCharacter>(H.GetActor());
        if (!Victim) { if (ASBRideable* V = Cast<ASBRideable>(H.GetActor())) { Victim = V->GetRider(); } }
        if (!Victim || Victim == this || Victim->IsDead()) { continue; }
        Victim->ReceiveHit(PunchDamage, false, this);
        Victim->LaunchCharacter(Fwd * 250.0f + FVector(0, 0, 80.0f), false, false);
        HitMarkerTime = FPlatformTime::Seconds();
        bLastHitHead = false;
        bLastHitKill = Victim->IsDead();
        if (ReloadSound) { UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, H.ImpactPoint, 0.8f, 0.6f); }
        return true;
    }
    return false;
}

void ASBWalkerCharacter::Input_FireStart(const FInputActionValue& Value)
{
    bWantFire = true;
    if (!bHasMac10) { Punch(); return; }
    if (!bDead && bHasMac10 && Mag == 0 && !IsReloading())
    {
        if (Ammo > 0) { StartReload(); } else { ShowMessage(TEXT("No ammo - search the houses")); }
    }
}
void ASBWalkerCharacter::Input_FireStop(const FInputActionValue& Value) { bWantFire = false; }
void ASBWalkerCharacter::Input_AimStart(const FInputActionValue& Value) { bAiming = bHasMac10 && !Riding && !bDead; }
void ASBWalkerCharacter::Input_AimStop(const FInputActionValue& Value) { bAiming = false; }
void ASBWalkerCharacter::Input_Reload(const FInputActionValue& Value) { StartReload(); }

bool ASBWalkerCharacter::CanFire() const
{
    return bHasMac10 && !bDead && !Riding && !bSwimming && Mag > 0 && ReloadLeft <= 0.0f
        && GetWorld()->GetTimeSeconds() >= NextFireTime;
}

float ASBWalkerCharacter::CurrentSpread() const
{
    float S = bAiming ? 0.45f : 2.0f;
    if (GetVelocity().Size2D() > 60.0f) { S += bAiming ? 0.8f : 1.5f; }
    if (GetCharacterMovement()->IsFalling()) { S += 4.0f; }
    return S + Bloom;
}

FVector ASBWalkerCharacter::MuzzleLocation() const
{
    if (GunMesh && GunMesh->IsVisible()) { return GunMesh->GetComponentLocation(); }
    return GetActorLocation() + GetActorForwardVector() * 40.0f + FVector(0, 0, 40.0f);
}

void ASBWalkerCharacter::StartReload()
{
    if (!bHasMac10 || bDead || Mag >= MagSize || Ammo <= 0 || ReloadLeft > 0.0f) { return; }
    ReloadLeft = ReloadTime;
    if (ReloadSound) { UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, GetActorLocation(), 0.7f); }
}

bool ASBWalkerCharacter::FireShot(const FVector& Start, const FVector& Dir)
{
    if (!CanFire()) { return false; }
    UWorld* World = GetWorld();
    const double Now = World->GetTimeSeconds();
    --Mag;
    LastShotTime = Now;
    NextFireTime = Now + FireInterval;
    Bloom = FMath::Min(Bloom + 0.28f, 2.6f);
    FlashLeft = 0.05f;
    if (MuzzleLight) { MuzzleLight->SetVisibility(true); }
    if (ShotSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, ShotSound, MuzzleLocation(), IsPlayerControlled() ? 0.5f : 0.9f, FMath::FRandRange(1.05f, 1.2f));
    }
    ASBMatchDirector* Director = ASBMatchDirector::Get(World);
    if (Director) { Director->ReportNoise(this, GetActorLocation()); }

    // goli: deewar / ped / insaan (capsule) jo pehle aaye
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SBShot), false, this);
    FCollisionObjectQueryParams Obj;
    Obj.AddObjectTypesToQuery(ECC_WorldStatic);
    Obj.AddObjectTypesToQuery(ECC_WorldDynamic);
    Obj.AddObjectTypesToQuery(ECC_Pawn);
    const FVector End = Start + Dir * GunRange;
    const bool bHit = World->LineTraceSingleByObjectType(Hit, Start, End, Obj, Q);
    if (Director) { Director->AddTracer(MuzzleLocation(), bHit ? Hit.ImpactPoint : End); }
    if (!bHit) { return false; }

    ASBWalkerCharacter* Victim = Cast<ASBWalkerCharacter>(Hit.GetActor());
    float Scale = 1.0f;
    if (!Victim)
    {
        if (ASBRideable* V = Cast<ASBRideable>(Hit.GetActor())) { Victim = V->GetRider(); Scale = 0.6f; }   // gaadi par baitha: kam lagti
    }
    if (!Victim || Victim == this || Victim->IsDead()) { return false; }
    const float Top = Victim->GetActorLocation().Z + Victim->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const bool bHead = Scale == 1.0f && Hit.ImpactPoint.Z > Top - 26.0f;
    float Damage = BodyDamage * Scale * (bHead ? HeadMultiplier : 1.0f);
    if (Hit.Distance > 4000.0f) { Damage *= 0.75f; }                 // door se kam
    Victim->ReceiveHit(Damage, bHead, this);
    HitMarkerTime = FPlatformTime::Seconds();
    bLastHitHead = bHead;
    bLastHitKill = Victim->IsDead();
    return true;
}

void ASBWalkerCharacter::ReceiveHit(float Damage, bool bHead, ASBWalkerCharacter* From)
{
    if (bDead) { return; }
    if (ASBShipDrop::IsWarmup(GetWorld())) { DamagedTime = FPlatformTime::Seconds(); return; }   // island par sirf practice
    static const float Cut[4] = { 0.0f, 0.30f, 0.40f, 0.55f };       // Lv.1/2/3 kitna bachata hai
    Damage *= 1.0f - Cut[FMath::Clamp(bHead ? HelmetLv : VestLv, 0, 3)];
    Health -= Damage;
    DamagedTime = FPlatformTime::Seconds();
    if (From)
    {
        DamageFrom = From->GetActorLocation();
        LastAttacker = From;
        LastAttackedTime = GetWorld()->GetTimeSeconds();
    }
    if (Health <= 0.0f) { Die(From); return; }
    OnDamaged(From);
}

void ASBWalkerCharacter::Die(ASBWalkerCharacter* Killer)
{
    if (bDead) { return; }
    if (Riding) { Riding->Dismount(); }
    bDead = true;
    Health = 0.0f;
    bWantFire = false;
    bAiming = false;
    ReloadLeft = 0.0f;
    if (GunMesh) { GunMesh->SetVisibility(false); }
    if (MuzzleLight) { MuzzleLight->SetVisibility(false); }
    DropLoot();

    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // ragdoll (Man pack mein physics asset hai)
    USkeletalMeshComponent* Body = GetMesh();
    Body->SetCollisionProfileName(TEXT("Ragdoll"));
    Body->SetAllBodiesSimulatePhysics(true);
    Body->SetSimulatePhysics(true);
    Body->WakeAllRigidBodies();
    if (Killer) { Body->AddImpulse((GetActorLocation() - Killer->GetActorLocation()).GetSafeNormal() * 3000.0f, NAME_None, true); }

    if (Killer && Killer != this) { ++Killer->Kills; }
    if (ASBMatchDirector* Director = ASBMatchDirector::Get(GetWorld())) { Director->ReportKill(Killer, this); }
    if (APlayerController* PC = Cast<APlayerController>(GetController())) { PC->SetIgnoreMoveInput(true); }
    else { SetLifeSpan(90.0f); }
}

void ASBWalkerCharacter::DropLoot()
{
    // jo tha wo zameen par (dusre utha sakein)
    UWorld* World = GetWorld();
    const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 2.0f);
    int32 Slot = 0;
    auto Drop = [&](ESBItem Item, int32 Level, int32 Amount)
    {
        if (Amount <= 0 || Level <= 0) { return; }
        const float A = Slot++ * 50.0f;
        FVector At = Feet + FVector(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)), 0.0f) * 70.0f;
        FHitResult H;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(SBDrop), false, this);
        if (World->LineTraceSingleByChannel(H, At + FVector(0, 0, 100), At - FVector(0, 0, 200), ECC_Visibility, Q)) { At = H.ImpactPoint + FVector(0, 0, 1); }
        FActorSpawnParameters P;
        P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (ASBLootPickup* L = World->SpawnActor<ASBLootPickup>(ASBLootPickup::StaticClass(), At, FRotator(0, A, 0), P)) { L->Setup(Item, Level, Amount); }
    };
    if (bHasMac10) { Drop(ESBItem::Mac10, 1, 1); }
    Drop(ESBItem::Ammo, 1, Ammo + Mag);
    Drop(ESBItem::Helmet, HelmetLv, 1);
    Drop(ESBItem::Vest, VestLv, 1);
    Drop(ESBItem::Bag, BagLv, 1);
    Drop(ESBItem::FirstAid, 1, FirstAids);
    Drop(ESBItem::Bandage, 1, Bandages);
    Drop(ESBItem::EnergyDrink, 1, Drinks);
    bHasMac10 = false;
    Ammo = Mag = HelmetLv = VestLv = BagLv = FirstAids = Bandages = Drinks = 0;
}

void ASBWalkerCharacter::UpdateGun(float DeltaSeconds)
{
    Bloom = FMath::Max(0.0f, Bloom - 5.0f * DeltaSeconds);
    if (FlashLeft > 0.0f)
    {
        FlashLeft -= DeltaSeconds;
        if (FlashLeft <= 0.0f && MuzzleLight) { MuzzleLight->SetVisibility(false); }
    }
    if (ReloadLeft > 0.0f)
    {
        ReloadLeft -= DeltaSeconds;
        if (ReloadLeft <= 0.0f)
        {
            const int32 Load = FMath::Min(MagSize - Mag, Ammo);
            Mag += Load;
            Ammo -= Load;
            ReloadLeft = 0.0f;
        }
    }
    if (GunMesh)
    {
        const bool bShow = bHasMac10 && !Riding;
        if (GunMesh->IsVisible() != bShow) { GunMesh->SetVisibility(bShow); }
        GunMesh->SetRelativeLocationAndRotation(GunOffset, GunRotation);
    }

    // khiladi: nishana (RMB) + goli (LMB)
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) { return; }
    if (!bHasMac10 || Riding) { bAiming = false; }
    const bool bCombat = bHasMac10 && !Riding && !bSwimming && (bAiming || bWantFire);
    bUseControllerRotationYaw = bCombat;                       // goli chalate waqt munh nishane ki taraf
    GetCharacterMovement()->bOrientRotationToMovement = !bCombat && !(bShooterFacing && IsPlayerControlled() && !Riding && !bSwimming);
    if (FollowCamera) { FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, bAiming ? 55.0f : 90.0f, DeltaSeconds, 12.0f)); }
    if (CameraBoom) { CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, bAiming ? 190.0f : 360.0f, DeltaSeconds, 12.0f); }
    if (bWantFire && CanFire())
    {
        FVector CamLoc;
        FRotator CamRot;
        PC->GetPlayerViewPoint(CamLoc, CamRot);
        const FVector Fwd = CamRot.Vector();
        const float Along = FMath::Max(0.0f, FVector::DotProduct(GetActorLocation() - CamLoc, Fwd));
        const FVector Dir = FMath::VRandCone(Fwd, FMath::DegreesToRadians(CurrentSpread()));
        FireShot(CamLoc + Fwd * Along, Dir);
        // recoil: nishana thoda upar
        PC->SetControlRotation(PC->GetControlRotation() + FRotator(bAiming ? 0.22f : 0.35f, FMath::FRandRange(-0.12f, 0.12f), 0.0f));
    }
}
