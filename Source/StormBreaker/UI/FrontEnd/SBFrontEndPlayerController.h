// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "SBFrontEndPlayerController.generated.h"

class SWidget;
class UTexture2D;
class USBProfileSave;
struct FSlateBrush;

/**
 * Startup flow (English, BGMI-style): Studio splash -> Title + loading bar + tips -> Login (first time) -> Lobby -> match.
 * Poora UI code mein (Slate), koi widget asset nahi chahiye. Tasveerein /Game/UI/FrontEnd/ se.
 */
UCLASS()
class STORMBREAKER_API ASBFrontEndPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ASBFrontEndPlayerController();

    /** Match wala map. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT")
    FString MatchMap = TEXT("/Game/Maps/Island_5km/L_Island_5km");

    UPROPERTY(EditAnywhere, Category = "KAALRAAT")
    float SplashSeconds = 2.8f;

    /** Lobby mein dikhne wala character (3D). */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT")
    FSoftObjectPath LobbyMaleMesh = FSoftObjectPath(TEXT("/Game/Man/Mesh/Full/SK_Man_Full_03.SK_Man_Full_03"));

    UPROPERTY(EditAnywhere, Category = "KAALRAAT")
    FSoftObjectPath LobbyFemaleMesh;

    UPROPERTY(EditAnywhere, Category = "KAALRAAT")
    FSoftObjectPath LobbyIdle = FSoftObjectPath(TEXT("/Game/Man/Demo/Animations/ThirdPersonIdle.ThirdPersonIdle"));

    /** Title screen par loading bar kitni der chale. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT")
    float TitleSeconds = 5.0f;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaTime) override;

private:
    void ShowSplash();
    void ShowHealthNotice();
    void ShowTitle();                 // loading + login (BGMI jaisa)
    void ShowLogin();                 // = Create Character (naam + kirdaar)
    void ShowLobby();
    void ShowModeSelect();
    void ShowWardrobe();
    void UpdateLobbyCharacter();
    void UseLobbyCamera();
    void SetScreen(TSharedRef<SWidget> Widget);
    void StartMatch();
    void Toast(const FString& Message);
    void ToggleMatching();
    const FSlateBrush* Brush(const TCHAR* Name);

    // chhote widget banane wale helpers
    TSharedRef<SWidget> Icon(const TCHAR* Tex, float Size, FLinearColor Tint = FLinearColor::White);
    TSharedRef<SWidget> IconButton(const TCHAR* Tex, const TCHAR* Label, FOnClicked OnClick, float Size = 44.0f);
    TSharedRef<SWidget> YellowButton(TAttribute<FText> Label, FOnClicked OnClick, int32 FontSize, float W, float H, TAttribute<bool> Enabled = true);
    TSharedRef<SWidget> TopBar(const TCHAR* Title, FOnClicked OnBack);
    TSharedRef<SWidget> Currency(const TCHAR* Tex, TAttribute<FText> Amount);

    TSharedPtr<SWidget> Current;
    TMap<FString, TSharedPtr<FSlateBrush>> Brushes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UTexture2D>> Textures;

    UPROPERTY(Transient)
    TObjectPtr<USBProfileSave> Profile = nullptr;

    FString PendingName;
    bool bPendingFemale = false;
    bool bAgreed = true;
    bool bSettingsOpen = false;
    int32 SelectedMode = 0;           // 0 Solo, 1 Duo, 2 Squad
    bool bFPP = false;
    double SplashStart = 0.0;
    double TitleStart = 0.0;
    double MatchingStart = -1.0;      // >= 0: "Matching..." chal raha hai
    double ToastUntil = 0.0;
    FString ToastText;
    bool bTitleReady = false;
    // lobby ka 3D: camera ka halka hilna, character ghumana (mouse kheench kar)
    TWeakObjectPtr<class ACameraActor> LobbyCam;
    TWeakObjectPtr<class ASkeletalMeshActor> LobbyChar;
    FVector CamBase = FVector::ZeroVector;
    FRotator CamRotBase = FRotator::ZeroRotator;
    float CharYawBase = 0.0f;
    float CharSpin = 0.0f;

    /** Idle animation ke uthe hue kandhe theek karne ke liye character ki poseable nakal. */
    UPROPERTY(Transient)
    TObjectPtr<class UPoseableMeshComponent> LobbyPose = nullptr;
    void FixLobbyPose();
    TSharedRef<class SWidget> GfxButton(int32 Level, const TCHAR* Label);
    int32 GfxLevel = -1;

public:
    /** Kandhe (clavicle) kitne degree neeche. -ClavDown= se test. */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Lobby")
    float ClavDown = 16.0f;

    /** Baazu (upperarm) body ki taraf kitna. -ArmIn= */
    UPROPERTY(EditAnywhere, Category = "KAALRAAT|Lobby")
    float ArmIn = 5.0f;
private:
    FTimerHandle SplashTimer;
    FTimerHandle MatchTimer;
};

/** Front-end map ka game mode: koi kirdaar nahi, sirf UI. */
UCLASS()
class STORMBREAKER_API ASBFrontEndGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASBFrontEndGameMode();
};
