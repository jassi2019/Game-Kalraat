// Copyright StormBreaker Games. All Rights Reserved.

#include "Character/SBWalkerCharacter.h"

#include "Character/SBRuntimeInput.h"
#include "Environment/SBRideable.h"

#include "Animation/AnimSequence.h"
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

ASBWalkerCharacter::ASBWalkerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(38.0f, 92.0f);

    bUseControllerRotationYaw = false;
    UCharacterMovementComponent* Move = GetCharacterMovement();
    Move->bOrientRotationToMovement = true;
    Move->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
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
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodyFinder(TEXT("/Game/Bandit/Skins/BanditNoGun.BanditNoGun"));
    if (BodyFinder.Succeeded())
    {
        GetMesh()->SetSkeletalMeshAsset(BodyFinder.Object);      // model shuru se hi lagao (Play ke beech mein badalne se bachao)
    }
}

void ASBWalkerCharacter::BeginPlay()
{
    Super::BeginPlay();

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
    PlayLoop(AnimIdle);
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

    SBRuntimeInput::MapWASD(Context, IA_Move);
    SBRuntimeInput::Map(Context, IA_Look, EKeys::Mouse2D);
    SBRuntimeInput::Map(Context, IA_Look, EKeys::Gamepad_Right2D);
    SBRuntimeInput::Map(Context, IA_Jump, EKeys::SpaceBar);
    SBRuntimeInput::Map(Context, IA_Jump, EKeys::Gamepad_FaceButton_Bottom);
    SBRuntimeInput::Map(Context, IA_Sprint, EKeys::LeftShift);
    SBRuntimeInput::Map(Context, IA_Sprint, EKeys::Gamepad_LeftThumbstick);
    SBRuntimeInput::Map(Context, IA_Interact, EKeys::E);
    SBRuntimeInput::Map(Context, IA_Interact, EKeys::Gamepad_FaceButton_Left);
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
    }
}

void ASBWalkerCharacter::Input_Move(const FInputActionValue& Value)
{
    if (!Controller || Riding)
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

void ASBWalkerCharacter::Input_JumpStart(const FInputActionValue& Value) { if (!Riding) { Jump(); } }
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
    }
    else
    {
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    }
}

void ASBWalkerCharacter::PlayLoop(UAnimSequence* Anim)
{
    if (Anim && Anim != CurrentAnim && GetMesh()->GetSkeletalMeshAsset())
    {
        CurrentAnim = Anim;
        GetMesh()->PlayAnimation(Anim, true);
    }
}

void ASBWalkerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Riding)
    {
        return;
    }
    const float Speed = GetVelocity().Size2D();
    if (Speed < 20.0f)
    {
        PlayLoop(AnimIdle);
    }
    else if (Speed < (WalkSpeed + RunSpeed) * 0.5f)
    {
        PlayLoop(AnimWalk ? AnimWalk.Get() : AnimRun.Get());
    }
    else
    {
        PlayLoop(AnimRun ? AnimRun.Get() : AnimWalk.Get());
    }
}
