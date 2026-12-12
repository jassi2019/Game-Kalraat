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

    // ----- Inventory (loot) -----
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    bool bHasMac10 = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 Ammo = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 HelmetLv = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 VestLv = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 BagLv = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 Bandages = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 FirstAids = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Inventory")
    int32 Drinks = 0;

    /** Kitna utha sakte ho (bag ke level se badhta hai). */
    int32 AmmoCap() const { return 60 + 60 * BagLv; }
    int32 MedCap() const { return 5 + 5 * BagLv; }

    /** Sabse paas pada loot (HUD "[F] PICK UP" ke liye bhi). */
    class ASBLootPickup* FindNearestLoot() const;

    /** Uthao; false = jagah nahi / behtar pehle se hai. */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Inventory")
    bool PickUp(class ASBLootPickup* Loot);

    /** H: zaroorat ke hisaab se dawai (first-aid / bandage / energy drink). */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Inventory")
    void UseMed();

    /** HUD par chhota sandesh ("Picked up Bandage x3"). */
    void ShowMessage(const FString& Text);
    FString LastMessage;
    double MessageTime = -100.0;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Inventory")
    float PickupRange = 230.0f;

    // ----- Tairna (samundar) -----
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Swim")
    float SeaLevelZ = -400.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Swim")
    float SwimSpeed = 420.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Swim")
    bool bSwimming = false;

    // ----- Ladai (MAC-10) -----
    /** Magazine mein goliyan (Ammo = bag mein bachi). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT|Combat")
    int32 Mag = 0;
    static constexpr int32 MagSize = 30;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float BodyDamage = 19.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float HeadMultiplier = 1.9f;

    /** Do goliyon ke beech (s): ~660 goli/minute. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float FireInterval = 0.09f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float GunRange = 9000.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float ReloadTime = 2.3f;

    /** Bandook haath (hand_r) mein kahan/kaise (test karke set). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    FVector GunOffset = FVector(-2.0f, 4.0f, -1.0f);

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    FRotator GunRotation = FRotator(0.0f, 90.0f, 0.0f);

    /** Kill feed mein naam. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    FString FighterName = TEXT("You");

    bool IsDead() const { return bDead; }
    bool IsAiming() const { return bAiming; }
    bool IsReloading() const { return ReloadLeft > 0.0f; }
    float ReloadProgress() const { return 1.0f - FMath::Clamp(ReloadLeft / FMath::Max(ReloadTime, 0.01f), 0.0f, 1.0f); }
    bool CanFire() const;
    /** Abhi ka faila-pan (degree): chalna/hawa mein/lagataar goli = zyada. */
    float CurrentSpread() const;
    FVector MuzzleLocation() const;

    /** Ek goli Start se Dir ki taraf. true = kisi ko lagi. */
    bool FireShot(const FVector& Start, const FVector& Dir);

    /** Bina bandook: mukka (paas wale ko). true = kisi ko laga. */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Combat")
    bool Punch();
    bool CanPunch() const;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float PunchDamage = 14.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Combat")
    float PunchRange = 170.0f;

    double NextPunchTime = 0.0;
    float PunchLeft = 0.0f;
    bool bPunchPose = false;
    int32 PunchSide = 0;
    void StartReload();
    /** Goli lagi: helmet/vest ke baad health ghatao. */
    void ReceiveHit(float Damage, bool bHead, ASBWalkerCharacter* From);
    void Die(ASBWalkerCharacter* Killer);

    // HUD ke liye
    double HitMarkerTime = -100.0;
    bool bLastHitKill = false;
    bool bLastHitHead = false;
    double DamagedTime = -100.0;
    FVector DamageFrom = FVector::ZeroVector;
    TWeakObjectPtr<ASBWalkerCharacter> LastAttacker;
    double LastAttackedTime = -100.0;
    /** Aakhri goli kab chalayi (minimap par goli ka nishaan). */
    double LastShotTime = -100.0;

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

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Look")
    FSoftObjectPath LocomotionBlendSpace = FSoftObjectPath(TEXT("/Game/Man/Demo/Animations/BS_Locomotion.BS_Locomotion"));

    /** BGMI jaisa: khiladi ka munh camera ki taraf, S = peeche ulte kadam (sirf khiladi, bots nahi). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Move")
    bool bShooterFacing = true;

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
    /** Poseable nakal (baithna/tairna) bana kar asli mesh chhupao. */
    bool EnsurePoseMesh();
    /** Tairne ka pose: body paani par, haath baari-baari ghoomte, pair hilte. */
    void UpdateSwimPose(float Dt);
    void EndSwimPose();
    bool bSwimPose = false;
    float SwimBlend = 0.0f;
    float SwimPhase = 0.0f;

