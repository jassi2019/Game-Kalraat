// Copyright StormBreaker Games. All Rights Reserved.

#include "UI/SBGameHUD.h"

#include "Character/SBWalkerCharacter.h"
#include "Environment/SBRideable.h"
#include "UI/FrontEnd/SBProfileSave.h"

#include "CanvasItem.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace
{
    const FLinearColor White(0.95f, 0.93f, 0.90f, 1.0f);
    const FLinearColor Soft(0.80f, 0.78f, 0.74f, 0.85f);
    const FLinearColor Shade(0.0f, 0.0f, 0.0f, 0.45f);
    const FLinearColor Dark(0.0f, 0.0f, 0.0f, 0.65f);
    const FLinearColor Yellow(1.0f, 0.85f, 0.1f, 1.0f);
    const FLinearColor Red(0.85f, 0.10f, 0.08f, 1.0f);
}

void ASBGameHUD::BeginPlay()
{
    Super::BeginPlay();
    StartTime = FPlatformTime::Seconds();
    if (USBProfileSave* Profile = USBProfileSave::Load())
    {
        PlayerName = Profile->PlayerName;
    }
    if (PlayerName.IsEmpty())
    {
        PlayerName = TEXT("Player");
    }
}

FVector2D ASBGameHUD::WorldToUV(const FVector& World) const
{
    return FVector2D(World.X / MapWorldSize + 0.5, World.Y / MapWorldSize + 0.5);
}

void ASBGameHUD::Box(float X, float Y, float W, float H, const FLinearColor& Color)
{
    FCanvasTileItem Tile(FVector2D(X, Y), GWhiteTexture, FVector2D(W, H), Color);
    Tile.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(Tile);
}

void ASBGameHUD::Label(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color, bool bCenter, bool bBig)
{
    UFont* F = bBig ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
    FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), F, Color);
    Item.Scale = FVector2D(Scale * Ui, Scale * Ui);
    Item.bCentreX = bCenter;
    Item.EnableShadow(FLinearColor(0, 0, 0, 0.8f));
    Canvas->DrawItem(Item);
}

void ASBGameHUD::DrawArrow(const FVector2D& Center, float YawDeg, float Size, const FLinearColor& Color)
{
    const float R = FMath::DegreesToRadians(YawDeg);
    const FVector2D F(FMath::Cos(R), FMath::Sin(R));          // naksha: X daayein, Y neeche (duniya ke X/Y jaisa)
    const FVector2D S(-F.Y, F.X);
    const FVector2D Tip = Center + F * Size;
    const FVector2D L = Center - F * Size * 0.6f + S * Size * 0.6f;
    const FVector2D Rr = Center - F * Size * 0.6f - S * Size * 0.6f;
    FCanvasTriangleItem Tri(Tip, L, Rr, GWhiteTexture);
    Tri.SetColor(Color);
    Canvas->DrawItem(Tri);
    FCanvasTriangleItem Outline(Tip, L, Center - F * Size * 0.25f, GWhiteTexture);
    Outline.SetColor(Color * 0.7f);
    Canvas->DrawItem(Outline);
}

// ------------------------------------------------------------------ compass (upar-beech)
void ASBGameHUD::DrawCompass(float Bearing)
{
    const float W = Canvas->ClipX;
    const float Half = 280.0f * Ui, Cx = W * 0.5f, Y = 18.0f * Ui, Hgt = 30.0f * Ui;
    Box(Cx - Half, Y, Half * 2.0f, Hgt, Shade);
    const float Span = 75.0f;                                   // dono taraf kitne degree dikhen
    const int32 First = FMath::FloorToInt((Bearing - Span) / 15.0f) * 15;
    for (int32 D = First; D <= Bearing + Span; D += 15)
    {
        const float X = Cx + (D - Bearing) / Span * Half;
        if (X < Cx - Half + 4.0f || X > Cx + Half - 4.0f) { continue; }
        const int32 N = ((D % 360) + 360) % 360;
        const bool bMajor = (N % 45) == 0;
        Box(X - 1.0f, Y + Hgt - (bMajor ? 10.0f : 6.0f) * Ui, 2.0f, (bMajor ? 10.0f : 6.0f) * Ui, Soft);
        FString Txt;
        switch (N)
        {
            case 0: Txt = TEXT("N"); break;   case 45: Txt = TEXT("NE"); break;  case 90: Txt = TEXT("E"); break;   case 135: Txt = TEXT("SE"); break;
            case 180: Txt = TEXT("S"); break; case 225: Txt = TEXT("SW"); break; case 270: Txt = TEXT("W"); break;  case 315: Txt = TEXT("NW"); break;
            default: Txt = FString::FromInt(N); break;
        }
        Label(Txt, X, Y + 2.0f * Ui, bMajor ? 1.0f : 0.75f, N == 0 ? Red : (bMajor ? White : Soft), true);
    }
    // beech ka nishaan + abhi ki disha
    FCanvasTriangleItem Mark(FVector2D(Cx, Y + Hgt + 2.0f * Ui), FVector2D(Cx - 7.0f * Ui, Y + Hgt + 12.0f * Ui), FVector2D(Cx + 7.0f * Ui, Y + Hgt + 12.0f * Ui), GWhiteTexture);
    Mark.SetColor(Yellow);
    Canvas->DrawItem(Mark);
    Box(Cx - 26.0f * Ui, Y + Hgt + 14.0f * Ui, 52.0f * Ui, 22.0f * Ui, Dark);
    Label(FString::FromInt(FMath::RoundToInt(Bearing) % 360), Cx, Y + Hgt + 15.0f * Ui, 0.95f, Yellow, true);
}

