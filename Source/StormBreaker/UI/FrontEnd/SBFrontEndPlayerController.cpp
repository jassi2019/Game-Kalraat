// Copyright StormBreaker Games. All Rights Reserved.

#include "UI/FrontEnd/SBFrontEndPlayerController.h"

#include "UI/FrontEnd/SBProfileSave.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/SpectatorPawn.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateColorBrush.h"
#include "TimerManager.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    const FLinearColor Blood(0.55f, 0.03f, 0.03f, 1.0f);
    const FLinearColor BloodHover(0.75f, 0.06f, 0.05f, 1.0f);
    const FLinearColor Panel(0.0f, 0.0f, 0.0f, 0.62f);
    const FLinearColor Bone(0.92f, 0.88f, 0.80f, 1.0f);
    const FLinearColor Dim(0.55f, 0.52f, 0.48f, 1.0f);

    const FProgressBarStyle& BarStyle()
    {
        static FProgressBarStyle Style = []()
        {
            FProgressBarStyle S;
            S.SetBackgroundImage(FSlateColorBrush(FLinearColor(0.02f, 0.02f, 0.02f, 0.85f)));
            S.SetFillImage(FSlateColorBrush(FLinearColor::White));
            S.SetMarqueeImage(FSlateColorBrush(FLinearColor::White));
            return S;
        }();
        return Style;
    }

    FSlateFontInfo Font(int32 Size, const TCHAR* Weight = TEXT("Bold"))
    {
        return FCoreStyle::GetDefaultFontStyle(Weight, Size);
    }

    /** Laal/kaala bada button. */
    TSharedRef<SWidget> MakeButton(const FText& Label, FOnClicked OnClick, int32 FontSize = 26, bool bPrimary = true,
                                   TAttribute<bool> Enabled = true, TAttribute<FSlateColor> Fill = TAttribute<FSlateColor>())
    {
        TAttribute<FSlateColor> Color = Fill.IsSet() ? Fill : TAttribute<FSlateColor>(FSlateColor(bPrimary ? Blood : FLinearColor(0.08f, 0.07f, 0.07f, 0.9f)));
        return SNew(SButton)
            .ButtonColorAndOpacity(Color)
            .ContentPadding(FMargin(28.0f, 12.0f))
            .IsEnabled(Enabled)
            .OnClicked(OnClick)
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(Label).Font(Font(FontSize)).ColorAndOpacity(Bone)
            ];
    }
}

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
    const FString Path = FString::Printf(TEXT("/Game/UI/FrontEnd/%s.%s"), Name, Name);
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
    Brushes.Add(Name, B);
    return B.Get();
}

void ASBFrontEndPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController())
    {
        return;
    }
    Profile = USBProfileSave::Load();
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
    Current = Widget;
    GEngine->GameViewport->AddViewportWidgetContent(Widget, 10);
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
        + SOverlay::Slot()
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::Black)
        ]
        + SOverlay::Slot()
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [
                SNew(SImage).Image(Brush(TEXT("T_FE_Studio"))).ColorAndOpacity_Lambda(Fade)
            ]
        ]);

    GetWorldTimerManager().SetTimer(SplashTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ShowTitle(); }), SplashSeconds, false);
}

