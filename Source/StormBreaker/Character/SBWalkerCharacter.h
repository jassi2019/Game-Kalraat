// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SBWalkerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UAnimSequence;
class ASBRideable;
struct FInputActionValue;

/**
 * Halka, khelne layak khiladi (third person).
 * Controls: WASD chalna, mouse dekhna, Space kudna, Shift daudna, E gaadi/bike mein baithna-utarna.
 * Model aur animation Bandit pack se (asset na mile to sirf capsule).
 */
UCLASS()
class STORMBREAKER_API ASBWalkerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ASBWalkerCharacter();

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;

    /** Gaadi mein baithte/utarte waqt. */
    void SetRiding(ASBRideable* Vehicle);
    ASBRideable* GetRiding() const { return Riding; }

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath BodyMesh = FSoftObjectPath(TEXT("/Game/Bandit/Skins/BanditNoGun.BanditNoGun"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath IdleAnim = FSoftObjectPath(TEXT("/Game/Bandit/Animations/ThirdPersonIdle.ThirdPersonIdle"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath WalkAnim = FSoftObjectPath(TEXT("/Game/Bandit/Animations/ThirdPersonWalk.ThirdPersonWalk"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath RunAnim = FSoftObjectPath(TEXT("/Game/Bandit/Animations/ThirdPersonRun.ThirdPersonRun"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Move")
    float WalkSpeed = 260.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Move")
    float RunSpeed = 620.0f;

    /** Kitni door tak gaadi dhoondhe (cm). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Move")
    float InteractRange = 450.0f;

protected:
    virtual void BeginPlay() override;

private:
    void EnsureInput();
    void Input_Move(const FInputActionValue& Value);
    void Input_Look(const FInputActionValue& Value);
    void Input_JumpStart(const FInputActionValue& Value);
    void Input_JumpStop(const FInputActionValue& Value);
    void Input_SprintStart(const FInputActionValue& Value);
    void Input_SprintStop(const FInputActionValue& Value);
    void Input_Interact(const FInputActionValue& Value);
    void PlayLoop(UAnimSequence* Anim);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> FollowCamera = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> Context = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Move = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Look = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Jump = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Sprint = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Interact = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimIdle = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimWalk = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimRun = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CurrentAnim = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<ASBRideable> Riding = nullptr;

    bool bSprinting = false;
};
