// Copyright StormBreaker Games. All Rights Reserved.
//
// Front-end, BGMI jaisa flow aur layout (apni art + naam ke saath):
//   Studio splash -> Health notice -> Loading (bar + tips) -> Login (Guest + terms) ->
//   Create Character (pehli baar) -> Lobby (top bar, currency, START, mode, wardrobe) -> Matching -> Match

#include "UI/FrontEnd/SBFrontEndPlayerController.h"

#include "UI/FrontEnd/SBProfileSave.h"

#include "Animation/AnimSequence.h"
#include "Components/PoseableMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Animation/SkeletalMeshActor.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/SpectatorPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "TimerManager.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"

namespace
{
    // BGMI jaisa rang: safed text, peela accent, kaale/neele adhe-paardarshi panel
    const FLinearColor Yellow(1.0f, 0.76f, 0.16f, 1.0f);
    const FLinearColor TextWhite(0.95f, 0.95f, 0.95f, 1.0f);
    const FLinearColor TextDim(0.70f, 0.72f, 0.76f, 1.0f);
    const FLinearColor TextDark(0.10f, 0.08f, 0.04f, 1.0f);
    const FLinearColor PanelCol(0.03f, 0.04f, 0.07f, 0.62f);
    const FLinearColor PanelSolid(0.06f, 0.07f, 0.10f, 0.94f);
    const FLinearColor Red(0.85f, 0.12f, 0.10f, 1.0f);

    FSlateFontInfo Font(int32 Size, const TCHAR* Weight = TEXT("Bold"))
    {
        return FCoreStyle::GetDefaultFontStyle(Weight, Size);
    }

    /** Gol kono wala rangeen brush (cache mein rehta hai). */
    const FSlateBrush* Round(const FLinearColor& Fill, float Radius = 6.0f, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineW = 0.0f)
    {
        static TArray<TUniquePtr<FSlateRoundedBoxBrush>> Cache;
        Cache.Add(MakeUnique<FSlateRoundedBoxBrush>(Fill, Radius, Outline, OutlineW));
        return Cache.Last().Get();
    }

    const FButtonStyle& NoBorder()
    {
        return FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    }

    const FProgressBarStyle& BarStyle()
    {
        static FProgressBarStyle Style = []()
        {
            FProgressBarStyle S;
            S.SetBackgroundImage(FSlateColorBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f)));
            S.SetFillImage(FSlateColorBrush(FLinearColor::White));
            S.SetMarqueeImage(FSlateColorBrush(FLinearColor::White));
            return S;
        }();
        return Style;
    }

    TSharedRef<STextBlock> Txt(const FString& S, int32 Size, const FLinearColor& Col = TextWhite, const TCHAR* Weight = TEXT("Bold"))
    {
        return SNew(STextBlock).Text(FText::FromString(S)).Font(Font(Size, Weight)).ColorAndOpacity(Col)
            .ShadowOffset(FVector2D(1.0f, 1.0f)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.6f));
    }

    /** Saada gol-kona button (dark ya chuna hua = peela). */
    TSharedRef<SWidget> FlatButton(const FString& Label, FOnClicked OnClick, int32 FontSize, TAttribute<bool> Selected, TAttribute<bool> Enabled = true, float MinW = 0.0f)
    {
        const FSlateBrush* On = Round(Yellow, 6.0f);
        const FSlateBrush* Off = Round(FLinearColor(0.10f, 0.11f, 0.14f, 0.85f), 6.0f, FLinearColor(1, 1, 1, 0.18f), 1.0f);
        return SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0).IsEnabled(Enabled).OnClicked(OnClick)
            [
                SNew(SBorder)
                .BorderImage_Lambda([Selected, On, Off]() { return Selected.Get() ? On : Off; })
                .Padding(FMargin(22.0f, 10.0f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [
                    SNew(SBox).MinDesiredWidth(MinW).HAlign(HAlign_Center)
                    [
                        SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(FontSize))
                        .ColorAndOpacity_Lambda([Selected, Enabled]()
                        {
                            if (!Enabled.Get()) { return FSlateColor(FLinearColor(0.5f, 0.5f, 0.52f, 1.0f)); }
                            return FSlateColor(Selected.Get() ? TextDark : TextWhite);
                        })
                    ]
                ]
            ];
    }
}

// ---------------------------------------------------------------- lobby ka parda: udti chingaariyan + character ghumana
class SLobbyBackdrop : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SLobbyBackdrop) {}
        SLATE_ARGUMENT(TFunction<void(float)>, OnDrag)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        OnDrag = Args._OnDrag;
        // har frame dobara banao (chingaariyan chalti rahein)
        RegisterActiveTimer(0.0f, FWidgetActiveTimerDelegate::CreateLambda([](double, float) { return EActiveTimerReturnType::Continue; }));
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(64.0f, 64.0f); }

    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Clip, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
    {
        const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
        const FVector2D Sz = Geo.GetLocalSize();
        const double T = FPlatformTime::Seconds();
        auto R = [](int32 i, int32 k) { const float V = FMath::Sin(i * 12.9898f + k * 78.233f) * 43758.5453f; return V - FMath::FloorToFloat(V); };
        for (int32 i = 0; i < 46; ++i)
        {
            const float Speed = 22.0f + R(i, 2) * 46.0f;                       // px/s upar
            const float Life = float(Sz.Y) * 0.8f / Speed;
            const float P = FMath::Fmod(float(T) + R(i, 3) * Life, Life) / Life;   // 0..1
            const float X = R(i, 1) * float(Sz.X) + FMath::Sin(float(T) * 0.9f + i) * 26.0f * P;
            const float Y = float(Sz.Y) * (1.02f - P * 0.8f);
            const float A = FMath::Sin(P * PI) * (0.35f + 0.55f * R(i, 4));
            const float S = 2.0f + R(i, 5) * 3.5f;
            FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(FVector2f(S, S), FSlateLayoutTransform(FVector2f(X, Y))),
                White, ESlateDrawEffect::None, FLinearColor(1.0f, 0.45f + 0.25f * R(i, 6), 0.12f, A));
        }
        return Layer;
    }

    virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& E) override
    {
        if (E.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
        bDrag = true;
        LastX = E.GetScreenSpacePosition().X;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& E) override
    {
        if (!bDrag || !HasMouseCapture()) { return FReply::Unhandled(); }
        const float X = E.GetScreenSpacePosition().X;
        if (OnDrag) { OnDrag(X - LastX); }
        LastX = X;
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& E) override
    {
        bDrag = false;
        return FReply::Handled().ReleaseMouseCapture();
    }

private:
    TFunction<void(float)> OnDrag;
    bool bDrag = false;
    float LastX = 0.0f;
};

ASBFrontEndPlayerController::ASBFrontEndPlayerController()
{
    bShowMouseCursor = true;
}

