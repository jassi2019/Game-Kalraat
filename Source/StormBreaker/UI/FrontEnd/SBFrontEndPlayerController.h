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

private:
    void ShowSplash();
    void ShowTitle();
    void ShowLogin();
    void ShowLobby();
    void UpdateLobbyCharacter();
    void SetScreen(TSharedRef<SWidget> Widget);
    void StartMatch();
    const FSlateBrush* Brush(const TCHAR* Name);

    TSharedPtr<SWidget> Current;
    TMap<FString, TSharedPtr<FSlateBrush>> Brushes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UTexture2D>> Textures;

    UPROPERTY(Transient)
    TObjectPtr<USBProfileSave> Profile = nullptr;

    FString PendingName;
    bool bPendingFemale = false;
    int32 SelectedMode = 0;           // 0 Solo, 1 Duo, 2 Squad
    double SplashStart = 0.0;
    double TitleStart = 0.0;
    bool bTitleReady = false;
    FTimerHandle SplashTimer;
};

/** Front-end map ka game mode: koi kirdaar nahi, sirf UI. */
UCLASS()
class STORMBREAKER_API ASBFrontEndGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASBFrontEndGameMode();
};
