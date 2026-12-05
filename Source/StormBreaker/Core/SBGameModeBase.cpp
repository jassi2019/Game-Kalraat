// Copyright StormBreaker Games. All Rights Reserved.

#include "Core/SBGameModeBase.h"
#include "Core/SBPlayerController.h"
#include "Character/SBWalkerCharacter.h"
#include "UI/SBGameHUD.h"
#include "Environment/SBAnimalDirector.h"
#include "EngineUtils.h"

ASBGameModeBase::ASBGameModeBase()
{
    PlayerControllerClass = ASBPlayerController::StaticClass();
    DefaultPawnClass = ASBWalkerCharacter::StaticClass();
    HUDClass = ASBGameHUD::StaticClass();                      // minimap + M se poora naksha      // khelne layak khiladi (chal/daud, gaadi chala sake)
}

void ASBGameModeBase::StartPlay()
{
    Super::StartPlay();
    // janwaron ko chalane wala (level mein pehle se na ho to)
    if (!TActorIterator<ASBAnimalDirector>(GetWorld()))
    {
        GetWorld()->SpawnActor<ASBAnimalDirector>();
    }
}