ASBFrontEndGameMode::ASBFrontEndGameMode()
{
    PlayerControllerClass = ASBFrontEndPlayerController::StaticClass();
    DefaultPawnClass = ASpectatorPawn::StaticClass();
}

const FSlateBrush* ASBFrontEndPlayerController::Brush(const TCHAR* Name)
{
    if (TSharedPtr<FSlateBrush>* Found = Brushes.Find(Name))
    {
        return Found->Get();
    }
    TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>();
    // "T_FE_X" -> /Game/UI/FrontEnd/T_FE_X ;  "/Game/..." poora path bhi chalega
    const FString N(Name);
    const FString Path = N.StartsWith(TEXT("/")) ? N : FString::Printf(TEXT("/Game/UI/FrontEnd/%s.%s"), Name, Name);
    if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path))
    {
        Textures.Add(Tex);
        B->SetResourceObject(Tex);
        B->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
        B->DrawAs = ESlateBrushDrawType::Image;
    }
    else
    {
        B->DrawAs = ESlateBrushDrawType::NoDrawType;
    }
    Brushes.Add(N, B);
    return B.Get();
}

// ---------------------------------------------------------------- HELPERS
TSharedRef<SWidget> ASBFrontEndPlayerController::Icon(const TCHAR* Tex, float Size, FLinearColor Tint)
{
    return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[ SNew(SImage).Image(Brush(Tex)).ColorAndOpacity(Tint) ];
}

TSharedRef<SWidget> ASBFrontEndPlayerController::IconButton(const TCHAR* Tex, const TCHAR* Label, FOnClicked OnClick, float Size)
{
    return SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(FMargin(8.0f, 4.0f)).OnClicked(OnClick)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(SBorder).BorderImage(Round(FLinearColor(0.02f, 0.03f, 0.06f, 0.55f), Size * 0.5f + 8.0f)).Padding(8.0f)
                [
                    Icon(Tex, Size)
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3, 0, 0)
            [
                Txt(Label, 11)
            ]
        ];
}

TSharedRef<SWidget> ASBFrontEndPlayerController::YellowButton(TAttribute<FText> Label, FOnClicked OnClick, int32 FontSize, float W, float H, TAttribute<bool> Enabled)
{
    return SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0).OnClicked(OnClick).IsEnabled(Enabled)
        [
            SNew(SBox).WidthOverride(W).HeightOverride(H)
            [
                SNew(SOverlay)
                + SOverlay::Slot()[ SNew(SImage).Image(Brush(TEXT("T_FE_Btn_Yellow"))).ColorAndOpacity_Lambda([Enabled]() { return FSlateColor(Enabled.Get() ? FLinearColor::White : FLinearColor(0.45f, 0.45f, 0.45f, 1.0f)); }) ]
                + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                [
                    SNew(STextBlock).Text(Label).Font(Font(FontSize)).ColorAndOpacity(TextDark)
                ]
            ]
        ];
}

TSharedRef<SWidget> ASBFrontEndPlayerController::TopBar(const TCHAR* Title, FOnClicked OnBack)
{
    return SNew(SBorder).BorderImage(Round(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), 0.0f)).Padding(FMargin(20.0f, 10.0f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SButton).ButtonStyle(&NoBorder()).OnClicked(OnBack)[ Icon(TEXT("T_FE_Ico_Back"), 34.0f) ]
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)
            [
                Txt(Title, 24)
            ]
            + SHorizontalBox::Slot().FillWidth(1.0f)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
            [
                Currency(TEXT("T_FE_Ico_Gold"), TAttribute<FText>::CreateWeakLambda(this, [this]() { return FText::AsNumber(Profile ? Profile->Gold : 0); }))
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                Currency(TEXT("T_FE_Ico_Shard"), TAttribute<FText>::CreateWeakLambda(this, [this]() { return FText::AsNumber(Profile ? Profile->Shards : 0); }))
            ]
        ];
}

TSharedRef<SWidget> ASBFrontEndPlayerController::Currency(const TCHAR* Tex, TAttribute<FText> Amount)
{
    return SNew(SBorder).BorderImage(Round(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), 16.0f, FLinearColor(1, 1, 1, 0.15f), 1.0f)).Padding(FMargin(6.0f, 3.0f, 4.0f, 3.0f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Icon(Tex, 24.0f) ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 10, 0)
            [
                SNew(SBox).MinDesiredWidth(54.0f)[ SNew(STextBlock).Text(Amount).Font(Font(14)).ColorAndOpacity(TextWhite) ]
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0)
                .OnClicked_Lambda([this]() { Toast(TEXT("Store coming soon")); return FReply::Handled(); })
                [
                    Icon(TEXT("T_FE_Ico_Plus"), 22.0f, Yellow)
                ]
            ]
        ];
}

void ASBFrontEndPlayerController::Toast(const FString& Message)
{
    ToastText = Message;
    ToastUntil = FPlatformTime::Seconds() + 2.2;
}

// ---------------------------------------------------------------- BASICS
void ASBFrontEndPlayerController::BeginPlay()
{
    Super::BeginPlay();
    ActivateTouchInterface(nullptr);            // lobby mein joystick nahi, sirf buttons (touch = click)
    if (!IsLocalController())
    {
        return;
    }
    Profile = USBProfileSave::Load();
    bAgreed = Profile ? Profile->bAgreedTerms : true;
    FInputModeUIOnly Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(Mode);
    ShowSplash();
}

void ASBFrontEndPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Current.IsValid() && GEngine && GEngine->GameViewport)
    {
        GEngine->GameViewport->RemoveViewportWidgetContent(Current.ToSharedRef());
    }
    Current.Reset();
    Super::EndPlay(Reason);
}

void ASBFrontEndPlayerController::SetScreen(TSharedRef<SWidget> Widget)
{
    if (!GEngine || !GEngine->GameViewport)
    {
        return;
    }
    if (Current.IsValid())
    {
        GEngine->GameViewport->RemoveViewportWidgetContent(Current.ToSharedRef());
    }
    bSettingsOpen = false;
    // har screen ke upar: chhota sandesh (toast)
    TSharedRef<SWidget> Wrapped = SNew(SOverlay)
        + SOverlay::Slot()[ Widget ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.0f, 110.0f, 0.0f, 0.0f)
        [
            SNew(SBorder).Visibility_Lambda([this]() { return FPlatformTime::Seconds() < ToastUntil ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
            .BorderImage(Round(FLinearColor(0.0f, 0.0f, 0.0f, 0.78f), 6.0f)).Padding(FMargin(26.0f, 10.0f))
            [
                SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(ToastText); }).Font(Font(16)).ColorAndOpacity(TextWhite)
            ]
        ];
    Current = Wrapped;
    GEngine->GameViewport->AddViewportWidgetContent(Wrapped, 10);
}

