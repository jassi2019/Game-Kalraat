// Copyright StormBreaker Games. All Rights Reserved.

#include "Core/SBGameModeBase.h"
#include "Core/SBPlayerController.h"
#include "Character/SBWalkerCharacter.h"

ASBGameModeBase::ASBGameModeBase()
{
    PlayerControllerClass = ASBPlayerController::StaticClass();
    DefaultPawnClass = ASBWalkerCharacter::StaticClass();      // khelne layak khiladi (chal/daud, gaadi chala sake)
}
