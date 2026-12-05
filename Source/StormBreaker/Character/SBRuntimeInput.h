// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UInputAction;
class UInputMappingContext;
class APawn;

/**
 * Code se bane Enhanced Input actions (koi .uasset nahi chahiye).
 * Khiladi aur gaadi dono isi se apne controls banate hain.
 */
namespace SBRuntimeInput
{
    /** Boolean action (button). */
    STORMBREAKER_API UInputAction* MakeButton(UObject* Outer, const TCHAR* Name);

    /** 1D axis action. */
    STORMBREAKER_API UInputAction* MakeAxis1D(UObject* Outer, const TCHAR* Name);

    /** 2D axis action. */
    STORMBREAKER_API UInputAction* MakeAxis2D(UObject* Outer, const TCHAR* Name);

    /** Key ko action se jodta hai. bNegate = value ulti, bSwizzle = X ko Y banata hai (W/S ke liye). */
    STORMBREAKER_API void Map(UInputMappingContext* Context, UInputAction* Action, FKey Key, bool bNegate = false, bool bSwizzle = false);

    /** WASD -> 2D move (X = right, Y = forward). */
    STORMBREAKER_API void MapWASD(UInputMappingContext* Context, UInputAction* Move2D);

    /** Pawn ke local player par context lagata hai (purane sab hata kar). */
    STORMBREAKER_API void Apply(APawn* Pawn, UInputMappingContext* Context);
}
