// Copyright StormBreaker Games. All Rights Reserved.

#include "UI/SBGameHUD.h"
#include "UI/SBTouchControls.h"

#include "Character/SBWalkerCharacter.h"
#include "Environment/SBRideable.h"
#include "Gameplay/SBLoot.h"
#include "Gameplay/SBShipDrop.h"
#include "Gameplay/SBBots.h"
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
    const FLinearColor HudYellow(1.0f, 0.85f, 0.1f, 1.0f);
    const FLinearColor HudRed(0.85f, 0.10f, 0.08f, 1.0f);
}

void ASBGameHUD::BeginPlay()
{
    if (SBTouchControls::ShouldShow() && PlayerOwner) { SBTouchControls::Install(PlayerOwner); }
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
        Label(Txt, X, Y + 2.0f * Ui, bMajor ? 1.0f : 0.75f, N == 0 ? HudRed : (bMajor ? White : Soft), true);
    }
    // beech ka nishaan + abhi ki disha
    FCanvasTriangleItem Mark(FVector2D(Cx, Y + Hgt + 2.0f * Ui), FVector2D(Cx - 7.0f * Ui, Y + Hgt + 12.0f * Ui), FVector2D(Cx + 7.0f * Ui, Y + Hgt + 12.0f * Ui), GWhiteTexture);
    Mark.SetColor(HudYellow);
    Canvas->DrawItem(Mark);
    Box(Cx - 26.0f * Ui, Y + Hgt + 14.0f * Ui, 52.0f * Ui, 22.0f * Ui, Dark);
    Label(FString::FromInt(FMath::RoundToInt(Bearing) % 360), Cx, Y + Hgt + 15.0f * Ui, 0.95f, HudYellow, true);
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
        DrawSoundMarks(Pos, BoxSz, Me, U0, V0, Span);
        DrawArrow(Me, ViewYaw, 10.0f * Ui, HudYellow);
    }
    Label(TEXT("N"), Pos.X + BoxSz * 0.5f, Pos.Y + 2.0f * Ui, 0.8f, HudRed, true);

    // ALIVE / KILLED
    int32 Alive = 0;
    for (TActorIterator<ASBWalkerCharacter> It(GetWorld()); It; ++It) { if (!It->IsDead()) { ++Alive; } }
    if (const ASBMatchDirector* D = ASBMatchDirector::Get(GetWorld())) { if (!D->BotsSpawned()) { Alive = D->BotCount + 1; } }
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
    DrawArrow(Pos + UV * Size, ViewYaw, 16.0f * Ui, HudYellow);
    Label(TEXT("MAP  (press M to close)"), Pos.X, Pos.Y - 26.0f * Ui, 1.1f, White);
    const int32 Col = FMath::Clamp(int32(UV.X * 10.0f), 0, 9), Row = FMath::Clamp(int32(UV.Y * 10.0f), 0, 9);
    Label(FString::Printf(TEXT("You are here: %c%d"), TEXT("ABCDEFGHIJ")[Col], Row + 1), Pos.X + Size - 200.0f * Ui, Pos.Y - 26.0f * Ui, 1.1f, HudYellow);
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
    Box(X + 30.0f * Ui, Y + 27.0f * Ui, (Wd - 40.0f * Ui) * Hp, 6.0f * Ui, Hp < 0.3f ? HudRed : White);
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
    Box(Cx - BarW * 0.5f, BarY, BarW * Hp, BarH, Hp < 0.3f ? HudRed : White);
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
        const bool bGun = (i == 0 && Me && Me->bHasMac10);
        if (bGun) { Box(X, SlotY, SlotW, 2.0f * Ui, HudYellow); }
        Label(bGun ? TEXT("MAC-10") : TEXT("EMPTY"), X + SlotW * 0.5f, SlotY + 10.0f * Ui, 1.0f, bGun ? White : Soft, true);
        Label(bGun ? FString::Printf(TEXT("%d / %d"), Me->Mag, Me->Ammo) : FString(TEXT("0 / 0")), X + SlotW * 0.5f, SlotY + 32.0f * Ui, 0.75f, bGun ? HudYellow : Soft, true);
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
        const int32 Lv = !Me ? 0 : (i == 0 ? Me->HelmetLv : (i == 1 ? Me->VestLv : Me->BagLv));
        if (Lv > 0) { Box(X, Y + 42.0f * Ui, 60.0f * Ui, 2.0f * Ui, Lv == 3 ? FLinearColor(0.75f, 0.3f, 1.0f, 1.0f) : (Lv == 2 ? FLinearColor(0.3f, 0.6f, 1.0f, 1.0f) : White)); }
        Label(FString::Printf(TEXT("Lv.%d"), Lv), X + 30.0f * Ui, Y + 22.0f * Ui, 0.75f, Lv > 0 ? White : Soft, true);
    }
    // meds / grenade (daayein)
    const TCHAR* Items[] = { TEXT("MEDS"), TEXT("THROW") };
    for (int32 i = 0; i < 2; ++i)
    {
        const float X = Cx + BarW * 0.5f + 10.0f * Ui + i * 66.0f * Ui, Y = BarY - 30.0f * Ui;
        Box(X, Y, 60.0f * Ui, 44.0f * Ui, Shade);
        Label(Items[i], X + 30.0f * Ui, Y + 4.0f * Ui, 0.65f, Soft, true);
        const int32 N = (i == 0 && Me) ? Me->Bandages + Me->FirstAids + Me->Drinks : 0;
        Label(FString::Printf(TEXT("x%d"), N), X + 30.0f * Ui, Y + 22.0f * Ui, 0.75f, White, true);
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
        Box(X + 60.0f * Ui, Y + 89.0f * Ui, (Wd - 75.0f * Ui) * F, 8.0f * Ui, F < 0.2f ? HudRed : HudYellow);
    }
    Label(TEXT("[E] EXIT VEHICLE"), Canvas->ClipX * 0.5f + 320.0f * Ui, H * 0.55f, 0.95f, White, false);
}