void ASBFrontEndPlayerController::UseLobbyCamera()
{
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("LobbyCam")))
        {
            SetViewTargetWithBlend(*It, 0.0f);
            if (!LobbyCam.IsValid()) { LobbyCam = *It; CamBase = It->GetActorLocation(); CamRotBase = It->GetActorRotation(); }
            break;
        }
    }
    for (TActorIterator<ASkeletalMeshActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("LobbyChar")) && !LobbyChar.IsValid()) { LobbyChar = *It; CharYawBase = It->GetActorRotation().Yaw; }
    }
    UpdateLobbyCharacter();
}

void ASBFrontEndPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    const float T = GetWorld()->GetTimeSeconds();
    // camera: dheere-dheere saans leta hua (film jaisa)
    if (ACameraActor* Cam = LobbyCam.Get())
    {
        Cam->SetActorLocationAndRotation(
            CamBase + FVector(FMath::Sin(T * 0.21f) * 10.0f, FMath::Sin(T * 0.17f) * 18.0f, FMath::Sin(T * 0.27f) * 5.0f),
            CamRotBase + FRotator(FMath::Sin(T * 0.19f) * 0.5f, FMath::Sin(T * 0.23f) * 0.7f, 0.0f));
    }
    // character: mouse se ghumaya hua, chhodne par dheere wapas
    if (ASkeletalMeshActor* Char = LobbyChar.Get())
    {
        CharSpin = FMath::FInterpTo(CharSpin, 0.0f, DeltaTime, 0.35f);
        Char->SetActorRotation(FRotator(0.0f, CharYawBase + CharSpin, 0.0f));
        FixLobbyPose();
    }
}

// ---------------------------------------------------------------- STUDIO SPLASH
void ASBFrontEndPlayerController::ShowSplash()
{
    SplashStart = FPlatformTime::Seconds();
    auto Fade = [this]() -> FLinearColor
    {
        const float T = float(FPlatformTime::Seconds() - SplashStart);
        const float A = FMath::Clamp(FMath::Min(T / 0.8f, (SplashSeconds - T) / 0.6f), 0.0f, 1.0f);
        return FLinearColor(1.0f, 1.0f, 1.0f, A);
    };
    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::Black) ]
        + SOverlay::Slot()[ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[ SNew(SImage).Image(Brush(TEXT("T_FE_Studio"))).ColorAndOpacity_Lambda(Fade) ] ]);
    GetWorldTimerManager().SetTimer(SplashTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ShowHealthNotice(); }), SplashSeconds, false);
}

// ---------------------------------------------------------------- HEALTH NOTICE (BGMI jaisa)
void ASBFrontEndPlayerController::ShowHealthNotice()
{
    SplashStart = FPlatformTime::Seconds();
    auto Fade = [this]() -> FSlateColor
    {
        const float T = float(FPlatformTime::Seconds() - SplashStart);
        return FSlateColor(FLinearColor(1, 1, 1, FMath::Clamp(FMath::Min(T / 0.5f, (3.0f - T) / 0.4f), 0.0f, 1.0f)));
    };
    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.93f, 0.93f, 0.93f, 1.0f)) ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).ColorAndOpacity_Lambda([Fade]() { return Fade().GetSpecifiedColor(); })
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 22)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("HEALTHY GAMING ADVISORY"))).Font(Font(26)).ColorAndOpacity(FLinearColor(0.12f, 0.12f, 0.14f, 1))
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(STextBlock).Justification(ETextJustify::Center).Font(Font(17, TEXT("Regular"))).ColorAndOpacity(FLinearColor(0.25f, 0.25f, 0.28f, 1))
                    .Text(FText::FromString(TEXT("This game contains horror themes and is intended for players aged 16+.\n"
                                                 "Play in moderation and take regular breaks.\n"
                                                 "This is a work of fiction. Any resemblance to real places or people is coincidental.")))
                ]
            ]
        ]);
    GetWorldTimerManager().SetTimer(SplashTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ShowTitle(); }), 3.0f, false);
}