// ---------------------------------------------------------------- TITLE + LOADING
void ASBFrontEndPlayerController::ShowTitle()
{
    TitleStart = FPlatformTime::Seconds();
    bTitleReady = false;
    static const TCHAR* Tips[] =
    {
        TEXT("TIP: Stay away from the swamps at night - you can hear things you cannot see."),
        TEXT("TIP: Press E near a bike or bullock cart to ride it."),
        TEXT("TIP: Press M to open the full map."),
        TEXT("TIP: Crows fly up when someone is near. Watch the sky."),
        TEXT("TIP: The temple on the hill is the safest place to hide - or is it?"),
    };
    auto Progress = [this]() -> TOptional<float>
    {
        const float T = float(FPlatformTime::Seconds() - TitleStart) / FMath::Max(TitleSeconds, 0.1f);
        return FMath::Clamp(T * T * (3.0f - 2.0f * T), 0.0f, 1.0f);
    };
    auto Status = [this]() -> FText
    {
        const float T = float(FPlatformTime::Seconds() - TitleStart) / FMath::Max(TitleSeconds, 0.1f);
        if (T >= 1.0f) { return FText::FromString(TEXT("TAP ANYWHERE TO START")); }
        const TCHAR* Steps[] = { TEXT("Checking for updates"), TEXT("Loading resources"), TEXT("Preparing the island"), TEXT("Waking the dead") };
        const int32 I = FMath::Clamp(int32(T * 4.0f), 0, 3);
        return FText::FromString(FString::Printf(TEXT("%s...  %d%%"), Steps[I], int32(FMath::Clamp(T, 0.0f, 1.0f) * 100.0f)));
    };
    auto Tip = [this]() -> FText
    {
        const int32 I = int32((FPlatformTime::Seconds() - TitleStart) / 2.5) % UE_ARRAY_COUNT(Tips);
        return FText::FromString(Tips[I]);
    };
    auto Pulse = [this]() -> FSlateColor
    {
        const float T = float(FPlatformTime::Seconds() - TitleStart);
        if (T < TitleSeconds) { return FSlateColor(Dim); }
        const float A = 0.55f + 0.45f * FMath::Sin(T * 4.0f);
        return FSlateColor(FLinearColor(Bone.R, Bone.G, Bone.B, A));
    };
    auto Continue = [this]() -> FReply
    {
        if (FPlatformTime::Seconds() - TitleStart < TitleSeconds) { return FReply::Handled(); }
        if (Profile && !Profile->PlayerName.IsEmpty()) { ShowLobby(); } else { ShowLogin(); }
        return FReply::Handled();
    };

    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[ SNew(SImage).Image(Brush(TEXT("T_FE_Splash_BG"))) ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 0.0f, 120.0f)
        [
            SNew(SBox).WidthOverride(1000.0f).HeightOverride(350.0f)[ SNew(SImage).Image(Brush(TEXT("T_FE_Logo"))) ]
        ]
        // poori screen clickable (tap to start)
        + SOverlay::Slot()
        [
            SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).OnClicked_Lambda(Continue)
        ]
        + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(120.0f, 0.0f, 120.0f, 50.0f)
        [
            SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
            [
                SNew(STextBlock).Text_Lambda(Status).Font(Font(22)).ColorAndOpacity_Lambda(Pulse)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)
            [
                SNew(SBox).HeightOverride(8.0f)[ SNew(SProgressBar).Style(&BarStyle()).Percent_Lambda(Progress).FillColorAndOpacity(BloodHover) ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(STextBlock).Text_Lambda(Tip).Font(Font(16, TEXT("Italic"))).ColorAndOpacity(Dim)
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 16.0f, 12.0f)
        [
            SNew(STextBlock).Visibility(EVisibility::HitTestInvisible).Text(FText::FromString(TEXT("v0.1.0  |  STORMBREAKER GAMES"))).Font(Font(12, TEXT("Regular"))).ColorAndOpacity(Dim)
        ]);
}

