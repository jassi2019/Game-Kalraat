// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "SBProfileSave.generated.h"

/**
 * Khiladi ki profile (phone/PC par save): naam, kirdaar (purush/mahila), level.
 * Login screen ise banata hai, lobby aur game ise padhte hain.
 */
UCLASS()
class STORMBREAKER_API USBProfileSave : public USaveGame
{
    GENERATED_BODY()

public:
    static constexpr const TCHAR* SlotName = TEXT("KaalraatProfile");

    UPROPERTY(SaveGame)
    FString PlayerName;

    /** false = male, true = female (female model aane tak male hi dikhta hai) */
    UPROPERTY(SaveGame)
    bool bFemale = false;

    /** Kaunsa look (kapde): 0 = grey T-shirt, 1 = jacket, 2 = bina shirt. */
    UPROPERTY(SaveGame)
    int32 Outfit = 0;

    UPROPERTY(SaveGame)
    int32 Level = 1;

    UPROPERTY(SaveGame)
    int32 MatchesPlayed = 0;

    /** Lobby currency (abhi sirf dikhane ke liye). */
    UPROPERTY(SaveGame)
    int32 Gold = 1200;

    UPROPERTY(SaveGame)
    int32 Shards = 60;

    /** Terms maan liye (login screen ka checkbox). */
    UPROPERTY(SaveGame)
    bool bAgreedTerms = false;

    /** Kitne looks hain, aur har look ka model / naam. */
    static int32 NumOutfits();
    static FSoftObjectPath OutfitMesh(int32 Index);
    static FString OutfitName(int32 Index);

    /** Profile load karo; na mile to nullptr. */
    static USBProfileSave* Load();

    /** Save karo (synchronous). */
    bool SaveNow();
};