// ---------------------------------------------------------------- LOADING + LOGIN
void ASBFrontEndPlayerController::ShowTitle()
{
    TitleStart = FPlatformTime::Seconds();
    static const TCHAR* Tips[] =
    {
        TEXT("Tip: Stay away from the swamps at night - you can hear things you cannot see."),
        TEXT("Tip: Press E near a bike or bullock cart to ride it."),
        TEXT("Tip: Press M to open the full map."),
        TEXT("Tip: Crows fly up when someone is near. Watch the sky."),
        TEXT("Tip: The temple on the hill is the safest place to hide - or is it?"),
    };
    auto Loaded = [this]() { return FPlatformTime::Seconds() - TitleStart >= TitleSeconds; };
    auto Progress = [this]() -> TOptional<float>
    {
        const float T = float(FPlatformTime::Seconds() - TitleStart) / FMath::Max(TitleSeconds, 0.1f);
        return FMath::Clamp(T, 0.0f, 1.0f);
    };
    auto Status = [this]() -> FText
    {
        const float T = FMath::Clamp(float(FPlatformTime::Seconds() - TitleStart) / FMath::Max(TitleSeconds, 0.1f), 0.0f, 1.0f);
        const TCHAR* Steps[] = { TEXT("Checking for updates"), TEXT("Loading resources"), TEXT("Initializing"), TEXT("Connecting to server") };
        return FText::FromString(FString::Printf(TEXT("%s... %d%%"), Steps[FMath::Clamp(int32(T * 4.0f), 0, 3)], int32(T * 100.0f)));
    };
    auto Tip = [this]() -> FText
    {
        return FText::FromString(Tips[int32((FPlatformTime::Seconds() - TitleStart) / 3.0) % UE_ARRAY_COUNT(Tips)]);
    };
    const bool bHasAccount = Profile && !Profile->PlayerName.IsEmpty();
    auto ShowIfLoading = [Loaded]() { return Loaded() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; };
    auto ShowIfLoaded = [Loaded]() { return Loaded() ? EVisibility::Visible : EVisibility::Collapsed; };

    auto Login = [this]() -> FReply
    {
        if (!bAgreed) { Toast(TEXT("Please accept the Terms of Service and Privacy Policy")); return FReply::Handled(); }
        if (Profile && !Profile->PlayerName.IsEmpty())
        {
            Profile->bAgreedTerms = true; Profile->SaveNow();
            ShowLobby();
        }
        else
        {
            ShowLogin();
        }
        return FReply::Handled();
    };
    auto Soon = [this](const TCHAR* Label)
    {
        return FlatButton(Label, FOnClicked::CreateWeakLambda(this, [this]() { Toast(TEXT("Coming soon - use Guest for now")); return FReply::Handled(); }), 16, false, true, 150.0f);
    };

    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[ SNew(SImage).Image(Brush(TEXT("T_FE_Splash_BG"))) ] ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 0.0f, 200.0f)
        [
            SNew(SBox).WidthOverride(900.0f).HeightOverride(315.0f)[ SNew(SImage).Image(Brush(TEXT("T_FE_Logo"))) ]
        ]
        // upar-daayen: server / notice / repair (BGMI jaisa)
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.0f, 16.0f, 20.0f, 0.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Server"), TEXT("India"), FOnClicked::CreateWeakLambda(this, [this]() { Toast(TEXT("Server: India")); return FReply::Handled(); }), 30.0f) ]
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Notice"), TEXT("Notice"), FOnClicked::CreateWeakLambda(this, [this]() { Toast(TEXT("Welcome to KAALRAAT - early test build")); return FReply::Handled(); }), 30.0f) ]
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Settings"), TEXT("Repair"), FOnClicked::CreateWeakLambda(this, [this]() { Toast(TEXT("All game files are OK")); return FReply::Handled(); }), 30.0f) ]
        ]
        // neeche: loading bar
        + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [
            SNew(SVerticalBox).Visibility_Lambda(ShowIfLoading)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 10)[ SNew(STextBlock).Text_Lambda(Tip).Font(Font(15, TEXT("Regular"))).ColorAndOpacity(TextWhite) ]
            + SVerticalBox::Slot().AutoHeight().Padding(60, 0, 60, 6)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Text_Lambda(Status).Font(Font(14, TEXT("Regular"))).ColorAndOpacity(TextDim) ]
                + SHorizontalBox::Slot().AutoWidth()[ Txt(TEXT("v0.1.0"), 12, TextDim, TEXT("Regular")) ]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(6.0f)[ SNew(SProgressBar).Style(&BarStyle()).Percent_Lambda(Progress).FillColorAndOpacity(Yellow) ]
            ]
        ]
        // neeche: login (loading ke baad)
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 40.0f)
        [
            SNew(SVerticalBox).Visibility_Lambda(ShowIfLoaded)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
            [
                bHasAccount
                ? StaticCastSharedRef<SWidget>(Txt(FString::Printf(TEXT("Welcome back, %s"), *Profile->PlayerName), 18))
                : StaticCastSharedRef<SWidget>(Txt(TEXT("Choose a login method"), 16, TextDim, TEXT("Regular")))
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[ Soon(TEXT("GOOGLE")) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
                [
                    YellowButton(FText::FromString(bHasAccount ? TEXT("TAP TO START") : TEXT("GUEST")), FOnClicked::CreateWeakLambda(this, Login), 22, 300.0f, 64.0f)
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Soon(TEXT("FACEBOOK")) ]
            ]
            // terms checkbox
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 18, 0, 0)
            [
                SNew(SButton).ButtonStyle(&NoBorder()).OnClicked_Lambda([this]() { bAgreed = !bAgreed; return FReply::Handled(); })
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [
                        SNew(SBorder).BorderImage(Round(FLinearColor(0, 0, 0, 0.5f), 3.0f, TextWhite, 1.5f)).Padding(2.0f)
                        [
                            SNew(SBox).WidthOverride(18.0f).HeightOverride(18.0f)
                            [
                                SNew(SImage).Image(Brush(TEXT("T_FE_Ico_Check"))).ColorAndOpacity(Yellow)
                                .Visibility_Lambda([this]() { return bAgreed ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
                            ]
                        ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
                    [
                        Txt(TEXT("I have read and agree to the Terms of Service and Privacy Policy"), 13, TextWhite, TEXT("Regular"))
                    ]
                ]
            ]
        ]);
}

// ---------------------------------------------------------------- CREATE CHARACTER (pehli baar / naam badlo)
void ASBFrontEndPlayerController::ShowLogin()
{
    if (!Profile) { Profile = Cast<USBProfileSave>(UGameplayStatics::CreateSaveGameObject(USBProfileSave::StaticClass())); }
    PendingName = Profile->PlayerName;
    bPendingFemale = Profile->bFemale && !LobbyFemaleMesh.IsNull();
    UseLobbyCamera();

    auto Done = [this]() -> FReply
    {
        FString Name = PendingName.TrimStartAndEnd();
        if (Name.Len() < 3) { Toast(TEXT("Name must be 3-14 characters")); return FReply::Handled(); }
        Profile->PlayerName = Name;
        Profile->bFemale = bPendingFemale;
        Profile->bAgreedTerms = true;
        Profile->SaveNow();
        ShowLobby();
        return FReply::Handled();
    };

    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot().VAlign(VAlign_Top)
        [
            TopBar(TEXT("CREATE CHARACTER"), FOnClicked::CreateWeakLambda(this, [this]()
            {
                if (Profile && !Profile->PlayerName.IsEmpty()) { ShowLobby(); } else { ShowTitle(); }
                return FReply::Handled();
            }))
        ]
        // baayen: gender + look
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(40.0f, 0.0f)
        [
            SNew(SBorder).BorderImage(Round(PanelCol, 8.0f)).Padding(20.0f)
            [
                SNew(SBox).WidthOverride(300.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Txt(TEXT("GENDER"), 15, TextDim) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 6, 0)
                        [
                            FlatButton(TEXT("MALE"), FOnClicked::CreateWeakLambda(this, [this]() { bPendingFemale = false; return FReply::Handled(); }), 16,
                                TAttribute<bool>::CreateWeakLambda(this, [this]() { return !bPendingFemale; }))
                        ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(6, 0, 0, 0)
                        [
                            FlatButton(LobbyFemaleMesh.IsNull() ? TEXT("FEMALE (Soon)") : TEXT("FEMALE"), FOnClicked::CreateWeakLambda(this, [this]() { bPendingFemale = true; return FReply::Handled(); }), 16,
                                TAttribute<bool>::CreateWeakLambda(this, [this]() { return bPendingFemale; }), !LobbyFemaleMesh.IsNull())
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Txt(TEXT("LOOK"), 15, TextDim) ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            FlatButton(TEXT("<"), FOnClicked::CreateWeakLambda(this, [this]()
                            {
                                Profile->Outfit = (Profile->Outfit + USBProfileSave::NumOutfits() - 1) % USBProfileSave::NumOutfits(); UpdateLobbyCharacter(); return FReply::Handled();
                            }), 16, false)
                        ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
                        [
                            SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(USBProfileSave::OutfitName(Profile ? Profile->Outfit : 0)); }).Font(Font(14)).ColorAndOpacity(TextWhite)
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            FlatButton(TEXT(">"), FOnClicked::CreateWeakLambda(this, [this]()
                            {
                                Profile->Outfit = (Profile->Outfit + 1) % USBProfileSave::NumOutfits(); UpdateLobbyCharacter(); return FReply::Handled();
                            }), 16, false)
                        ]
                    ]
                ]
            ]
        ]
        // neeche: naam + OK
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 40.0f)
        [
            SNew(SBorder).BorderImage(Round(PanelCol, 8.0f)).Padding(FMargin(20.0f, 14.0f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[ Txt(TEXT("NAME"), 16, TextDim) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
                [
                    SNew(SBox).WidthOverride(380.0f)
                    [
                        SNew(SEditableTextBox)
                        .Text(FText::FromString(PendingName))
                        .HintText(FText::FromString(TEXT("Enter name (3-14 characters)")))
                        .Font(Font(18, TEXT("Regular")))
                        .OnTextChanged_Lambda([this](const FText& T) { PendingName = T.ToString().Left(14); })
                    ]
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    YellowButton(FText::FromString(TEXT("OK")), FOnClicked::CreateWeakLambda(this, Done), 22, 180.0f, 54.0f)
                ]
            ]
        ]);
}

