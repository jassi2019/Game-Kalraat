// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBDayNightCycle.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Net/UnrealNetwork.h"

ASBDayNightCycle::ASBDayNightCycle()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bAlwaysRelevant = true;

    bIsPaused = false;
    CurrentState = ESBDayNightState::Day;
    CurrentTime = StartingTime;
    TimeScale = 1.0f;

    // Scene root
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    // Sun
    SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
    SunLight->SetupAttachment(SceneRoot);
    SunLight->SetIntensity(SunIntensityDay);
    SunLight->SetLightColor(SunColorDay);
    SunLight->SetAtmosphereSunLight(true);
    SunLight->SetAtmosphereSunLightIndex(0);
    SunLight->bUsedAsAtmosphereSunLight = true;

    // Moon
    MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonLight"));
    MoonLight->SetupAttachment(SceneRoot);
    MoonLight->SetIntensity(0.0f);
    MoonLight->SetLightColor(MoonColor);
    MoonLight->SetAtmosphereSunLightIndex(1);

    // Sky Light
    SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
    SkyLight->SetupAttachment(SceneRoot);
    SkyLight->SetIntensity(SkyLightIntensityDay);
    SkyLight->bRealTimeCapture = true;

    // Sky Atmosphere
    SkyAtmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("SkyAtmosphere"));
    SkyAtmosphere->SetupAttachment(SceneRoot);

    // Height Fog
    HeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("HeightFog"));
    HeightFog->SetupAttachment(SceneRoot);
    HeightFog->SetFogDensity(FogDensityDay);
}

void ASBDayNightCycle::BeginPlay()
{
    Super::BeginPlay();

    CurrentTime = StartingTime;
    CurrentState = CalculateState(CurrentTime);

    UpdateSunRotation();
    UpdateLighting();
    UpdateFog();
}

void ASBDayNightCycle::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (HasAuthority())
    {
        AdvanceTime(DeltaTime);
    }

    UpdateSunRotation();
    UpdateLighting();
    UpdateFog();
}

void ASBDayNightCycle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ASBDayNightCycle, CurrentTime);
    DOREPLIFETIME(ASBDayNightCycle, bIsPaused);
}

// ===== Time Progression =====

void ASBDayNightCycle::AdvanceTime(float DeltaTime)
{
    if (bIsPaused || FullDayCycleDuration <= 0.0f)
    {
        return;
    }

    const float HoursPerSecond = 24.0f / FullDayCycleDuration;
    CurrentTime += DeltaTime * HoursPerSecond * TimeScale;

    if (CurrentTime >= 24.0f)
    {
        CurrentTime -= 24.0f;
    }

    // Check state transition
    ESBDayNightState NewState = CalculateState(CurrentTime);
    if (NewState != CurrentState)
    {
        SetState(NewState);
    }

    OnTimeOfDayChanged.Broadcast(GetNormalizedTime());
}

// ===== State Management =====

ESBDayNightState ASBDayNightCycle::CalculateState(float Time) const
{
    if (Time >= DayStartHour && Time < SunsetStartHour)
    {
        return ESBDayNightState::Day;
    }
    if (Time >= SunsetStartHour && Time < NightStartHour)
    {
        return ESBDayNightState::Sunset;
    }
    if (Time >= NightStartHour || Time < SunriseStartHour)
    {
        return ESBDayNightState::Night;
    }
    // SunriseStartHour <= Time < DayStartHour
    return ESBDayNightState::Sunrise;
}

void ASBDayNightCycle::SetState(ESBDayNightState NewState)
{
    CurrentState = NewState;
    OnDayNightStateChanged.Broadcast(NewState);
}

// ===== Sun/Moon Rotation =====

void ASBDayNightCycle::UpdateSunRotation()
{
    // Map time to sun angle: noon (12.0) = zenith (pitch -90), midnight = below horizon
    // Sun pitch: -90 at noon, +90 at midnight
    const float SunPitch = -((CurrentTime - 6.0f) / 12.0f * 180.0f - 90.0f);
    const float SunYaw = 0.0f;

    if (SunLight)
    {
        SunLight->SetWorldRotation(FRotator(SunPitch, SunYaw, 0.0f));
    }

    // Moon is opposite to sun
    if (MoonLight)
    {
        MoonLight->SetWorldRotation(FRotator(SunPitch + 180.0f, SunYaw, 0.0f));
    }
}

