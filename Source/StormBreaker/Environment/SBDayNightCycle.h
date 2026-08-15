// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBDayNightCycle.generated.h"

class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ESBDayNightState : uint8
{
    Day,
    Sunset,
    Night,
    Sunrise
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDayNightStateChanged, ESBDayNightState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeOfDayChanged, float, NormalizedTime);

/**
 * Data-driven Day/Night Cycle system for KAALRAAT.
 *
 * Place one instance in the level. Controls sun, moon, sky, and fog.
 * Time is replicated from server. Exposes clean API for future horror systems.
 *
 * Time is normalized 0.0–24.0 (hours). Day/Night boundaries are configurable.
 */
UCLASS()
class STORMBREAKER_API ASBDayNightCycle : public AActor
{
    GENERATED_BODY()

public:
    ASBDayNightCycle();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // ===== API — safe for future systems (Horror, Chhaya, Weather) =====

    /** Current time of day in hours (0.0 – 24.0) */
    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    float GetTimeOfDay() const { return CurrentTime; }

    /** Normalized 0.0 – 1.0 (0.0 = midnight, 0.5 = noon) */
    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    float GetNormalizedTime() const { return CurrentTime / 24.0f; }

    /** Current state: Day, Sunset, Night, Sunrise */
    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    ESBDayNightState GetDayNightState() const { return CurrentState; }

    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    bool IsDay() const { return CurrentState == ESBDayNightState::Day; }

    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    bool IsNight() const { return CurrentState == ESBDayNightState::Night; }

    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    bool IsTransitioning() const { return CurrentState == ESBDayNightState::Sunset || CurrentState == ESBDayNightState::Sunrise; }

    /** Sun pitch angle in degrees (0 = horizon, 90 = zenith, negative = below horizon) */
    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    float GetSunAngle() const;

    /** 0.0 (full night) to 1.0 (full day) — smooth blend usable for lerps */
    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    float GetDaylightFactor() const;

    // ===== Server Control =====

    /** Set time directly (server only). Useful for testing and match-start overrides. */
    UFUNCTION(BlueprintCallable, Category = "StormBreaker|DayNight", meta = (CallInEditor = "true"))
    void SetTimeOfDay(float NewTime);

    /** Pause/resume cycle. */
    UFUNCTION(BlueprintCallable, Category = "StormBreaker|DayNight")
    void SetPaused(bool bPause);

    UFUNCTION(BlueprintPure, Category = "StormBreaker|DayNight")
    bool IsPaused() const { return bIsPaused; }

    /** Override cycle speed multiplier at runtime (1.0 = normal). */
    UFUNCTION(BlueprintCallable, Category = "StormBreaker|DayNight")
    void SetTimeScale(float NewScale);

    // ===== Configuration =====

    /** Real-world seconds for one full day cycle (default 1200s = 20 min). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Config")
    float FullDayCycleDuration = 1200.0f;

    /** Hour at which day begins (after sunrise). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Config")
    float DayStartHour = 6.5f;

    /** Hour at which sunset begins. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Config")
    float SunsetStartHour = 17.5f;

    /** Hour at which night fully begins (after sunset). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Config")
    float NightStartHour = 19.0f;

    /** Hour at which sunrise begins. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Config")
    float SunriseStartHour = 5.0f;

    /** Starting time of day when the match begins. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Config")
    float StartingTime = 10.0f;

    // ===== Lighting Config =====

    /** Sun intensity during full day. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Sun")
    float SunIntensityDay = 10.0f;

    /** Sun color during day. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Sun")
    FLinearColor SunColorDay = FLinearColor(1.0f, 0.95f, 0.85f);

    /** Sun color during sunset/sunrise. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Sun")
    FLinearColor SunColorSunset = FLinearColor(1.0f, 0.45f, 0.15f);

    /** Moon intensity during full night. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Moon")
    float MoonIntensity = 0.3f;

    /** Moon color. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Moon")
    FLinearColor MoonColor = FLinearColor(0.3f, 0.35f, 0.5f);

    // ===== Sky Light Config =====

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Sky")
    float SkyLightIntensityDay = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Sky")
    float SkyLightIntensityNight = 0.15f;

    // ===== Fog Config =====

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Fog")
    float FogDensityDay = 0.002f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Fog")
    float FogDensityNight = 0.008f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Fog")
    FLinearColor FogColorDay = FLinearColor(0.6f, 0.7f, 0.8f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StormBreaker|DayNight|Fog")
    FLinearColor FogColorNight = FLinearColor(0.02f, 0.02f, 0.05f);

    // ===== Delegates =====

    UPROPERTY(BlueprintAssignable, Category = "StormBreaker|DayNight")
    FOnDayNightStateChanged OnDayNightStateChanged;

    UPROPERTY(BlueprintAssignable, Category = "StormBreaker|DayNight")
    FOnTimeOfDayChanged OnTimeOfDayChanged;

    // ===== Components =====

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UDirectionalLightComponent> SunLight = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UDirectionalLightComponent> MoonLight = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USkyLightComponent> SkyLight = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UExponentialHeightFogComponent> HeightFog = nullptr;

protected:
    void AdvanceTime(float DeltaTime);
    void UpdateSunRotation();
    void UpdateLighting();
    void UpdateFog();
    ESBDayNightState CalculateState(float Time) const;
    void SetState(ESBDayNightState NewState);

    UPROPERTY(ReplicatedUsing = OnRep_CurrentTime)
    float CurrentTime;

    UFUNCTION()
    void OnRep_CurrentTime();

    UPROPERTY(Replicated)
    uint8 bIsPaused : 1;

private:
    ESBDayNightState CurrentState;
    float TimeScale = 1.0f;
};