// ------------------------------------------------------------------ minimap (upar-daayein) + ALIVE / KILLED
void ASBGameHUD::DrawMinimap(const FVector2D& UV, float ViewYaw)
{
    const float W = Canvas->ClipX;
    const float BoxSz = 230.0f * Ui;
    const FVector2D Pos(W - BoxSz - 22.0f * Ui, 18.0f * Ui);
    Box(Pos.X - 3.0f * Ui, Pos.Y - 3.0f * Ui, BoxSz + 6.0f * Ui, BoxSz + 6.0f * Ui, Dark);
    if (MapTex)
    {
        const float Span = (MinimapMetres * 100.0f) / MapWorldSize;           // UV mein chaudai
        const float U0 = FMath::Clamp(UV.X - Span * 0.5f, 0.0f, 1.0f - Span);
        const float V0 = FMath::Clamp(UV.Y - Span * 0.5f, 0.0f, 1.0f - Span);
        const float TS = MapTex->GetSizeX();
        Canvas->DrawTile(MapTex, Pos.X, Pos.Y, BoxSz, BoxSz, U0 * TS, V0 * TS, Span * TS, Span * TS, BLEND_Opaque);
        const FVector2D Me = Pos + FVector2D((UV.X - U0) / Span, (UV.Y - V0) / Span) * BoxSz;
        DrawArrow(Me, ViewYaw, 10.0f * Ui, Yellow);
    }
    Label(TEXT("N"), Pos.X + BoxSz * 0.5f, Pos.Y + 2.0f * Ui, 0.8f, Red, true);

    // ALIVE / KILLED
    int32 Alive = 0;
    for (TActorIterator<ASBWalkerCharacter> It(GetWorld()); It; ++It) { ++Alive; }
    const ASBWalkerCharacter* Me = nullptr;
    if (const APawn* P = PlayerOwner->GetPawn())
    {
        Me = Cast<ASBWalkerCharacter>(P);
        if (!Me) { if (const ASBRideable* V = Cast<ASBRideable>(P)) { Me = V->GetRider(); } }
    }
    const float Y2 = Pos.Y + BoxSz + 10.0f * Ui;
    const float Bw = (BoxSz - 8.0f * Ui) * 0.5f;
    Box(Pos.X, Y2, Bw, 30.0f * Ui, Dark);
    Box(Pos.X + Bw + 8.0f * Ui, Y2, Bw, 30.0f * Ui, Dark);
    Label(FString::Printf(TEXT("%d  ALIVE"), Alive), Pos.X + Bw * 0.5f, Y2 + 5.0f * Ui, 1.0f, White, true);
    Label(FString::Printf(TEXT("%d  KILLED"), Me ? Me->Kills : 0), Pos.X + Bw * 1.5f + 8.0f * Ui, Y2 + 5.0f * Ui, 1.0f, White, true);
    Label(TEXT("M = Full Map"), Pos.X, Y2 + 36.0f * Ui, 0.75f, Soft, false);
}

