// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/SBWalkerCharacter.h"
#include "SBBots.generated.h"

class ASBLootPickup;
class ASBLootDirector;
struct FSBHouse;

/**
 * Computer khiladi (bot). Insaan jaisa khelta hai:
 *  - utarte hi gharon mein loot (pehle bandook, phir goli, armour, dawai)
 *  - dushman dikhe to thoda ruk kar (reaction) nishana lagata hai, burst mein goli, left-right strafe
 *  - goli ki awaaz suni to us taraf jaata hai, maar pade to palat kar jawab
 *  - health kam ho to peeche hat kar dawai
 * Skill: 0 = naya (noob), 1 = pro. Default 0.6 = expert-medium.
 */
UCLASS()
class STORMBREAKER_API ASBBotCharacter : public ASBWalkerCharacter
{
    GENERATED_BODY()

public:
    ASBBotCharacter();

    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Bot")
    float Skill = 0.6f;

    /** Kitni door tak dekh sakta hai (cm). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Bot")
    float SightRange = 7500.0f;

    /** Pratiksha Tapu par: bas ghoomo/koodo, ladai nahi. */
    bool bWarmup = false;
    FVector WarmupCenter = FVector::ZeroVector;
    float WarmupRadius = 4000.0f;

    /** Goli ki awaaz suni. */
    void OnNoise(ASBWalkerCharacter* Shooter, const FVector& At);

protected:
    virtual void BeginPlay() override;
    virtual void OnDamaged(ASBWalkerCharacter* From) override;

private:
    void Sense(double Now);
    void Fight(float Dt, double Now);
    bool UpdateLoot(double Now);
    void Roam(double Now);
    bool HasLOS(const ASBWalkerCharacter* Other) const;
    float ReactTime() const;

    /** Ghar ke darwaze se hote hue Goal tak chalo. */
    void MoveTo(const FVector& Goal, bool bRun, double Now);
    /** Seedha is disha mein (rukawat/paani se bach kar). */
    void Steer(FVector Dir, bool bRun, double Now);
    bool Blocked(const FVector& Dir) const;
    bool WaterAhead(const FVector& Dir) const;
    void Face(const FVector& Point, float Dt);
    ASBLootDirector* Loot() const;

    TWeakObjectPtr<ASBWalkerCharacter> Target;
    bool bTargetVisible = false;
    FVector LastSeenPos = FVector::ZeroVector;
    double LastSeenTime = -100.0;
    double ReactUntil = 0.0;
    float TrackTime = 0.0f;
    int32 BurstLeft = 0;
    double BurstPauseUntil = 0.0;
    bool bAimHead = false;
    float StrafeSign = 1.0f;
    double StrafeUntil = 0.0;

    TWeakObjectPtr<ASBLootPickup> LootTarget;
    TArray<TWeakObjectPtr<ASBLootPickup>> IgnoreLoot;
    double NextLootPick = 0.0;

    FVector RoamGoal = FVector::ZeroVector;
    bool bHasRoam = false;
    double RoamPauseUntil = 0.0;
    double RoamGiveUp = 0.0;

    FVector NoisePos = FVector::ZeroVector;
    double NoiseUntil = -1.0;
    double HealUntil = -1.0;
    double NextSense = 0.0;

    // raasta (ghar ke darwaze wale points)
    TArray<FVector> Path;
    int32 PathIndex = 0;
    FVector PathGoal = FVector(1e9f);

    // atakna
    FVector StuckPos = FVector::ZeroVector;
    double NextStuckCheck = 0.0;
    int32 StuckCount = 0;
    double DetourUntil = 0.0;
    FVector DetourDir = FVector::ZeroVector;
    float AvoidSide = 1.0f;
    bool bMovedThisTick = false;

    UPROPERTY(Transient)
    mutable TObjectPtr<ASBLootDirector> LootDir = nullptr;

    /** Aas-paas ka rasta-naksha (NavMesh) banwata hai. */
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UNavigationInvokerComponent> NavInvoker = nullptr;

    FVector NavGoal = FVector(1e9f);
    double NextRepath = 0.0;
    double NavFailUntil = 0.0;
    void StopNav();
};

struct FSBKillLine
{
    FString Text;
    double Time = 0.0;
    bool bPlayer = false;
};

struct FSBTracer
{
    FVector A;
    FVector B;
    double Time = 0.0;
};

/**
 * Match chalane wala: ship ke baad bots ko gaon mein utaarta hai, kill feed rakhta hai,
 * kitne zinda gine, aur jeet/haar par lobby wapas. SBGameModeBase ise spawn karta hai.
 * Command line: -Bots=N (kitne bots), -BotSkill=0.6
 */
UCLASS()
class STORMBREAKER_API ASBMatchDirector : public AActor
{
    GENERATED_BODY()

public:
    ASBMatchDirector();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    static ASBMatchDirector* Get(const UWorld* World);

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Match")
    int32 BotCount = 24;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Match")
    float BotSkill = 0.6f;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Match")
    FString LobbyMap = TEXT("/Game/Maps/FrontEnd/L_FrontEnd");

    void ReportKill(ASBWalkerCharacter* Killer, ASBWalkerCharacter* Victim);
    void ReportNoise(ASBWalkerCharacter* Shooter, const FVector& At);
    void AddTracer(const FVector& A, const FVector& B);

    int32 AliveCount() const;
    int32 TotalCount() const { return Total; }
    bool BotsSpawned() const { return bSpawned; }

    TArray<FSBKillLine> Feed;
    TArray<FSBTracer> Tracers;

    /** Khiladi ka nateeja: 0 = abhi khel raha, warna rank (#1 = jeeta). */
    int32 PlayerRank = 0;
    double EndAt = -1.0;
    float SecondsToLobby() const;

private:
    void SpawnBots();
    void SpawnWarmupBots();
    /** Kinare par gaadiyan: shuru mein island ke charon taraf, aur khiladi paani se nikle to uske paas ek. */
    void SpawnCoastVehicles();
    bool SpawnVehicleAt(const FVector& Spot, float Yaw);
    bool bCoastVehicles = false;
    bool bPlayerWasSwimming = false;
    bool bGaveShoreVehicle = false;
    void ClearWarmupBots();
    TArray<TWeakObjectPtr<ASBBotCharacter>> WarmupBots;
    bool bWarmupSpawned = false;
    void FinishMatch();

    bool bSpawned = false;
    bool bRewarded = false;
    int32 Total = 1;
    float Age = 0.0f;
};