// ---------------------------------------------------------------- LOBBY
TSharedRef<SWidget> ASBFrontEndPlayerController::GfxButton(int32 Level, const TCHAR* Label)
{
    return FlatButton(Label, FOnClicked::CreateWeakLambda(this, [this, Level]()
        {
            if (UGameUserSettings* GS = UGameUserSettings::GetGameUserSettings())
            {
                GS->SetOverallScalabilityLevel(Level);
                GS->SetResolutionScaleValueEx(Level == 0 ? 70.0f : 100.0f);   // LOW: 70% resolution par render (tez)
                GS->ApplyNonResolutionSettings();                              // window/fullscreen mat chhedo
                GS->SaveSettings();
            }
            GfxLevel = Level;
            static const TCHAR* Names[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("ENHANCED") };
            Toast(FString::Printf(TEXT("Graphics: %s"), Names[FMath::Clamp(Level, 0, 3)]));
            return FReply::Handled();
        }), 11, TAttribute<bool>::CreateWeakLambda(this, [this, Level]()
        {
            if (GfxLevel < 0)
            {
                const UGameUserSettings* GS = UGameUserSettings::GetGameUserSettings();
                GfxLevel = GS ? FMath::Clamp(GS->GetOverallScalabilityLevel(), -1, 3) : -1;
                if (GfxLevel < 0 && GS) { GfxLevel = GS->ScalabilityQuality.ShadowQuality; }
            }
            return GfxLevel == Level;
        }));
}

void ASBFrontEndPlayerController::UpdateLobbyCharacter()
{
    for (TActorIterator<ASkeletalMeshActor> It(GetWorld()); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("LobbyChar"))) { continue; }
        USkeletalMeshComponent* C = It->GetSkeletalMeshComponent();
        const bool bFemale = Profile && Profile->bFemale && !LobbyFemaleMesh.IsNull();
        const FSoftObjectPath Path = bFemale ? LobbyFemaleMesh : USBProfileSave::OutfitMesh(Profile ? Profile->Outfit : 0);
        if (USkeletalMesh* M = Cast<USkeletalMesh>(Path.TryLoad()))
        {
            C->SetSkeletalMeshAsset(M);
        }
        C->bDisableClothSimulation = true;
        C->bPerBoneMotionBlur = false;
        if (UAnimSequence* Idle = Cast<UAnimSequence>(LobbyIdle.TryLoad()))
        {
            C->PlayAnimation(Idle, true);
        }
        // asli mesh chhupa kar uski nakal dikhao jismein kandhe theek kiye jaate hain
        C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        if (!LobbyPose)
        {
            FParse::Value(FCommandLine::Get(), TEXT("ClavDown="), ClavDown);
            FParse::Value(FCommandLine::Get(), TEXT("ArmIn="), ArmIn);
            LobbyPose = NewObject<UPoseableMeshComponent>(*It, TEXT("LobbyPose"));
            LobbyPose->SetupAttachment(C);
            LobbyPose->RegisterComponent();
        }
        LobbyPose->SetSkinnedAssetAndUpdate(C->GetSkeletalMeshAsset());
        for (int32 i = 0; i < C->GetNumMaterials(); ++i) { LobbyPose->SetMaterial(i, C->GetMaterial(i)); }
        LobbyPose->SetVisibility(true);
        C->SetVisibility(false, false);
        FixLobbyPose();
    }
}

void ASBFrontEndPlayerController::FixLobbyPose()
{
    ASkeletalMeshActor* Char = LobbyChar.Get();
    if (!LobbyPose || !Char) { return; }
    USkeletalMeshComponent* C = Char->GetSkeletalMeshComponent();
    LobbyPose->CopyPoseFromSkeletalComponent(C);
    // component space mein: aage ki dhuri (Y) par ghuma kar kandha neeche; baayan-daayan ulta
    auto Rot = [this](const TCHAR* Bone, const FVector& Axis, float Deg)
    {
        const FName B(Bone);
        if (LobbyPose->GetBoneIndex(B) == INDEX_NONE) { return; }
        const FRotator Old = LobbyPose->GetBoneRotationByName(B, EBoneSpaces::ComponentSpace);
        LobbyPose->SetBoneRotationByName(B, (FQuat(Axis, FMath::DegreesToRadians(Deg)) * Old.Quaternion()).Rotator(), EBoneSpaces::ComponentSpace);
    };
    Rot(TEXT("clavicle_l"), FVector::YAxisVector, ClavDown);
    Rot(TEXT("clavicle_r"), FVector::YAxisVector, -ClavDown);
    Rot(TEXT("upperarm_l"), FVector::YAxisVector, ArmIn);
    Rot(TEXT("upperarm_r"), FVector::YAxisVector, -ArmIn);
}

void ASBFrontEndPlayerController::ToggleMatching()
{
    if (MatchingStart >= 0.0)
    {
        MatchingStart = -1.0;
        GetWorldTimerManager().ClearTimer(MatchTimer);
        return;
    }
    MatchingStart = FPlatformTime::Seconds();
    GetWorldTimerManager().SetTimer(MatchTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { StartMatch(); }), 3.5f, false);
}

