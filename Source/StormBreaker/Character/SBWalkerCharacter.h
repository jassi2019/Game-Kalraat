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
class UPoseableMeshComponent;
struct FInputActionValue;

/**
 * Halka, khelne layak khiladi (third person).
 * Controls: WASD chalna, mouse dekhna, Space kudna, Shift daudna, E gaadi/bike mein baithna-utarna.
 * Model aur animation "Man" pack se (UE4 mannequin skeleton). Female model aane par profile se chuna jaayega.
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

    // ----- HUD ke liye (combat system aane tak simple values) -----
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Stats")
    float Health = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Stats")
    float MaxHealth = 100.0f;

    /** 0-100: energy drink / painkiller wala boost (BGMI jaisa). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Stats")
    float Boost = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Stats")
    int32 Kills = 0;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath BodyMesh = FSoftObjectPath(TEXT("/Game/Man/Mesh/Full/SK_Man_Full_03.SK_Man_Full_03"));

    /** Female model (khaali = male hi dikhega). Login mein Female chuna ho to ye lagta hai. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath FemaleBodyMesh;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath IdleAnim = FSoftObjectPath(TEXT("/Game/Man/Demo/Animations/ThirdPersonIdle.ThirdPersonIdle"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath WalkAnim = FSoftObjectPath(TEXT("/Game/Man/Demo/Animations/ThirdPersonWalk.ThirdPersonWalk"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath RunAnim = FSoftObjectPath(TEXT("/Game/Man/Demo/Animations/ThirdPersonRun.ThirdPersonRun"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Move")
    float WalkSpeed = 190.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Move")
    float RunSpeed = 450.0f;

    /** Gaadi par baithne ki mudra (degree, component space X-aksh ke ird-gird). Play mein badal kar dekh sakte hain. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sit")
    float SitThigh = 80.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sit")
    float SitCalf = -85.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sit")
    float SitUpperArm = 40.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sit")
    float SitLowerArm = 20.0f;

    /** Mudra dobara lagao (test ke liye). */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Sit")
    void ApplySitPose();

    /** Baithe hue pose ki haddiyan; PedalDeg = cycle ke pedal ka kona. */
    void PoseSit(float PedalDeg);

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

    UPROPERTY(Transient)
    TObjectPtr<UPoseableMeshComponent> SitMesh = nullptr;

    bool bSprinting = false;
    float LastPedal = -1000.0f;
};
