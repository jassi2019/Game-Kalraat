// Copyright StormBreaker Games. All Rights Reserved.

#include "Environment/SBPlayerSpawnPoint.h"

ASBPlayerSpawnPoint::ASBPlayerSpawnPoint(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bIsTestSpawn = true;
    SpawnPriority = 0;
}
