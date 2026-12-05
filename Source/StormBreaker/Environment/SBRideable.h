// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SBRideable.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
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
    void Dismount();
    bool HasRider() const { return Rider != nullptr; }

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

    /** Kitni khadi dhalaan par chadh sakti hai (zameen ki normal ka Z, 0.7 ~ 45 degree). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KAALRAAT|Drive")
    float MinGroundNormalZ = 0.72f;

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

    FVector2D DriveInput = FVector2D::ZeroVector;
    float Speed = 0.0f;
    float Heading = 0.0f;           // gaadi ki disha (degree, duniya mein)
    float GroundOffset = 0.0f;      // actor origin aur zameen ka fark (BeginPlay par naapa)
};