void ASBFrontEndPlayerController::ShowLobby()
{
    if (!Profile || Profile->PlayerName.IsEmpty())
    {
        ShowLogin();
        return;
    }
    UseLobbyCamera();
    MatchingStart = -1.0;
    static const TCHAR* ModeNames[] = { TEXT("Solo"), TEXT("Duo"), TEXT("Squad") };

    auto SoonClick = [this](const TCHAR* What)
    {
        const FString Msg = FString(What) + TEXT(" - coming soon");
        return FOnClicked::CreateWeakLambda(this, [this, Msg]() { Toast(Msg); return FReply::Handled(); });
    };
    auto Matching = [this]() { return MatchingStart >= 0.0; };
    auto InviteSlot = [this]()
    {
        return SNew(SButton).ButtonStyle(&NoBorder()).OnClicked_Lambda([this]() { Toast(TEXT("Squad invites coming soon")); return FReply::Handled(); })
            [
                SNew(SBorder).BorderImage(Round(FLinearColor(0.02f, 0.03f, 0.06f, 0.35f), 10.0f, FLinearColor(1, 1, 1, 0.22f), 1.0f)).Padding(0)
                [
                    SNew(SBox).WidthOverride(120.0f).HeightOverride(180.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Icon(TEXT("T_FE_Ico_Plus"), 40.0f, FLinearColor(1.0f, 0.76f, 0.16f, 0.9f)) ]
                        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 0)[ Txt(TEXT("INVITE"), 12, TextWhite) ]
                    ]
                ]
            ];
    };

    const float Pi2 = 2.0f * PI;
    SetScreen(
        SNew(SOverlay)
        // ---------- sabse neeche: chingaariyan + mouse se character ghumana
        + SOverlay::Slot()
        [
            SNew(SLobbyBackdrop).OnDrag([this](float Dx) { CharSpin = FMath::Clamp(CharSpin + Dx * 0.45f, -180.0f, 180.0f); })
        ]
        // ---------- upar/neeche andhera (text saaf padhe, film jaisa)
        + SOverlay::Slot().VAlign(VAlign_Top)[ SNew(SBox).HeightOverride(190.0f).Visibility(EVisibility::HitTestInvisible)[ SNew(SImage).Image(Brush(TEXT("T_FE_GradDown"))) ] ]
        + SOverlay::Slot().VAlign(VAlign_Bottom)[ SNew(SBox).HeightOverride(260.0f).Visibility(EVisibility::HitTestInvisible)[ SNew(SImage).Image(Brush(TEXT("T_FE_GradUp"))) ] ]
        // ---------- upar-beech: chhota logo
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.0f, 6.0f, 0.0f, 0.0f)
        [
            SNew(SBox).WidthOverride(250.0f).HeightOverride(88.0f).Visibility(EVisibility::HitTestInvisible)[ SNew(SImage).Image(Brush(TEXT("T_FE_Logo"))) ]
        ]
        // ---------- character ke pairon ke paas: naam ki plate
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 14.0f)
        [
            SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(Round(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), 14.0f, FLinearColor(1.0f, 0.76f, 0.16f, 0.6f), 1.0f)).Padding(FMargin(16.0f, 4.0f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
                [
                    SNew(SBorder).BorderImage(Round(Yellow, 3.0f)).Padding(FMargin(5.0f, 0.0f))
                    [
                        SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("%d"), Profile ? Profile->Level : 1)); }).Font(Font(11)).ColorAndOpacity(TextDark)
                    ]
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Profile ? Profile->PlayerName : FString()); }).Font(Font(15)).ColorAndOpacity(TextWhite)
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
                [
                    Txt(TEXT("< drag to rotate >"), 10, TextDim, TEXT("Regular"))
                ]
            ]
        ]
        // ---------- baayen-neeche: Season banner
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(18.0f, 0.0f, 0.0f, 64.0f)
        [
            SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0).OnClicked_Lambda([this]() { Toast(TEXT("Season 1: Kaalraat Utsav - survive the night!")); return FReply::Handled(); })
            [
                SNew(SBox).WidthOverride(330.0f).HeightOverride(137.0f)[ SNew(SImage).Image(Brush(TEXT("T_FE_Banner_S1"))) ]
            ]
        ]
        // ---------- upar-baayen: avatar, naam, level, XP
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(18.0f, 14.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0).OnClicked_Lambda([this]() { ShowLogin(); return FReply::Handled(); })
                    [
                        SNew(SBorder).BorderImage(Round(FLinearColor(0.15f, 0.17f, 0.22f, 0.95f), 6.0f, Yellow, 2.0f)).Padding(6.0f)
                        [
                            Icon(TEXT("T_FE_Ico_Avatar"), 52.0f)
                        ]
                    ]
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Profile ? Profile->PlayerName : FString()); }).Font(Font(18)).ColorAndOpacity(TextWhite) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 4)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
                        [
                            SNew(SBorder).BorderImage(Round(Yellow, 3.0f)).Padding(FMargin(6.0f, 0.0f))
                            [
                                SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("Lv.%d"), Profile ? Profile->Level : 1)); }).Font(Font(12)).ColorAndOpacity(TextDark)
                            ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Txt(TEXT("Bronze V"), 12, TextDim) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SBox).WidthOverride(150.0f).HeightOverride(4.0f)
                        [
                            SNew(SProgressBar).Style(&BarStyle()).FillColorAndOpacity(Yellow)
                            .Percent_Lambda([this]() -> TOptional<float> { return Profile ? float(Profile->MatchesPlayed % 5) / 5.0f + 0.05f : 0.05f; })
                        ]
                    ]
                ]
            ]
            // avatar ke neeche: icons ki line (Events, Missions, Pass, Friends)
            + SVerticalBox::Slot().AutoHeight().Padding(0, 18, 0, 0)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ IconButton(TEXT("T_FE_Ico_Events"), TEXT("Events"), SoonClick(TEXT("Events")), 34.0f) ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ IconButton(TEXT("T_FE_Ico_Mission"), TEXT("Missions"), SoonClick(TEXT("Missions")), 34.0f) ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ IconButton(TEXT("T_FE_Ico_Pass"), TEXT("Kaal Pass"), SoonClick(TEXT("Kaal Pass")), 34.0f) ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ IconButton(TEXT("T_FE_Ico_Friends"), TEXT("Friends"), SoonClick(TEXT("Friends")), 34.0f) ]
            ]
        ]
        // ---------- upar-daayen: currency + mail/notice/settings
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.0f, 14.0f, 18.0f, 0.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
            [
                Currency(TEXT("T_FE_Ico_Gold"), TAttribute<FText>::CreateWeakLambda(this, [this]() { return FText::AsNumber(Profile ? Profile->Gold : 0); }))
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)
            [
                Currency(TEXT("T_FE_Ico_Shard"), TAttribute<FText>::CreateWeakLambda(this, [this]() { return FText::AsNumber(Profile ? Profile->Shards : 0); }))
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[ IconButton(TEXT("T_FE_Ico_Mail"), TEXT("Mail"), SoonClick(TEXT("Mail")), 26.0f) ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[ IconButton(TEXT("T_FE_Ico_Notice"), TEXT("Notice"), SoonClick(TEXT("Notice")), 26.0f) ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
            [
                IconButton(TEXT("T_FE_Ico_Settings"), TEXT("Settings"), FOnClicked::CreateWeakLambda(this, [this]() { bSettingsOpen = !bSettingsOpen; return FReply::Handled(); }), 26.0f)
            ]
        ]
        // ---------- beech: squad ke khaali slot (character ke dono taraf)
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.0f, 60.0f, 520.0f, 0.0f)[ InviteSlot() ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(620.0f, 60.0f, 0.0f, 0.0f)[ InviteSlot() ]
        // ---------- daayen: mode box + START
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 30.0f, 130.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 8)
            [
                SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0).IsEnabled_Lambda([Matching]() { return !Matching(); })
                .OnClicked_Lambda([this]() { ShowModeSelect(); return FReply::Handled(); })
                [
                    SNew(SBorder).BorderImage(Round(PanelCol, 6.0f, FLinearColor(1, 1, 1, 0.2f), 1.0f)).Padding(8.0f)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SBox).WidthOverride(84.0f).HeightOverride(56.0f)[ SNew(SImage).Image(Brush(TEXT("/Game/UI/Map/T_Map_Island.T_Map_Island"))) ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 16, 0)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("CLASSIC - ANDHERA DWEEP"), 14) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                            [
                                SNew(STextBlock).Font(Font(13, TEXT("Regular"))).ColorAndOpacity(Yellow)
                                .Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("%s  |  %s"), ModeNames[SelectedMode], bFPP ? TEXT("FPP") : TEXT("TPP"))); })
                            ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Txt(TEXT(">"), 18, TextDim) ]
                    ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 6)
            [
                SNew(STextBlock).Font(Font(16)).ColorAndOpacity(Yellow)
                .Visibility_Lambda([Matching]() { return Matching() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                .Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("Matching...  00:%02d"), int32(FPlatformTime::Seconds() - MatchingStart))); })
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
            [
                SNew(SOverlay)
                + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(-70.0f, -40.0f)
                [
                    SNew(SImage).Visibility(EVisibility::HitTestInvisible).Image(Brush(TEXT("T_FE_Glow")))
                    .ColorAndOpacity_Lambda([Pi2]() { return FSlateColor(FLinearColor(1, 1, 1, 0.45f + 0.35f * FMath::Sin(float(FPlatformTime::Seconds()) * Pi2 * 0.6f))); })
                ]
                + SOverlay::Slot()
                [
                    YellowButton(TAttribute<FText>::CreateWeakLambda(this, [this]() { return FText::FromString(MatchingStart >= 0.0 ? TEXT("CANCEL") : TEXT("START")); }),
                        FOnClicked::CreateWeakLambda(this, [this]() { ToggleMatching(); return FReply::Handled(); }), 38, 330.0f, 92.0f)
                ]
            ]
        ]
        // ---------- neeche-daayen: menu bar
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 24.0f, 14.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Shop"), TEXT("Shop"), SoonClick(TEXT("Shop")), 36.0f) ]
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Wardrobe"), TEXT("Wardrobe"), FOnClicked::CreateWeakLambda(this, [this]() { ShowWardrobe(); return FReply::Handled(); }), 36.0f) ]
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Crate"), TEXT("Crate"), SoonClick(TEXT("Crate")), 36.0f) ]
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Clan"), TEXT("Clan"), SoonClick(TEXT("Clan")), 36.0f) ]
            + SHorizontalBox::Slot().AutoWidth()[ IconButton(TEXT("T_FE_Ico_Avatar"), TEXT("Character"), FOnClicked::CreateWeakLambda(this, [this]() { ShowLogin(); return FReply::Handled(); }), 36.0f) ]
        ]
        // ---------- neeche-baayen: chat
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(18.0f, 0.0f, 0.0f, 18.0f)
        [
            SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0).OnClicked_Lambda([this]() { Toast(TEXT("Chat coming soon")); return FReply::Handled(); })
            [
                SNew(SBorder).BorderImage(Round(FLinearColor(0, 0, 0, 0.5f), 16.0f)).Padding(FMargin(12.0f, 6.0f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Icon(TEXT("T_FE_Ico_Chat"), 22.0f, TextDim) ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
                    [
                        SNew(SBox).WidthOverride(260.0f)[ Txt(TEXT("[World] Tap to chat"), 13, TextDim, TEXT("Regular")) ]
                    ]
                ]
            ]
        ]
        // ---------- settings popup
        + SOverlay::Slot()
        [
            SNew(SOverlay).Visibility_Lambda([this]() { return bSettingsOpen ? EVisibility::Visible : EVisibility::Collapsed; })
            + SOverlay::Slot()
            [
                SNew(SButton).ButtonStyle(&NoBorder()).OnClicked_Lambda([this]() { bSettingsOpen = false; return FReply::Handled(); })
                [
                    SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.5f))
                ]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBorder).BorderImage(Round(PanelSolid, 10.0f, FLinearColor(1, 1, 1, 0.15f), 1.0f)).Padding(28.0f)
                [
                    SNew(SBox).WidthOverride(480.0f)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 20)[ Txt(TEXT("SETTINGS"), 22) ]
                        // ---- graphics: kamzor PC = LOW, achha PC = ENHANCED
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ Txt(TEXT("GRAPHICS"), 13, TextDim) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 4, 0)[ GfxButton(0, TEXT("LOW")) ]
                            + SHorizontalBox::Slot().FillWidth(1).Padding(2, 0, 2, 0)[ GfxButton(1, TEXT("MEDIUM")) ]
                            + SHorizontalBox::Slot().FillWidth(1).Padding(2, 0, 2, 0)[ GfxButton(2, TEXT("HIGH")) ]
                            + SHorizontalBox::Slot().FillWidth(1).Padding(4, 0, 0, 0)[ GfxButton(3, TEXT("ENHANCED")) ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                        [
                            FlatButton(TEXT("CHANGE NAME / CHARACTER"), FOnClicked::CreateWeakLambda(this, [this]() { ShowLogin(); return FReply::Handled(); }), 15, false)
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                        [
                            FlatButton(TEXT("LOG OUT"), FOnClicked::CreateWeakLambda(this, [this]() { ShowTitle(); return FReply::Handled(); }), 15, false)
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                        [
                            FlatButton(TEXT("EXIT GAME"), FOnClicked::CreateWeakLambda(this, [this]()
                            {
                                UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
                                return FReply::Handled();
                            }), 15, false)
                        ]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            FlatButton(TEXT("CLOSE"), FOnClicked::CreateWeakLambda(this, [this]() { bSettingsOpen = false; return FReply::Handled(); }), 15, true)
                        ]
                    ]
                ]
            ]
        ]);
}

