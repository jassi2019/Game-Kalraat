// Copyright StormBreaker Games. All Rights Reserved.

#include "UI/SBTouchControls.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/IInputInterface.h"
#include "HAL/PlatformMisc.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    TSharedPtr<SWidget> GTouchRoot;
    TWeakObjectPtr<APlayerController> GTouchPC;

    void SendKey(const FKey& Key, EInputEvent Event)
    {
        APlayerController* PC = GTouchPC.Get();
        if (!PC || !GEngine || !GEngine->GameViewport) { return; }
        const FInputDeviceId Device = FInputDeviceId::CreateFromInternalId(0);   // pehla (default) device
        FInputKeyEventArgs Args(GEngine->GameViewport->Viewport, Device, Key, Event, 1.0f, false, FPlatformTime::Cycles64());
        PC->InputKey(Args);
    }

    /** Gol, adha-paardarshi touch button. Dabate hi Pressed, chhodte hi Released. */
    TSharedRef<SWidget> TouchButton(const TCHAR* Label, const FKey Key, float Size, const FLinearColor& Tint, bool bHold = true)
    {
        static TArray<TSharedPtr<FButtonStyle>> Styles;
        TSharedPtr<FButtonStyle> Style = MakeShared<FButtonStyle>();
        Style->SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.02f, 0.03f, 0.45f), Size * 0.5f, Tint, 2.0f));
        Style->SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.02f, 0.03f, 0.45f), Size * 0.5f, Tint, 2.0f));
        Style->SetPressed(FSlateRoundedBoxBrush(Tint * FLinearColor(1, 1, 1, 0.55f), Size * 0.5f, Tint, 3.0f));
        Style->SetNormalPadding(FMargin(0)); Style->SetPressedPadding(FMargin(0));
        Styles.Add(Style);
        const FKey K = Key;
        return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
            [
                SNew(SButton).ButtonStyle(Style.Get()).IsFocusable(false).ClickMethod(EButtonClickMethod::MouseDown).TouchMethod(EButtonTouchMethod::Down)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                .OnPressed_Lambda([K]() { SendKey(K, IE_Pressed); })
                .OnReleased_Lambda([K, bHold]() { SendKey(K, IE_Released); })
                [
                    SNew(STextBlock).Text(FText::FromString(Label)).ColorAndOpacity(FLinearColor::White)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt(Size * 0.17f)))
                    .ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.7f))
                ]
            ];
    }

    /** Canvas par anchor (0-1 screen) + pixel offset se rakho. */
    void Place(const TSharedRef<SConstraintCanvas>& C, float AX, float AY, float OffX, float OffY, TSharedRef<SWidget> W)
    {
        C->AddSlot()
            .Anchors(FAnchors(AX, AY))
            .Alignment(FVector2D(0.5f, 0.5f))
            .Offset(FMargin(OffX, OffY, 0, 0))
            .AutoSize(true)
            [ W ];
    }
}

bool SBTouchControls::ShouldShow()
{
#if PLATFORM_ANDROID || PLATFORM_IOS
    return true;
#else
    return FParse::Param(FCommandLine::Get(), TEXT("Touch"));
#endif
}

void SBTouchControls::Install(APlayerController* PC)
{
    if (!PC || !GEngine || !GEngine->GameViewport) { return; }
    GTouchPC = PC;
    Remove();                                   // naya level = naya viewport: purana hatao, phir lagao

    const FLinearColor TcRed(1.0f, 0.25f, 0.2f, 0.9f);
    const FLinearColor TcGold(1.0f, 0.76f, 0.16f, 0.9f);
    const FLinearColor TcWhite(1, 1, 1, 0.75f);
    const FLinearColor TcGreen(0.4f, 1.0f, 0.5f, 0.85f);

    // Right joystick (camera) neeche-daayen kone mein hai; buttons uske upar/baayen.
    TSharedRef<SConstraintCanvas> C = SNew(SConstraintCanvas);
    // daayen: bada FIRE, upar AIM, side mein JUMP / RELOAD
    Place(C, 1.0f, 0.5f, -120.0f, -10.0f, TouchButton(TEXT("FIRE"), EKeys::Gamepad_RightTrigger, 130.0f, TcRed));
    Place(C, 1.0f, 0.5f, -120.0f, -150.0f, TouchButton(TEXT("AIM"), EKeys::Gamepad_LeftTrigger, 90.0f, TcWhite));
    Place(C, 1.0f, 0.5f, -250.0f, 40.0f, TouchButton(TEXT("JUMP"), EKeys::Gamepad_FaceButton_Bottom, 90.0f, TcWhite));
    Place(C, 1.0f, 0.5f, -250.0f, -90.0f, TouchButton(TEXT("RELOAD"), EKeys::Gamepad_FaceButton_Right, 80.0f, TcWhite));
    // beech-daayen: PICK (F: uthao / ship se koodo) aur RIDE (E: gaadi par baitho / utro)
    Place(C, 0.5f, 0.5f, 170.0f, 60.0f, TouchButton(TEXT("PICK"), EKeys::Gamepad_FaceButton_Top, 86.0f, TcGold));
    Place(C, 0.5f, 0.5f, 270.0f, 60.0f, TouchButton(TEXT("RIDE"), EKeys::Gamepad_FaceButton_Left, 86.0f, TcGold));
    // baayen: doosra FIRE (BGMI jaisa), RUN
    Place(C, 0.0f, 0.5f, 120.0f, -120.0f, TouchButton(TEXT("FIRE"), EKeys::Gamepad_RightTrigger, 90.0f, TcRed));
    Place(C, 0.0f, 0.5f, 230.0f, -40.0f, TouchButton(TEXT("RUN"), EKeys::Gamepad_LeftThumbstick, 76.0f, TcWhite));
    // neeche-beech: HEAL; upar-daayen (minimap ke baayen): MAP
    Place(C, 0.5f, 1.0f, -260.0f, -140.0f, TouchButton(TEXT("HEAL"), EKeys::Gamepad_DPad_Up, 76.0f, TcGreen));
    Place(C, 1.0f, 0.0f, -300.0f, 110.0f, TouchButton(TEXT("MAP"), EKeys::Gamepad_Special_Left, 70.0f, TcWhite));
    GTouchRoot = C;

    GEngine->GameViewport->AddViewportWidgetContent(GTouchRoot.ToSharedRef(), 50);
}

void SBTouchControls::Remove()
{
    if (GTouchRoot.IsValid() && GEngine && GEngine->GameViewport)
    {
        GEngine->GameViewport->RemoveViewportWidgetContent(GTouchRoot.ToSharedRef());
    }
    GTouchRoot.Reset();
}
