// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBShipDrop.generated.h"

class UStaticMeshComponent;
class ASBWalkerCharacter;

/**
 * Match ki shuruaat (PUBG ke plane ki jagah): khiladi ek ship par hota hai jo island ke kinare-kinare
 * samundar mein chalta hai. F dabao = paani mein koodo, tair kar kinare jao. Raasta khatam = apne aap koodna.
 * Har match mein raasta alag (island ke kisi bhi taraf). SBGameModeBase ise khud spawn karta hai.
 */
UCLASS()
class STORMBREAKER_API ASBShipDrop : public AActor
{
    GENERATED_BODY()

public:
    ASBShipDrop();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, Category = "KAALRAAT")
    TObjectPtr<UStaticMeshComponent> Hull = nullptr;

    /** Ship ka model. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    FSoftObjectPath ShipMesh = FSoftObjectPath(TEXT("/Game/Fab/Boat/boat/StaticMeshes/boat.boat"));

    /** Model ki lambai kitni dikhe (cm). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float ShipLength = 2600.0f;

    /** Model ka aage wala hissa actor ke +X se kitna ghooma hai. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float MeshYawOffset = -90.0f;

    /** Raftaar (cm/s). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float Speed = 2200.0f;

    /** Kinare se kitni door chale (cm). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float Offshore = 22000.0f;

    /** Island ke ird-gird kitne degree ka safar. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float ArcDegrees = 75.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float SeaLevelZ = -400.0f;

    /** Model mein deck ki oonchai (tale se, model units) aur khiladi kitna aage khada ho (model +Y). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float DeckHeight = 235.0f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    float DeckForward = 465.0f;

    /** Deck par khiladi ki jagah (ship ke hisaab se, cm; BeginPlay mein naapa jaata hai). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Ship")
    FVector DeckOffset = FVector(0.0f, 0.0f, 260.0f);

    /** Waiting area: "Pratiksha Tapu" - samundar mein chhota spawn island (BGMI jaisa). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Start")
    FVector WaitSpot = FVector(5400.0f, 258000.0f, 0.0f);

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Start")
    float WaitRadius = 6600.0f;

    /** Island par kitni bandookein (har ek ke saath goli). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Start")
    int32 WaitGuns = 8;

    /** Countdown (second). Command line -QuickStart = 3 s. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Start")
    float WaitSeconds = 25.0f;

    /** Ship ka chhota cinematic (second). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Start")
    float CinematicSeconds = 6.0f;

    /** 0 = waiting area, 1 = ship cinematic, 2 = ship par (F se koodo), 3 = khatam */
    uint8 GetPhase() const { return Phase; }
    /** Waiting island par ho: goli lagti hai par damage nahi. */
    static bool IsWarmup(const UWorld* World);
    float WaitLeft() const { return FMath::Max(0.0f, WaitSeconds - PhaseTime); }

    bool IsBoarded() const { return Passenger != nullptr; }
    float TimeLeft() const;
    float DistanceToShore() const;

    /** Khiladi ko koodao (F ya raasta khatam). */
    UFUNCTION(BlueprintCallable, Category = "KAALRAAT|Ship")
    void JumpOff();

private:
    void BuildRoute();
    void StartCinematic();
    void Board(ASBWalkerCharacter* W);
    bool IsWater(const FVector2D& P) const;
    FVector RoutePoint(float Dist, FVector* OutDir = nullptr) const;

    TArray<FVector> Route;          // paani par points
    TArray<float> RouteDist;        // shuru se doori
    float Travelled = 0.0f;
    float BaseZ = 0.0f;             // paani mein ship ki oonchai
    bool bDone = false;
    bool bEverBoarded = false;

    uint8 Phase = 0;
    float PhaseTime = 0.0f;
    bool bPlacedInWait = false;

    UPROPERTY(Transient)
    TObjectPtr<ASBWalkerCharacter> Passenger = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<class ACameraActor> CineCam = nullptr;
};