// ---------------------------------------------------------------- MODE SELECTION
void ASBFrontEndPlayerController::ShowModeSelect()
{
    auto Mode = [this](int32 Index, const TCHAR* Label)
    {
        const bool bAvailable = (Index == 0);
        return FlatButton(bAvailable ? FString(Label) : FString(Label) + TEXT(" (Soon)"),
            FOnClicked::CreateWeakLambda(this, [this, Index]() { SelectedMode = Index; return FReply::Handled(); }), 15,
            TAttribute<bool>::CreateWeakLambda(this, [this, Index]() { return SelectedMode == Index; }), bAvailable, 120.0f);
    };
    auto Category = [](const TCHAR* Label, bool bOn)
    {
        return SNew(SBorder).BorderImage(Round(bOn ? FLinearColor(1.0f, 0.76f, 0.16f, 0.9f) : FLinearColor(0, 0, 0, 0.4f), 4.0f)).Padding(FMargin(18.0f, 12.0f))
            [
                SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(16)).ColorAndOpacity(bOn ? TextDark : TextDim)
            ];
    };

    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.90f)) ]
        + SOverlay::Slot().VAlign(VAlign_Top)[ TopBar(TEXT("MODE SELECTION"), FOnClicked::CreateWeakLambda(this, [this]() { ShowLobby(); return FReply::Handled(); })) ]
        + SOverlay::Slot().Padding(30.0f, 90.0f, 30.0f, 30.0f)
        [
            SNew(SHorizontalBox)
            // baayen: categories
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 30, 0)
            [
                SNew(SBox).WidthOverride(260.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Category(TEXT("CLASSIC"), true) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Category(TEXT("ARCADE  (Soon)"), false) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Category(TEXT("NIGHT HUNT  (Soon)"), false) ]
                    + SVerticalBox::Slot().AutoHeight()[ Category(TEXT("TRAINING  (Soon)"), false) ]
                ]
            ]
            // beech: maps
            + SHorizontalBox::Slot().FillWidth(1.0f)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ Txt(TEXT("SELECT MAP"), 16, TextDim) ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
                    [
                        SNew(SBorder).BorderImage(Round(FLinearColor(0, 0, 0, 0.5f), 6.0f, Yellow, 3.0f)).Padding(6.0f)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight()[ SNew(SBox).WidthOverride(340.0f).HeightOverride(220.0f)[ SNew(SImage).Image(Brush(TEXT("/Game/UI/Map/T_Map_Island.T_Map_Island"))) ] ]
                            + SVerticalBox::Slot().AutoHeight().Padding(6, 8, 6, 2)[ Txt(TEXT("ANDHERA DWEEP"), 18) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(6, 0, 6, 4)[ Txt(TEXT("5x5 km  |  Night  |  100 players"), 13, TextDim, TEXT("Regular")) ]
                        ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(SBorder).BorderImage(Round(FLinearColor(0, 0, 0, 0.5f), 6.0f, FLinearColor(1, 1, 1, 0.15f), 1.0f)).Padding(6.0f)
                        [
                            SNew(SBox).WidthOverride(340.0f).HeightOverride(286.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
                            [
                                Txt(TEXT("NEW MAP COMING SOON"), 16, TextDim)
                            ]
                        ]
                    ]
                ]
            ]
        ]
        // neeche-daayen: TPP/FPP, Solo/Duo/Squad, OK
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 30.0f, 30.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 10)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
                [
                    FlatButton(TEXT("TPP"), FOnClicked::CreateWeakLambda(this, [this]() { bFPP = false; return FReply::Handled(); }), 15,
                        TAttribute<bool>::CreateWeakLambda(this, [this]() { return !bFPP; }), true, 90.0f)
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    FlatButton(TEXT("FPP (Soon)"), FOnClicked::CreateWeakLambda(this, [this]() { return FReply::Handled(); }), 15, false, false, 90.0f)
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 16)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[ Mode(0, TEXT("SOLO")) ]
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[ Mode(1, TEXT("DUO")) ]
                + SHorizontalBox::Slot().AutoWidth()[ Mode(2, TEXT("SQUAD")) ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
            [
                YellowButton(FText::FromString(TEXT("OK")), FOnClicked::CreateWeakLambda(this, [this]() { ShowLobby(); return FReply::Handled(); }), 24, 240.0f, 64.0f)
            ]
        ]);
}