void ASBGameHUD::DrawFullMap(const FVector2D& UV, float ViewYaw)
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    const float Size = H * 0.86f;
    const FVector2D Pos((W - Size) * 0.5f, (H - Size) * 0.5f);
    Box(0, 0, W, H, FLinearColor(0, 0, 0, 0.6f));
    if (MapTex)
    {
        Canvas->DrawTile(MapTex, Pos.X, Pos.Y, Size, Size, 0, 0, MapTex->GetSizeX(), MapTex->GetSizeY(), BLEND_Opaque);
    }
    DrawArrow(Pos + UV * Size, ViewYaw, 16.0f * Ui, Yellow);
    Label(TEXT("MAP  (press M to close)"), Pos.X, Pos.Y - 26.0f * Ui, 1.1f, White);
    const int32 Col = FMath::Clamp(int32(UV.X * 10.0f), 0, 9), Row = FMath::Clamp(int32(UV.Y * 10.0f), 0, 9);
    Label(FString::Printf(TEXT("You are here: %c%d"), TEXT("ABCDEFGHIJ")[Col], Row + 1), Pos.X + Size - 200.0f * Ui, Pos.Y - 26.0f * Ui, 1.1f, Yellow);
}

// ------------------------------------------------------------------ upar-baayein: FPS / ping + team
void ASBGameHUD::DrawTopLeft(const ASBWalkerCharacter* Me)
{
    const float Dt = GetWorld()->GetDeltaSeconds();
    if (Dt > KINDA_SMALL_NUMBER) { SmoothFps = FMath::Lerp(SmoothFps, 1.0f / Dt, 0.05f); }
    int32 Ping = 0;
    if (const APlayerState* PS = PlayerOwner->PlayerState) { Ping = FMath::RoundToInt(PS->GetPingInMilliseconds()); }
    Label(FString::Printf(TEXT("FPS %d   |   PING %d ms"), FMath::RoundToInt(SmoothFps), Ping), 22.0f * Ui, 14.0f * Ui, 0.8f, Soft);

    // team (solo: sirf aap)
    const float X = 22.0f * Ui, Y = 44.0f * Ui, Wd = 200.0f * Ui;
    Box(X, Y, Wd, 40.0f * Ui, Shade);
    Box(X, Y, 22.0f * Ui, 40.0f * Ui, FLinearColor(0.95f, 0.75f, 0.10f, 0.9f));
    Label(TEXT("1"), X + 11.0f * Ui, Y + 10.0f * Ui, 1.0f, FLinearColor::Black, true);
    Label(PlayerName, X + 30.0f * Ui, Y + 3.0f * Ui, 0.9f, White);
    const float Hp = Me ? FMath::Clamp(Me->Health / FMath::Max(Me->MaxHealth, 1.0f), 0.0f, 1.0f) : 1.0f;
    Box(X + 30.0f * Ui, Y + 27.0f * Ui, Wd - 40.0f * Ui, 6.0f * Ui, Dark);
    Box(X + 30.0f * Ui, Y + 27.0f * Ui, (Wd - 40.0f * Ui) * Hp, 6.0f * Ui, Hp < 0.3f ? Red : White);
}