// ===== Lighting Updates =====

void ASBDayNightCycle::UpdateLighting()
{
    const float Daylight = GetDaylightFactor();

    if (SunLight)
    {
        SunLight->SetIntensity(FMath::Lerp(0.0f, SunIntensityDay, Daylight));

        // Blend sun color: day → sunset → night
        FLinearColor SunColor;
        if (CurrentState == ESBDayNightState::Sunset || CurrentState == ESBDayNightState::Sunrise)
        {
            const float TransitionAlpha = (CurrentState == ESBDayNightState::Sunset)
                ? (CurrentTime - SunsetStartHour) / FMath::Max(NightStartHour - SunsetStartHour, 0.01f)
                : 1.0f - (CurrentTime - SunriseStartHour) / FMath::Max(DayStartHour - SunriseStartHour, 0.01f);
            SunColor = FMath::Lerp(SunColorDay, SunColorSunset, TransitionAlpha);
        }
        else
        {
            SunColor = SunColorDay;
        }
        SunLight->SetLightColor(SunColor);
    }

    if (MoonLight)
    {
        MoonLight->SetIntensity(FMath::Lerp(MoonIntensity, 0.0f, Daylight));
        MoonLight->SetLightColor(MoonColor);
    }

    if (SkyLight)
    {
        SkyLight->SetIntensity(FMath::Lerp(SkyLightIntensityNight, SkyLightIntensityDay, Daylight));
        SkyLight->MarkRenderStateDirty();
    }
}

// ===== Fog Updates =====

void ASBDayNightCycle::UpdateFog()
{
    if (!HeightFog) return;

    const float Daylight = GetDaylightFactor();

    HeightFog->SetFogDensity(FMath::Lerp(FogDensityNight, FogDensityDay, Daylight));

    const FLinearColor FogColor = FMath::Lerp(FogColorNight, FogColorDay, Daylight);
    HeightFog->SetFogInscatteringColor(FogColor);
}

// ===== Queries =====

float ASBDayNightCycle::GetSunAngle() const
{
    // Sun at horizon at 6:00 and 18:00, zenith at 12:00
    // Simplified: angle = (time - 6) / 12 * 180 - 90
    // Positive = above horizon, negative = below
    const float Angle = (CurrentTime - 6.0f) / 12.0f * 180.0f - 90.0f;
    return Angle;
}

float ASBDayNightCycle::GetDaylightFactor() const
{
    // Smooth 0–1 representing daylight. 1.0 = full day, 0.0 = full night.
    if (CurrentState == ESBDayNightState::Day)
    {
        return 1.0f;
    }
    if (CurrentState == ESBDayNightState::Night)
    {
        return 0.0f;
    }
    if (CurrentState == ESBDayNightState::Sunset)
    {
        const float Duration = FMath::Max(NightStartHour - SunsetStartHour, 0.01f);
        return 1.0f - FMath::Clamp((CurrentTime - SunsetStartHour) / Duration, 0.0f, 1.0f);
    }
    // Sunrise
    const float Duration = FMath::Max(DayStartHour - SunriseStartHour, 0.01f);
    return FMath::Clamp((CurrentTime - SunriseStartHour) / Duration, 0.0f, 1.0f);
}

// ===== Server Controls =====

void ASBDayNightCycle::SetTimeOfDay(float NewTime)
{
    CurrentTime = FMath::Fmod(FMath::Max(NewTime, 0.0f), 24.0f);
    ESBDayNightState NewState = CalculateState(CurrentTime);
    if (NewState != CurrentState)
    {
        SetState(NewState);
    }
    UpdateSunRotation();
    UpdateLighting();
    UpdateFog();
}

void ASBDayNightCycle::SetPaused(bool bPause)
{
    bIsPaused = bPause;
}

void ASBDayNightCycle::SetTimeScale(float NewScale)
{
    TimeScale = FMath::Max(NewScale, 0.0f);
}

// ===== Replication =====

void ASBDayNightCycle::OnRep_CurrentTime()
{
    ESBDayNightState NewState = CalculateState(CurrentTime);
    if (NewState != CurrentState)
    {
        SetState(NewState);
    }
}