// ---------------------------------------------------------------- LOGIN
void ASBFrontEndPlayerController::ShowLogin()
{
    PendingName = Profile ? Profile->PlayerName : FString();
    bPendingFemale = Profile ? (Profile->bFemale && !LobbyFemaleMesh.IsNull()) : false;

    auto GenderColor = [this](bool bFemaleButton)
    {
        return TAttribute<FSlateColor>::CreateWeakLambda(this, [this, bFemaleButton]()
        {
            return FSlateColor(bPendingFemale == bFemaleButton ? BloodHover : FLinearColor(0.10f, 0.09f, 0.09f, 0.95f));
        });
    };
    auto Soon = [this](const TCHAR* Label)
    {
        return MakeButton(FText::FromString(Label), FOnClicked::CreateWeakLambda(this, []() { return FReply::Handled(); }), 16, false, false);
    };

    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[ SNew(SImage).Image(Brush(TEXT("T_FE_Login_BG"))) ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.0f, 24.0f)
        [
            SNew(SBox).WidthOverride(560.0f).HeightOverride(200.0f)[ SNew(SImage).Image(Brush(TEXT("T_FE_Logo"))) ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.0f, 150.0f, 0.0f, 0.0f)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Panel).Padding(34.0f)
            [
                SNew(SBox).WidthOverride(620.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 18)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("SIGN IN"))).Font(Font(28)).ColorAndOpacity(Bone)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("PLAYER NAME"))).Font(Font(18)).ColorAndOpacity(Dim)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20)
                    [
                        SNew(SEditableTextBox)
                        .Text(FText::FromString(PendingName))
                        .HintText(FText::FromString(TEXT("Enter your name (3-14 letters)")))
                        .Font(Font(22, TEXT("Regular")))
                        .OnTextChanged_Lambda([this](const FText& T) { PendingName = T.ToString().Left(14); })
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("SELECT CHARACTER"))).Font(Font(18)).ColorAndOpacity(Dim)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 24)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 8, 0)
                        [
                            MakeButton(FText::FromString(TEXT("MALE")), FOnClicked::CreateWeakLambda(this, [this]() { bPendingFemale = false; return FReply::Handled(); }), 20, false, true, GenderColor(false))
                        ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(8, 0, 0, 0)
                        [
                            MakeButton(FText::FromString(LobbyFemaleMesh.IsNull() ? TEXT("FEMALE  (Soon)") : TEXT("FEMALE")), FOnClicked::CreateWeakLambda(this, [this]() { bPendingFemale = true; return FReply::Handled(); }), 20, false, !LobbyFemaleMesh.IsNull(), GenderColor(true))
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        MakeButton(FText::FromString(TEXT("PLAY AS GUEST")), FOnClicked::CreateWeakLambda(this, [this]()
                        {
                            FString Name = PendingName.TrimStartAndEnd();
                            if (Name.Len() < 3) { Name = FString::Printf(TEXT("Player%04d"), FMath::RandRange(0, 9999)); }
                            if (!Profile) { Profile = Cast<USBProfileSave>(UGameplayStatics::CreateSaveGameObject(USBProfileSave::StaticClass())); }
                            Profile->PlayerName = Name;
                            Profile->bFemale = bPendingFemale;
                            Profile->SaveNow();
                            ShowLobby();
                            return FReply::Handled();
                        }), 26, true)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 18, 0, 8).HAlign(HAlign_Center)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("- OR CONTINUE WITH -"))).Font(Font(14, TEXT("Regular"))).ColorAndOpacity(Dim)
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 6, 0)[ Soon(TEXT("PHONE")) ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(6, 0, 6, 0)[ Soon(TEXT("GOOGLE")) ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(6, 0, 0, 0)[ Soon(TEXT("FACEBOOK")) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0).HAlign(HAlign_Center)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Phone / Google / Facebook login coming soon"))).Font(Font(13, TEXT("Italic"))).ColorAndOpacity(Dim)
                    ]
                ]
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 14.0f)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("By continuing you agree to the Terms of Service and Privacy Policy"))).Font(Font(12, TEXT("Regular"))).ColorAndOpacity(Dim)
        ]);
}

// ---------------------------------------------------------------- LOBBY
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
    }
}