// ------------------------------------------------------------------ neeche-beech: health, boost, hathiyar, kit
void ASBGameHUD::DrawBottom(const ASBWalkerCharacter* Me)
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    const float Cx = W * 0.5f;
    const float BarW = 440.0f * Ui, BarH = 12.0f * Ui, BarY = H - 46.0f * Ui;

    // health
    const float Hp = Me ? FMath::Clamp(Me->Health / FMath::Max(Me->MaxHealth, 1.0f), 0.0f, 1.0f) : 1.0f;
    Box(Cx - BarW * 0.5f - 2.0f, BarY - 2.0f, BarW + 4.0f, BarH + 4.0f, Dark);
    Box(Cx - BarW * 0.5f, BarY, BarW * Hp, BarH, Hp < 0.3f ? Red : White);
    Label(FString::Printf(TEXT("%d"), FMath::RoundToInt(Me ? Me->Health : 100.0f)), Cx, BarY + BarH + 3.0f * Ui, 0.75f, Soft, true);

    // boost: 4 tukde
    const float Boost = Me ? FMath::Clamp(Me->Boost, 0.0f, 100.0f) : 0.0f;
    const float SegW = (BarW - 6.0f * Ui) / 4.0f;
    for (int32 i = 0; i < 4; ++i)
    {
        const float X = Cx - BarW * 0.5f + i * (SegW + 2.0f * Ui);
        Box(X, BarY - 9.0f * Ui, SegW, 4.0f * Ui, Shade);
        const float Fill = FMath::Clamp((Boost - i * 25.0f) / 25.0f, 0.0f, 1.0f);
        if (Fill > 0.0f) { Box(X, BarY - 9.0f * Ui, SegW * Fill, 4.0f * Ui, FLinearColor(1.0f, 0.6f, 0.1f, 1.0f)); }
    }

    // hathiyar slots (2 primary + pistol)
    const float SlotW = 170.0f * Ui, SlotH = 54.0f * Ui, SlotY = BarY - 20.0f * Ui - SlotH;
    const TCHAR* Names[] = { TEXT("1"), TEXT("2") };
    for (int32 i = 0; i < 2; ++i)
    {
        const float X = (i == 0) ? Cx - SlotW - 6.0f * Ui : Cx + 6.0f * Ui;
        Box(X, SlotY, SlotW, SlotH, Shade);
        Box(X, SlotY, SlotW, 2.0f * Ui, Soft);
        Label(Names[i], X + 8.0f * Ui, SlotY + 4.0f * Ui, 0.8f, Soft);
        Label(TEXT("EMPTY"), X + SlotW * 0.5f, SlotY + 10.0f * Ui, 1.0f, Soft, true);
        Label(TEXT("0 / 0"), X + SlotW * 0.5f, SlotY + 32.0f * Ui, 0.75f, Soft, true);
    }
    Box(Cx - 40.0f * Ui, SlotY - 30.0f * Ui, 80.0f * Ui, 24.0f * Ui, Shade);
    Label(TEXT("PISTOL"), Cx, SlotY - 27.0f * Ui, 0.8f, Soft, true);

    // kit: helmet / vest / bag (baayein)
    const TCHAR* Kit[] = { TEXT("HELMET"), TEXT("VEST"), TEXT("BAG") };
    for (int32 i = 0; i < 3; ++i)
    {
        const float X = Cx - BarW * 0.5f - (3 - i) * 66.0f * Ui - 10.0f * Ui, Y = BarY - 30.0f * Ui;
        Box(X, Y, 60.0f * Ui, 44.0f * Ui, Shade);
        Label(Kit[i], X + 30.0f * Ui, Y + 4.0f * Ui, 0.65f, Soft, true);
        Label(TEXT("Lv.0"), X + 30.0f * Ui, Y + 22.0f * Ui, 0.75f, White, true);
    }
    // meds / grenade (daayein)
    const TCHAR* Items[] = { TEXT("MEDS"), TEXT("THROW") };
    for (int32 i = 0; i < 2; ++i)
    {
        const float X = Cx + BarW * 0.5f + 10.0f * Ui + i * 66.0f * Ui, Y = BarY - 30.0f * Ui;
        Box(X, Y, 60.0f * Ui, 44.0f * Ui, Shade);
        Label(Items[i], X + 30.0f * Ui, Y + 4.0f * Ui, 0.65f, Soft, true);
        Label(TEXT("x0"), X + 30.0f * Ui, Y + 22.0f * Ui, 0.75f, White, true);
    }
}

// ------------------------------------------------------------------ gaadi: speed + fuel
void ASBGameHUD::DrawVehicle(const ASBRideable* Vehicle)
{
    const float H = Canvas->ClipY;
    const float X = 28.0f * Ui, Y = H - 150.0f * Ui, Wd = 230.0f * Ui;
    Box(X, Y, Wd, 120.0f * Ui, Shade);
    Label(Vehicle->DisplayName, X + 12.0f * Ui, Y + 8.0f * Ui, 0.85f, Soft);
    const int32 Kmh = FMath::RoundToInt(FMath::Abs(Vehicle->GetSpeed()) * 0.036f);
    Label(FString::Printf(TEXT("%d"), Kmh), X + 12.0f * Ui, Y + 28.0f * Ui, 1.6f, White, false, true);
    Label(TEXT("km/h"), X + 120.0f * Ui, Y + 52.0f * Ui, 0.85f, Soft);
    if (Vehicle->bPedal)
    {
        Label(TEXT("PEDAL: W  |  BRAKE: S"), X + 12.0f * Ui, Y + 84.0f * Ui, 0.7f, Soft);    // cycle: petrol nahi
    }
    else
    {
        Label(TEXT("FUEL"), X + 12.0f * Ui, Y + 84.0f * Ui, 0.7f, Soft);
        const float F = FMath::Clamp(Vehicle->Fuel / 100.0f, 0.0f, 1.0f);
        Box(X + 60.0f * Ui, Y + 89.0f * Ui, Wd - 75.0f * Ui, 8.0f * Ui, Dark);
        Box(X + 60.0f * Ui, Y + 89.0f * Ui, (Wd - 75.0f * Ui) * F, 8.0f * Ui, F < 0.2f ? Red : Yellow);
    }
    Label(TEXT("[E] EXIT VEHICLE"), Canvas->ClipX * 0.5f + 320.0f * Ui, H * 0.55f, 0.95f, White, false);
}