public:
    /** Tairte waqt body kitna jhuke (0 = khada, 1 = leta). Test/tuning ke liye. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Swim")
    float SwimTiltDeg = 70.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Swim")
    float SwimArmSign = 1.0f;
protected:

    /** Baithe hue pose ki haddiyan; PedalDeg = cycle ke pedal ka kona. */
    void PoseSit(float PedalDeg);

    /** Kitni door tak gaadi dhoondhe (cm). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Move")
    float InteractRange = 450.0f;

protected:
    virtual void BeginPlay() override;
    /** Goli lagne par (bot isse hamlawar ko pehchanta hai). */
    virtual void OnDamaged(ASBWalkerCharacter* From) {}
    void DropLoot();
    void UpdateGun(float DeltaSeconds);

    bool bDead = false;
    bool bAiming = false;
    bool bWantFire = false;
    float ReloadLeft = 0.0f;
    double NextFireTime = 0.0;
    float FlashLeft = 0.0f;
    float Bloom = 0.0f;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> GunMesh = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<class UPointLightComponent> MuzzleLight = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<class USoundBase> ShotSound = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<class USoundBase> ReloadSound = nullptr;

private:
    void EnsureInput();
    void Input_Move(const FInputActionValue& Value);
    void Input_Look(const FInputActionValue& Value);
    void Input_JumpStart(const FInputActionValue& Value);
    void Input_JumpStop(const FInputActionValue& Value);
    void Input_SprintStart(const FInputActionValue& Value);
    void Input_SprintStop(const FInputActionValue& Value);
    void Input_Interact(const FInputActionValue& Value);
    void Input_Pickup(const FInputActionValue& Value);
    void Input_Heal(const FInputActionValue& Value);
    void Input_FireStart(const FInputActionValue& Value);
    void Input_FireStop(const FInputActionValue& Value);
    void Input_AimStart(const FInputActionValue& Value);
    void Input_AimStop(const FInputActionValue& Value);
    void Input_Reload(const FInputActionValue& Value);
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
    TObjectPtr<UInputAction> IA_Pickup = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Heal = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Fire = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Aim = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Reload = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimIdle = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimWalk = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimRun = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CurrentAnim = nullptr;

    /** Idle -> walk -> run ek hi blend space mein: raftaar ke hisaab se dheere-dheere badalta hai (jhatka nahi). */
    UPROPERTY(Transient)
    TObjectPtr<class UBlendSpace> LocoBS = nullptr;
    bool bLocoPlaying = false;
    bool bBackpedal = false;
    float MeshYawOffset = 0.0f;
    void UpdateFacing(float DeltaSeconds);
public:
    /** Editor tool: blend space ke samples se uska andar ka grid dobara banao (Python se chalate hain). */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Editor")
    static bool RebuildBlendSpace(class UBlendSpace* BlendSpace);
private:

    /** Koodna: shuru (ek baar) + hawa mein (loop). */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimJumpStart = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> AnimFall = nullptr;

    float AirTime = 0.0f;
    float JumpStartLeft = 0.0f;

    UPROPERTY(Transient)
    TObjectPtr<ASBRideable> Riding = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UPoseableMeshComponent> SitMesh = nullptr;

    bool bSprinting = false;
    float LastPedal = -1000.0f;
};