// ------------------------------------------------------------------ gaadi ke paas: "[E] RIDE"
void ASBGameHUD::DrawInteract(const ASBWalkerCharacter* Me)
{
    // loot: "[F] PICK UP ..."
    if (const ASBLootPickup* Loot = Me->FindNearestLoot())
    {
        const float X = Canvas->ClipX * 0.5f + 160.0f * Ui, Y = Canvas->ClipY * 0.55f + 48.0f * Ui;
        Box(X, Y, 300.0f * Ui, 40.0f * Ui, Dark);
        Box(X + 8.0f * Ui, Y + 7.0f * Ui, 26.0f * Ui, 26.0f * Ui, HudYellow);
        Label(TEXT("F"), X + 21.0f * Ui, Y + 10.0f * Ui, 1.0f, FLinearColor::Black, true);
        Label(FString::Printf(TEXT("PICK UP  %s"), *Loot->DisplayName()), X + 44.0f * Ui, Y + 10.0f * Ui, 1.0f, White);
    }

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

    for (TActorIterator<ASBShipDrop> It(GetWorld()); It; ++It)
    {
        if (It->GetPhase() == 1)                                  // cinematic: sirf parde + title
        {
            const float Cx0 = Canvas->ClipX * 0.5f;
            Box(0, Canvas->ClipY - 120.0f * Ui, Canvas->ClipX, 120.0f * Ui, FLinearColor(0, 0, 0, 1.0f));
            Box(0, 0, Canvas->ClipX, 90.0f * Ui, FLinearColor(0, 0, 0, 1.0f));
            Label(TEXT("ANDHERA DWEEP"), Cx0, Canvas->ClipY - 104.0f * Ui, 2.2f, FLinearColor(0.85f, 0.1f, 0.08f, 1.0f), true, true);
            Label(TEXT("The ship sails into the night...   survive until dawn"), Cx0, Canvas->ClipY - 44.0f * Ui, 0.9f, Soft, true);
            return;
        }
    }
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
        DrawCombat(Me);
        DrawInteract(Me);
    }

    DrawMatch(Me);
    if (Me && Me->IsDead()) { return; }

    // ship par: "F se koodo" + bacha samay
    for (TActorIterator<ASBShipDrop> It(GetWorld()); It; ++It)
    {
        const float Cx0 = Canvas->ClipX * 0.5f;
        if (It->GetPhase() == 0)                                  // waiting area: countdown
        {
            const int32 L = FMath::CeilToInt(It->WaitLeft());
            Box(Cx0 - 200.0f * Ui, 90.0f * Ui, 400.0f * Ui, 70.0f * Ui, Dark);
            Label(TEXT("PRATIKSHA TAPU  -  WARM UP (NO DAMAGE)"), Cx0, 96.0f * Ui, 0.8f, Soft, true);
            Label(FString::Printf(TEXT("MATCH STARTS IN  0:%02d"), L), Cx0, 120.0f * Ui, 1.2f, HudYellow, true);
            continue;
        }
        if (It->GetPhase() == 1)                                  // cinematic: bada title
        {
            Box(0, Canvas->ClipY - 120.0f * Ui, Canvas->ClipX, 120.0f * Ui, FLinearColor(0, 0, 0, 0.85f));
            Box(0, 0, Canvas->ClipX, 90.0f * Ui, FLinearColor(0, 0, 0, 0.85f));
            Label(TEXT("ANDHERA DWEEP"), Cx0, Canvas->ClipY - 100.0f * Ui, 1.6f, FLinearColor(0.85f, 0.1f, 0.08f, 1.0f), true, true);
            Label(TEXT("The ship sails into the night...   survive until dawn"), Cx0, Canvas->ClipY - 48.0f * Ui, 0.9f, Soft, true);
            return;                                               // baaki HUD chhupao (film jaisa)
        }
        if (It->GetPhase() != 2 || !It->IsBoarded()) { continue; }
        const float Cx = Canvas->ClipX * 0.5f, Y = Canvas->ClipY * 0.30f;
        const int32 Left = FMath::CeilToInt(It->TimeLeft());
        Box(Cx - 260.0f * Ui, Y, 520.0f * Ui, 86.0f * Ui, Dark);
        Label(TEXT("ON THE SHIP TO ANDHERA DWEEP"), Cx, Y + 8.0f * Ui, 0.9f, Soft, true);
        Box(Cx - 150.0f * Ui, Y + 38.0f * Ui, 34.0f * Ui, 34.0f * Ui, HudYellow);
        Label(TEXT("F"), Cx - 133.0f * Ui, Y + 43.0f * Ui, 1.1f, FLinearColor::Black, true);
        Label(FString::Printf(TEXT("JUMP OFF    (auto in %d:%02d)"), Left / 60, Left % 60), Cx - 106.0f * Ui, Y + 44.0f * Ui, 1.05f, White);
    }
    if (Me && Me->bSwimming)
    {
        Label(TEXT("SWIMMING - head for the shore"), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.25f, 0.95f, FLinearColor(0.6f, 0.85f, 1.0f, 1.0f), true);
    }

    // loot / dawai ka sandesh (2.5 s)
    if (Me && FPlatformTime::Seconds() - Me->MessageTime < 2.5)
    {
        const float Y = Canvas->ClipY * 0.68f;
        Box(Canvas->ClipX * 0.5f - 220.0f * Ui, Y, 440.0f * Ui, 34.0f * Ui, Dark);
        Label(Me->LastMessage, Canvas->ClipX * 0.5f, Y + 7.0f * Ui, 0.95f, White, true);
    }
    if (Me && !Vehicle)
    {
        Label(TEXT("LMB: Fire  RMB: Aim  R: Reload  F: Pick up  H: Heal  E: Ride  M: Map"), Canvas->ClipX - 640.0f * Ui, Canvas->ClipY - 26.0f * Ui, 0.7f, Soft, false);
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

// ------------------------------------------------------------------ ladai: crosshair, hit marker, reload, chot ki disha
void ASBGameHUD::DrawCombat(const ASBWalkerCharacter* Me)
{
    const float Cx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY * 0.5f;
    const double Now = FPlatformTime::Seconds();
    if (Me->IsDead()) { return; }
    if (!Me->bHasMac10)
    {
        Box(Cx - 2.0f * Ui, Cy - 2.0f * Ui, 4.0f * Ui, 4.0f * Ui, FLinearColor(1, 1, 1, 0.85f));
    }
    else
    {
        // 4 lakeerein: faila-pan jitna, utna door
        const float Gap = (6.0f + Me->CurrentSpread() * 9.0f) * Ui, Len = 9.0f * Ui, T = 2.0f * Ui;
        const FLinearColor C(1, 1, 1, 0.9f);
        Box(Cx - T * 0.5f, Cy - Gap - Len, T, Len, C);
        Box(Cx - T * 0.5f, Cy + Gap, T, Len, C);
        Box(Cx - Gap - Len, Cy - T * 0.5f, Len, T, C);
        Box(Cx + Gap, Cy - T * 0.5f, Len, T, C);
        Box(Cx - 1.0f * Ui, Cy - 1.0f * Ui, 2.0f * Ui, 2.0f * Ui, C);
    }
    // goli lagi: X (maar diya = laal)
    if (Now - Me->HitMarkerTime < 0.18)
    {
        const FLinearColor C = Me->bLastHitKill ? HudRed : (Me->bLastHitHead ? HudYellow : White);
        for (int32 i = 0; i < 4; ++i)
        {
            const float Sx = (i % 2 == 0) ? 1.0f : -1.0f, Sy = (i < 2) ? 1.0f : -1.0f;
            Canvas->K2_DrawLine(FVector2D(Cx + Sx * 6.0f * Ui, Cy + Sy * 6.0f * Ui), FVector2D(Cx + Sx * 14.0f * Ui, Cy + Sy * 14.0f * Ui), 2.5f * Ui, C);
        }
    }
    if (Me->IsReloading())
    {
        Label(TEXT("RELOADING"), Cx, Cy + 40.0f * Ui, 0.85f, White, true);
        Box(Cx - 60.0f * Ui, Cy + 62.0f * Ui, 120.0f * Ui, 4.0f * Ui, Dark);
        Box(Cx - 60.0f * Ui, Cy + 62.0f * Ui, 120.0f * Ui * Me->ReloadProgress(), 4.0f * Ui, HudYellow);
    }
    else if (Me->bHasMac10 && Me->Mag == 0)
    {
        Label(Me->Ammo > 0 ? TEXT("PRESS R TO RELOAD") : TEXT("NO AMMO"), Cx, Cy + 40.0f * Ui, 0.85f, HudRed, true);
    }
    // chot: kinaare laal + kis taraf se
    const float Hurt = 1.0f - float(Now - Me->DamagedTime) / 0.6f;
    if (Hurt > 0.0f)
    {
        const FLinearColor C(0.8f, 0.0f, 0.0f, 0.35f * Hurt);
        Box(0, 0, Canvas->ClipX, 30.0f * Ui, C);
        Box(0, Canvas->ClipY - 30.0f * Ui, Canvas->ClipX, 30.0f * Ui, C);
        Box(0, 0, 30.0f * Ui, Canvas->ClipY, C);
        Box(Canvas->ClipX - 30.0f * Ui, 0, 30.0f * Ui, Canvas->ClipY, C);
        const float Yaw = (Me->DamageFrom - Me->GetActorLocation()).Rotation().Yaw - PlayerOwner->GetControlRotation().Yaw;
        const float R = FMath::DegreesToRadians(Yaw);
        DrawArrow(FVector2D(Cx + FMath::Sin(R) * 150.0f * Ui, Cy - FMath::Cos(R) * 150.0f * Ui), Yaw, 18.0f * Ui, FLinearColor(1, 0.1f, 0.05f, Hurt));
    }
}

// ------------------------------------------------------------------ match: zinda, kills, kill feed, goli ki lakeer, nateeja
void ASBGameHUD::DrawMatch(const ASBWalkerCharacter* Me)
{
    ASBMatchDirector* D = ASBMatchDirector::Get(GetWorld());
    if (!D) { return; }
    // goli ki lakeer (tracer)
    for (const FSBTracer& T : D->Tracers)
    {
        FVector2D A, B;
        if (PlayerOwner->ProjectWorldLocationToScreen(T.A, A) && PlayerOwner->ProjectWorldLocationToScreen(T.B, B))
        {
            Canvas->K2_DrawLine(A, B, 1.5f, FLinearColor(1.0f, 0.85f, 0.45f, 0.8f));
        }
    }
    const float W = Canvas->ClipX;
    // kill feed (baayein, team ke neeche)
    float FY = 100.0f * Ui;
    for (const FSBKillLine& K : D->Feed)
    {
        Box(22.0f * Ui, FY, 380.0f * Ui, 24.0f * Ui, Shade);
        Label(K.Text, 30.0f * Ui, FY + 4.0f * Ui, 0.75f, K.bPlayer ? HudYellow : White);
        FY += 28.0f * Ui;
    }
    // nateeja
    if (D->PlayerRank > 0)
    {
        const float Cx = W * 0.5f, H = Canvas->ClipY;
        Box(0, H * 0.30f, W, 210.0f * Ui, FLinearColor(0, 0, 0, 0.75f));
        if (D->PlayerRank == 1)
        {
            Label(TEXT("#1  -  LAST ONE STANDING"), Cx, H * 0.30f + 30.0f * Ui, 1.8f, HudYellow, true, true);
            Label(TEXT("You survived the night on Andhera Dweep"), Cx, H * 0.30f + 95.0f * Ui, 1.0f, White, true);
        }
        else
        {
            Label(TEXT("YOU DIED"), Cx, H * 0.30f + 30.0f * Ui, 1.8f, HudRed, true, true);
            Label(FString::Printf(TEXT("Rank  #%d  of  %d"), D->PlayerRank, D->TotalCount()), Cx, H * 0.30f + 95.0f * Ui, 1.1f, White, true);
        }
        Label(FString::Printf(TEXT("Kills: %d        Returning to lobby in %d..."), Me ? Me->Kills : 0, FMath::CeilToInt(D->SecondsToLobby())), Cx, H * 0.30f + 140.0f * Ui, 0.9f, Soft, true);
    }
}

// ------------------------------------------------------------------ minimap: paas ke dushman ki awaaz (pair / gaadi / goli)
void ASBGameHUD::DrawSoundMarks(const FVector2D& Pos, float BoxSz, const FVector2D& MePx, float U0, float V0, float Span)
{
    const APawn* Pawn = PlayerOwner->GetPawn();
    if (!Pawn) { return; }
    const FVector MyLoc = Pawn->GetActorLocation();
    const double Now = GetWorld()->GetTimeSeconds();
    const float Pulse = 0.65f + 0.35f * FMath::Sin(float(Now) * 9.0f);
    for (TActorIterator<ASBWalkerCharacter> It(GetWorld()); It; ++It)
    {
        const ASBWalkerCharacter* W = *It;
        if (W->IsDead() || W->IsPlayerControlled()) { continue; }
        const FVector L = W->GetActorLocation();
        const float D = FVector::Dist(L, MyLoc);
        const ASBRideable* V = W->GetRiding();
        const bool bShot = Now - W->LastShotTime < 1.5 && D < 20000.0f;            // goli: 200 m
        const bool bCar = V && FMath::Abs(V->GetSpeed()) > 100.0f && D < 15000.0f; // gaadi: 150 m
        const bool bStep = !V && W->GetVelocity().Size2D() > 120.0f && D < 5000.0f; // pair: 50 m (chalna/daudna/tairna)
        if (!bShot && !bCar && !bStep) { continue; }

        // nishaan: asli disha, beech se kam se kam thoda door (paas wale bhi dikhen)
        const FVector2D UVe = WorldToUV(L);
        FVector2D Px = Pos + FVector2D((UVe.X - U0) / Span, (UVe.Y - V0) / Span) * BoxSz;
        FVector2D Off = Px - MePx;
        const float MinR = 26.0f * Ui;
        if (Off.Size() < MinR) { Off = Off.GetSafeNormal() * MinR; if (Off.IsNearlyZero()) { Off = FVector2D(0, -MinR); } }
        Px = MePx + Off;
        Px.X = FMath::Clamp(Px.X, Pos.X + 8.0f * Ui, Pos.X + BoxSz - 8.0f * Ui);
        Px.Y = FMath::Clamp(Px.Y, Pos.Y + 8.0f * Ui, Pos.Y + BoxSz - 8.0f * Ui);
        const float S = Ui;
        if (bShot)
        {
            // goli: laal-peela tara
            const FLinearColor C(1.0f, 0.35f, 0.1f, Pulse);
            for (int32 i = 0; i < 4; ++i)
            {
                const float A = FMath::DegreesToRadians(45.0f * i);
                const FVector2D Dd(FMath::Cos(A), FMath::Sin(A));
                Canvas->K2_DrawLine(Px - Dd * 7.0f * S, Px + Dd * 7.0f * S, 2.0f * S, C);
            }
        }
        else if (bCar)
        {
            // gaadi: dabba + 2 pahiye
            const FLinearColor C(1.0f, 0.75f, 0.2f, Pulse);
            Box(Px.X - 8.0f * S, Px.Y - 4.0f * S, 16.0f * S, 7.0f * S, C);
            Box(Px.X - 6.0f * S, Px.Y + 3.0f * S, 4.0f * S, 4.0f * S, FLinearColor(0.1f, 0.1f, 0.1f, Pulse));
            Box(Px.X + 2.0f * S, Px.Y + 3.0f * S, 4.0f * S, 4.0f * S, FLinearColor(0.1f, 0.1f, 0.1f, Pulse));
        }
        else
        {
            // pair: do chhote panje (aage-peeche)
            const FLinearColor C(1.0f, 1.0f, 1.0f, Pulse);
            Box(Px.X - 5.0f * S, Px.Y - 1.0f * S, 4.0f * S, 7.0f * S, C);
            Box(Px.X + 1.0f * S, Px.Y - 6.0f * S, 4.0f * S, 7.0f * S, C);
        }
    }
}