// ------------------------------------------------------------------ gaadi ke paas: "[E] RIDE"
void ASBGameHUD::DrawInteract(const ASBWalkerCharacter* Me)
{
    const ASBRideable* Best = nullptr;
    float BestD = InteractRange;
    for (TActorIterator<ASBRideable> It(GetWorld()); It; ++It)
    {
        const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
        if (D < BestD && !It->HasRider()) { BestD = D; Best = *It; }
    }
    if (!Best) { return; }
    const float X = Canvas->ClipX * 0.5f + 160.0f * Ui, Y = Canvas->ClipY * 0.55f;
    Box(X, Y, 260.0f * Ui, 40.0f * Ui, Dark);
    Box(X + 8.0f * Ui, Y + 7.0f * Ui, 26.0f * Ui, 26.0f * Ui, White);
    Label(TEXT("E"), X + 21.0f * Ui, Y + 10.0f * Ui, 1.0f, FLinearColor::Black, true);
    Label(FString::Printf(TEXT("RIDE  %s"), *Best->DisplayName), X + 44.0f * Ui, Y + 10.0f * Ui, 1.0f, White);
}

void ASBGameHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner)
    {
        return;
    }
    if (!MapTex)
    {
        MapTex = Cast<UTexture2D>(MapTexture.TryLoad());
    }
    if (PlayerOwner->WasInputKeyJustPressed(EKeys::M) || PlayerOwner->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left))
    {
        bFullMap = !bFullMap;
    }
    Ui = FMath::Clamp(Canvas->ClipY / 1080.0f, 0.6f, 2.0f);

    const APawn* Pawn = PlayerOwner->GetPawn();
    const ASBRideable* Vehicle = Cast<ASBRideable>(Pawn);
    const ASBWalkerCharacter* Me = Cast<ASBWalkerCharacter>(Pawn);
    if (!Me && Vehicle) { Me = Vehicle->GetRider(); }

    const FVector Loc = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
    const float ViewYaw = PlayerOwner->GetControlRotation().Yaw;
    const FVector2D UV = WorldToUV(Loc);

    if (bFullMap)
    {
        DrawFullMap(UV, ViewYaw);
        return;
    }

    // duniya mein yaw 0 = +X = naksha par daayein (East); uttar = -Y
    const float Bearing = FMath::Fmod(ViewYaw + 90.0f + 720.0f, 360.0f);
    DrawCompass(Bearing);
    DrawMinimap(UV, ViewYaw);
    DrawTopLeft(Me);
    DrawBottom(Me);

    if (Vehicle)
    {
        DrawVehicle(Vehicle);
    }
    else if (Me)
    {
        // crosshair (chhota bindu)
        const float Cx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY * 0.5f;
        Box(Cx - 2.0f * Ui, Cy - 2.0f * Ui, 4.0f * Ui, 4.0f * Ui, FLinearColor(1, 1, 1, 0.85f));
        DrawInteract(Me);
    }

    // shuru mein swagat sandesh
    const float T = float(FPlatformTime::Seconds() - StartTime);
    if (T < 7.0f)
    {
        const float A = FMath::Clamp(FMath::Min(T / 0.8f, (7.0f - T) / 1.0f), 0.0f, 1.0f);
        const float Y = Canvas->ClipY * 0.22f;
        Box(Canvas->ClipX * 0.5f - 330.0f * Ui, Y - 8.0f * Ui, 660.0f * Ui, 66.0f * Ui, FLinearColor(0, 0, 0, 0.55f * A));
        Label(TEXT("WELCOME TO ANDHERA DWEEP"), Canvas->ClipX * 0.5f, Y, 1.4f, FLinearColor(0.85f, 0.12f, 0.10f, A), true);
        Label(TEXT("Survive the night. Last one standing wins."), Canvas->ClipX * 0.5f, Y + 30.0f * Ui, 0.95f, FLinearColor(0.92f, 0.9f, 0.86f, A), true);
    }
}
