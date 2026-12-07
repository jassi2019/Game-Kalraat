// Copyright StormBreaker Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class APlayerController;

/**
 * Phone (touch) ke liye screen par buttons: FIRE, AIM, JUMP, PICK, RIDE, RELOAD, HEAL, MAP, RUN.
 * Har button andar se gamepad ka button dabata hai, isliye character, gaadi aur ship sab bina
 * alag code ke chalte hain. Chalna/dekhna Unreal ka apna virtual joystick (DefaultTouchInterface).
 * PC par -Touch command line se bhi test kar sakte ho.
 */
namespace SBTouchControls
{
    /** Kya touch buttons dikhane chahiye (Android / -Touch). */
    bool ShouldShow();

    /** Game viewport mein buttons jodo (ek hi baar). */
    void Install(APlayerController* PC);

    /** Viewport se hatao (lobby wapas jaate waqt). */
    void Remove();
}
