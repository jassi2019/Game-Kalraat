// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SBRideable.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UAudioComponent;
class USoundBase;
class UInputAction;
class UInputMappingContext;
class ASBWalkerCharacter;
struct FInputActionValue;

/**
 * Chalane layak gaadi (bike, bail-gaadi). Halki "arcade" chaal: zameen ke saath chipak kar chalti hai,
 * physics engine ki zaroorat nahi (kamzor laptop / mobile ke liye).
 * Controls: W/S aage-peeche, A/D mudna, mouse dekhna, E utarna.
 * Gaadi se jude actors (jaise jote hue bhains) uske saath chalte hain.
 */
UCLASS(Blueprintable)
class STORMBREAKER_API ASBRideable : public APawn
{
    GENERATED_BODY()

public:
    ASBRideable();

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;

    void Mount(ASBWalkerCharacter* Rider);

    UFUNCTION(BlueprintCallable, Category = "KAALRAAT")
    void Dismount();

    /** Test ke liye: sabse paas wale khiladi ko is gaadi par bithao. */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Debug")
    bool DebugMountNearestPlayer();

    /** Test ke liye: jaise W/A/S/D dabaya ho (X = mudna, Y = aage). */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Debug")
    void DebugSetDriveInput(FVector2D Input) { DriveInput = Input; }

    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Debug")
    float GetSpeed() const { return Speed; }
    bool HasRider() const { return Rider != nullptr; }
    ASBWalkerCharacter* GetRider() const { return Rider; }

    /** HUD par dikhne wala naam, jaise "SIDECAR BIKE" / "BULLOCK CART". */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT")
    FString DisplayName = TEXT("VEHICLE");

    /** 0-100 (abhi khatam nahi hota; baad mein fuel system). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT")
    float Fuel = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KAALRAAT")
    TObjectPtr<UStaticMeshComponent> Body = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT")
    TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT")
    TObjectPtr<UCameraComponent> Camera = nullptr;

    /** Sabse tez raftaar (cm/s). Bike ~1800, bail-gaadi ~450. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float MaxSpeed = 1500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float ReverseSpeed = 400.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float Acceleration = 700.0f;

    /** Degree prati second, poori raftaar par. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float TurnRate = 70.0f;

    /** Mesh ka saamna actor ke +X se kitna ghooma hai (degree). Mud kit / bike: 90 (saamna +Y). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float ForwardYawOffset = 90.0f;

    /** Aage-peeche ke pahiyon ki doori ka aadha (cm) - zameen ki dhalaan naapne ke liye. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float HalfLength = 150.0f;

    /** Baithne ki jagah (actor ke hisaab se, cm) aur savaar ka mudaav. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    FVector SeatOffset = FVector(0.0f, 0.0f, 120.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float SeatYaw = 0.0f;

    /** Savaar dikhe ya chhupe (bike: dikhe). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    bool bShowRider = true;

    /** Pahiye: alag mesh, gaadi ke saath ghoomte hain. Offset actor ke hisaab se (scale se pehle wale units). Aksh: local X. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Wheels")
    TArray<TObjectPtr<UStaticMesh>> WheelMeshes;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Wheels")
    TArray<FVector> WheelOffsets;

    /** Pahiye ki trijya (cm, duniya mein) - ghoomne ki raftaar ke liye. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Wheels")
    float WheelRadius = 35.0f;

    /** Engine / gaadi ki awaaz (loop). Raftaar ke saath pitch badhti hai. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sound")
    TObjectPtr<USoundBase> EngineSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sound")
    float IdlePitch = 0.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sound")
    float MaxPitch = 1.9f;

    /** Rukne par bhi awaaz (bike: haan, bail-gaadi: nahi). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Sound")
    bool bSoundWhenIdle = true;

    /** Kitni khadi dhalaan par chadh sakti hai (zameen ki normal ka Z, 0.7 ~ 45 degree). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float MinGroundNormalZ = 0.72f;

    /** Cycle: savaar pedal maarta hai, petrol nahi lagta (HUD par FUEL nahi), engine ki awaaz nahi. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Ride")
    bool bPedal = false;

    /** Is gaadi par savaar ka pose (degree). 0 = character ka apna default (bike jaisa). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Ride")
    float RiderThigh = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Ride")
    float RiderCalf = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Ride")
    float RiderUpperArm = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Ride")
    float RiderLowerArm = 0.0f;

    /** Pahiye ulte ghoomein to -1 (model ka saamna -Y ho tab). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Wheels")
    float WheelSpinSign = 1.0f;

    /** Pedal ka kona (degree), pahiyon ke saath badhta hai. */
    float GetPedalAngle() const { return PedalAngle; }

    /** Samundar ki satah (Z, cm). Isse neeche/barabar zameen = paani: gaadi aage nahi jaayegi. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Ride")
    float SeaLevelZ = -400.0f;

protected:
    virtual void BeginPlay() override;

private:
    void EnsureInput();
    void Input_Drive(const FInputActionValue& Value);
    void Input_DriveStop(const FInputActionValue& Value);
    void Input_Look(const FInputActionValue& Value);
    void Input_Exit(const FInputActionValue& Value);
    bool TraceGround(const FVector& At, FVector& OutPoint, FVector& OutNormal) const;
    FVector ForwardDir() const;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> Context = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Drive = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Look = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> IA_Exit = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<ASBWalkerCharacter> Rider = nullptr;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> WheelComps;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT")
    TObjectPtr<UAudioComponent> EngineAudio = nullptr;

    float WheelAngle = 0.0f;
    float PedalAngle = 0.0f;

    FVector2D DriveInput = FVector2D::ZeroVector;
    float Speed = 0.0f;
    float Heading = 0.0f;           // gaadi ki disha (degree, duniya mein)
    float GroundOffset = 0.0f;      // actor origin aur zameen ka fark (BeginPlay par naapa)
};