// ---------------------------------------------------------------- WARDROBE
void ASBFrontEndPlayerController::ShowWardrobe()
{
    UseLobbyCamera();
    TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
    for (int32 i = 0; i < USBProfileSave::NumOutfits(); ++i)
    {
        List->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
        [
            SNew(SButton).ButtonStyle(&NoBorder()).ContentPadding(0)
            .OnClicked_Lambda([this, i]()
            {
                if (Profile) { Profile->Outfit = i; Profile->SaveNow(); }
                UpdateLobbyCharacter();
                return FReply::Handled();
            })
            [
                SNew(SBorder)
                .BorderImage_Lambda([this, i]()
                {
                    static const FSlateBrush* On = Round(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), 6.0f, Yellow, 3.0f);
                    static const FSlateBrush* Off = Round(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), 6.0f, FLinearColor(1, 1, 1, 0.15f), 1.0f);
                    return (Profile && Profile->Outfit == i) ? On : Off;
                })
                .Padding(12.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [
                        SNew(SBorder).BorderImage(Round(FLinearColor(0.20f, 0.22f, 0.28f, 1.0f), 4.0f)).Padding(8.0f)[ Icon(TEXT("T_FE_Ico_Wardrobe"), 40.0f) ]
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(14, 0, 0, 0)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()[ Txt(USBProfileSave::OutfitName(i), 16) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                        [
                            SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Yellow)
                            .Text_Lambda([this, i]() { return FText::FromString((Profile && Profile->Outfit == i) ? TEXT("EQUIPPED") : TEXT("Tap to equip")); })
                        ]
                    ]
                ]
            ]
        ];
    }

    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot().VAlign(VAlign_Top)[ TopBar(TEXT("WARDROBE"), FOnClicked::CreateWeakLambda(this, [this]() { ShowLobby(); return FReply::Handled(); })) ]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(40.0f, 60.0f, 0.0f, 0.0f)
        [
            SNew(SBorder).BorderImage(Round(PanelCol, 8.0f)).Padding(18.0f)
            [
                SNew(SBox).WidthOverride(340.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[ Txt(TEXT("OUTFITS"), 16, TextDim) ]
                    + SVerticalBox::Slot().AutoHeight()[ List ]
                ]
            ]
        ]);
}

// ---------------------------------------------------------------- MATCH LOADING
void ASBFrontEndPlayerController::StartMatch()
{
    MatchingStart = -1.0;
    if (Profile)
    {
        Profile->MatchesPlayed++;
        Profile->SaveNow();
    }
    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[ SNew(SImage).Image(Brush(TEXT("T_FE_Splash_BG"))) ] ]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(60.0f, 0.0f, 0.0f, 70.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("ANDHERA DWEEP"), 40) ]
            + SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("Classic  |  Solo  |  TPP"), 18, Yellow) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)[ Txt(TEXT("The ship is sailing to the island... stay alive until dawn."), 15, TextDim, TEXT("Italic")) ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [
            SNew(SBox).HeightOverride(6.0f)[ SNew(SProgressBar).Style(&BarStyle()).FillColorAndOpacity(Yellow) ]
        ]);
    FInputModeGameOnly Mode;
    SetInputMode(Mode);
    bShowMouseCursor = false;
    FTimerHandle T;
    GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this]()
    {
        UGameplayStatics::OpenLevel(this, FName(*MatchMap));
    }), 0.5f, false);
}
