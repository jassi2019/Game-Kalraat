// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SBGameHUD.generated.h"

class UTexture2D;
class ASBWalkerCharacter;
class ASBRideable;

/**
 * Khel ka HUD (BGMI / PUBG jaisa layout, sab English mein):
 *  - upar-beech: compass (N / NE / E ... + degree)
 *  - upar-daayein: minimap, uske neeche ALIVE / KILLED
 *  - upar-baayein: FPS / ping, team (naam + health)
 *  - neeche-beech: health bar + boost, weapon slots, helmet / vest / bag, meds
 *  - beech: crosshair; gaadi ke paas "[E] RIDE ..."
 *  - gaadi chalate waqt: speed (km/h) + fuel + "[E] EXIT"
 *  - M dabao: poora naksha
 * Naksha: /Game/UI/Map/T_Map_Island (Assets/UI/FrontEnd/Scripts/make_map_art.py se).
 */
UCLASS()
class STORMBREAKER_API ASBGameHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Map")
    FSoftObjectPath MapTexture = FSoftObjectPath(TEXT("/Game/UI/Map/T_Map_Island.T_Map_Island"));

    /** Naksha kitni zameen dikhata hai (cm) - 5 km island = 499290 cm. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Map")
    float MapWorldSize = 499290.0f;

    /** Minimap mein kitne metre dikhen (chaudai). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Map")
    float MinimapMetres = 700.0f;

    /** Gaadi kitne paas ho to "[E] RIDE" dikhe (cm). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|HUD")
    float InteractRange = 400.0f;

private:
    void DrawArrow(const FVector2D& Center, float YawDeg, float Size, const FLinearColor& Color);
    FVector2D WorldToUV(const FVector& World) const;

    void Box(float X, float Y, float W, float H, const FLinearColor& Color);
    void Label(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color, bool bCenter = false, bool bBig = false);

    void DrawCompass(float Bearing);
    void DrawMinimap(const FVector2D& UV, float ViewYaw);
    void DrawFullMap(const FVector2D& UV, float ViewYaw);
    void DrawTopLeft(const ASBWalkerCharacter* Me);
    void DrawBottom(const ASBWalkerCharacter* Me);
    void DrawVehicle(const ASBRideable* Vehicle);
    void DrawInteract(const ASBWalkerCharacter* Me);
    void DrawCombat(const ASBWalkerCharacter* Me);
    void DrawMatch(const ASBWalkerCharacter* Me);
    void DrawSoundMarks(const FVector2D& Pos, float BoxSz, const FVector2D& MePx, float U0, float V0, float Span);

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> MapTex = nullptr;

    bool bFullMap = false;
    float Ui = 1.0f;
    float SmoothFps = 60.0f;
    double StartTime = 0.0;
    FString PlayerName;
};
