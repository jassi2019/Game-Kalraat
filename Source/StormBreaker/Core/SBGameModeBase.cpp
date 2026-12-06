// Copyright StormBreaker Games. All Rights Reserved.

#include "Core/SBGameModeBase.h"
#include "Core/SBPlayerController.h"
#include "Character/SBWalkerCharacter.h"
#include "UI/SBGameHUD.h"
#include "Environment/SBAnimalDirector.h"
#include "Gameplay/SBLoot.h"
#include "Gameplay/SBShipDrop.h"
#include "Gameplay/SBBots.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"

ASBGameModeBase::ASBGameModeBase()
{
    PlayerControllerClass = ASBPlayerController::StaticClass();
    DefaultPawnClass = ASBWalkerCharacter::StaticClass();
    HUDClass = ASBGameHUD::StaticClass();                      // minimap + M se poora naksha      // khelne layak khiladi (chal/daud, gaadi chala sake)
}

void ASBGameModeBase::StartPlay()
{
    Super::StartPlay();
    // samundar ka bada plane sirf dikhne ke liye: us par khada na ho sake (tairna SBWalkerCharacter karta hai)
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        UStaticMeshComponent* C = It->GetStaticMeshComponent();
        if (C && C->GetStaticMesh() && C->GetStaticMesh()->GetName() == TEXT("Plane") && It->GetActorScale3D().X > 1000.0f)
        {
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            UE_LOG(LogTemp, Warning, TEXT("Samundar plane %s: collision band"), *It->GetName());
        }
    }
    // janwaron ko chalane wala (level mein pehle se na ho to)
    if (!TActorIterator<ASBAnimalDirector>(GetWorld()))
    {
        GetWorld()->SpawnActor<ASBAnimalDirector>();
    }
    // gharon mein loot
    if (!TActorIterator<ASBLootDirector>(GetWorld()))
    {
        GetWorld()->SpawnActor<ASBLootDirector>();
    }
    // match ki shuruaat: ship se island par (bSkipShip = test ke liye seedha zameen par)
    if (!bSkipShip && !FParse::Param(FCommandLine::Get(), TEXT("NoShip")) && !TActorIterator<ASBShipDrop>(GetWorld()))
    {
        GetWorld()->SpawnActor<ASBShipDrop>();
    }
    // bots + kill feed + jeet/haar
    if (!TActorIterator<ASBMatchDirector>(GetWorld()))
    {
        GetWorld()->SpawnActor<ASBMatchDirector>();
    }
}
