// Copyright StormBreaker Games. All Rights Reserved.

#include "Character/SBRuntimeInput.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace SBRuntimeInput
{
    static UInputAction* Make(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
    {
        UInputAction* Action = NewObject<UInputAction>(Outer, FName(Name), RF_Transient);
        Action->ValueType = Type;
        return Action;
    }

    UInputAction* MakeButton(UObject* Outer, const TCHAR* Name) { return Make(Outer, Name, EInputActionValueType::Boolean); }
    UInputAction* MakeAxis1D(UObject* Outer, const TCHAR* Name) { return Make(Outer, Name, EInputActionValueType::Axis1D); }
    UInputAction* MakeAxis2D(UObject* Outer, const TCHAR* Name) { return Make(Outer, Name, EInputActionValueType::Axis2D); }

    void Map(UInputMappingContext* Context, UInputAction* Action, FKey Key, bool bNegate, bool bSwizzle)
    {
        if (!Context || !Action)
        {
            return;
        }
        FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
        if (bSwizzle)
        {
            UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
            Swizzle->Order = EInputAxisSwizzle::YXZ;
            Mapping.Modifiers.Add(Swizzle);
        }
        if (bNegate)
        {
            UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
            Mapping.Modifiers.Add(Negate);
        }
    }

    void MapWASD(UInputMappingContext* Context, UInputAction* Move2D)
    {
        Map(Context, Move2D, EKeys::W, false, true);
        Map(Context, Move2D, EKeys::S, true, true);
        Map(Context, Move2D, EKeys::D, false, false);
        Map(Context, Move2D, EKeys::A, true, false);
        Map(Context, Move2D, EKeys::Gamepad_Left2D, false, false);
    }

    void Apply(APawn* Pawn, UInputMappingContext* Context)
    {
        if (!Pawn || !Context)
        {
            return;
        }
        const APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
        if (!PC)
        {
            return;
        }
        if (ULocalPlayer* LP = PC->GetLocalPlayer())
        {
            if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            {
                Subsystem->ClearAllMappings();
                Subsystem->AddMappingContext(Context, 0);
            }
        }
    }
}
