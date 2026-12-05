// Copyright StormBreaker Games. All Rights Reserved.

#include "UI/FrontEnd/SBProfileSave.h"

#include "Kismet/GameplayStatics.h"

USBProfileSave* USBProfileSave::Load()
{
    if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
    {
        return Cast<USBProfileSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
    }
    return nullptr;
}

bool USBProfileSave::SaveNow()
{
    return UGameplayStatics::SaveGameToSlot(this, SlotName, 0);
}

namespace
{
    struct FOutfit { const TCHAR* Path; const TCHAR* Name; };
    const FOutfit GOutfits[] =
    {
        { TEXT("/Game/Man/Mesh/Full/SK_Man_Full_03.SK_Man_Full_03"), TEXT("GREY T-SHIRT") },
        { TEXT("/Game/Man/Mesh/Full/SK_Man_Full_04.SK_Man_Full_04"), TEXT("LEATHER JACKET") },
        { TEXT("/Game/Man/Mesh/Full/SK_Man_Full_02.SK_Man_Full_02"), TEXT("SHIRTLESS") },
    };
}

int32 USBProfileSave::NumOutfits()
{
    return UE_ARRAY_COUNT(GOutfits);
}

FSoftObjectPath USBProfileSave::OutfitMesh(int32 Index)
{
    return FSoftObjectPath(GOutfits[FMath::Clamp(Index, 0, NumOutfits() - 1)].Path);
}

FString USBProfileSave::OutfitName(int32 Index)
{
    return GOutfits[FMath::Clamp(Index, 0, NumOutfits() - 1)].Name;
}