void ASBFrontEndPlayerController::ShowLobby()
{
    if (!Profile)
    {
        ShowLogin();
        return;
    }
    // 3D lobby: camera + character
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("LobbyCam"))) { SetViewTargetWithBlend(*It, 0.0f); break; }
    }
    UpdateLobbyCharacter();
    static const TCHAR* ModeNames[] = { TEXT("SOLO"), TEXT("DUO"), TEXT("SQUAD") };

    auto ModeButton = [this](int32 Index)
    {
        const bool bAvailable = (Index == 0);
        return MakeButton(FText::FromString(FString(ModeNames[Index]) + (bAvailable ? TEXT("") : TEXT("  (Soon)"))),
            FOnClicked::CreateWeakLambda(this, [this, Index]() { SelectedMode = Index; return FReply::Handled(); }), 20, false, bAvailable,
            TAttribute<FSlateColor>::CreateWeakLambda(this, [this, Index]() { return FSlateColor(SelectedMode == Index ? BloodHover : FLinearColor(0.10f, 0.09f, 0.09f, 0.92f)); }));
    };

    SetScreen(
        SNew(SOverlay)
        // peeche 3D lobby scene dikhta hai (L_FrontEnd: LobbyCam + LobbyChar)
        // top-left: name + level
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(36.0f, 28.0f)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Panel).Padding(FMargin(22.0f, 14.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Profile ? Profile->PlayerName : FString()); }).Font(Font(28)).ColorAndOpacity(Bone) ]
                + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("LEVEL %d   |   %s   |   Matches %d"), Profile ? Profile->Level : 1, (Profile && Profile->bFemale && !LobbyFemaleMesh.IsNull()) ? TEXT("Female") : TEXT("Male"), Profile ? Profile->MatchesPlayed : 0)); }).Font(Font(16, TEXT("Regular"))).ColorAndOpacity(Dim) ]
            ]
        ]
        // top-centre: logo
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.0f, 16.0f)
        [
            SNew(SBox).WidthOverride(420.0f).HeightOverride(150.0f)[ SNew(SImage).Image(Brush(TEXT("T_FE_Logo"))) ]
        ]
        // top-right: settings / exit
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.0f, 28.0f, 36.0f, 0.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
            [
                MakeButton(FText::FromString(TEXT("SETTINGS")), FOnClicked::CreateWeakLambda(this, []() { return FReply::Handled(); }), 16, false, false)
            ]
            + SHorizontalBox::Slot().AutoWidth()
            [
                MakeButton(FText::FromString(TEXT("EXIT")), FOnClicked::CreateWeakLambda(this, [this]()
                {
                    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
                    return FReply::Handled();
                }), 16, false)
            ]
        ]
        // left: map + mode
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(36.0f, 0.0f)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Panel).Padding(20.0f)
            [
                SNew(SBox).WidthOverride(330.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ SNew(STextBlock).Text(FText::FromString(TEXT("CLASSIC  |  MAP"))).Font(Font(15, TEXT("Regular"))).ColorAndOpacity(Dim) ]
                    + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(TEXT("ANDHERA DWEEP"))).Font(Font(26)).ColorAndOpacity(Bone) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[ SNew(STextBlock).Text(FText::FromString(TEXT("5 x 5 km  |  Night  |  100 Players"))).Font(Font(15, TEXT("Regular"))).ColorAndOpacity(Dim) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ SNew(STextBlock).Text(FText::FromString(TEXT("MODE"))).Font(Font(15, TEXT("Regular"))).ColorAndOpacity(Dim) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ ModeButton(0) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ ModeButton(1) ]
                    + SVerticalBox::Slot().AutoHeight()[ ModeButton(2) ]
                ]
            ]
        ]
        // character ke neeche: look ka naam
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 40.0f)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Panel).Padding(FMargin(18.0f, 6.0f))
            [
                SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("OUTFIT:  %s   (%d / %d)"), *USBProfileSave::OutfitName(Profile ? Profile->Outfit : 0), (Profile ? Profile->Outfit : 0) + 1, USBProfileSave::NumOutfits())); }).Font(Font(16)).ColorAndOpacity(Bone)
            ]
        ]
        // bottom-left: change character / edit name
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(36.0f, 0.0f, 0.0f, 34.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 12, 0)
            [
                MakeButton(FText::FromString(TEXT("CHANGE CHARACTER")), FOnClicked::CreateWeakLambda(this, [this]()
                {
                    if (Profile) { Profile->Outfit = (Profile->Outfit + 1) % USBProfileSave::NumOutfits(); Profile->SaveNow(); }
                    UpdateLobbyCharacter();
                    return FReply::Handled();
                }), 18, false)
            ]
            + SHorizontalBox::Slot().AutoWidth()
            [
                MakeButton(FText::FromString(TEXT("EDIT NAME")), FOnClicked::CreateWeakLambda(this, [this]() { ShowLogin(); return FReply::Handled(); }), 18, false)
            ]
        ]
        // bottom-right: START
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 48.0f, 34.0f)
        [
            SNew(SBox).WidthOverride(360.0f).HeightOverride(110.0f)
            [
                MakeButton(FText::FromString(TEXT("START")), FOnClicked::CreateWeakLambda(this, [this]() { StartMatch(); return FReply::Handled(); }), 44, true)
            ]
        ]);
}

void ASBFrontEndPlayerController::StartMatch()
{
    if (Profile)
    {
        Profile->MatchesPlayed++;
        Profile->SaveNow();
    }
    SetScreen(
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::Black) ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("The ship is sailing to Andhera Dweep..."))).Font(Font(26, TEXT("Italic"))).ColorAndOpacity(Bone)
        ]);
    FInputModeGameOnly Mode;
    SetInputMode(Mode);
    bShowMouseCursor = false;
    FTimerHandle T;
    GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this]()
    {
        UGameplayStatics::OpenLevel(this, FName(*MatchMap));
    }), 0.4f, false);
}
