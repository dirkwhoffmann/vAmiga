// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------
/// @file

#pragma once

#include "BasicTypes.h"

namespace vamiga {

//
// Enumerations
//

/// Type of a joystick.
enum class JoystickType : long
{
    STANDARD,       ///< Digital joystick with up to three buttons
    CD32_PAD        ///< Game pad of the Amiga CD32 (seven buttons)
};

struct JoystickTypeEnum : utl::Reflectable<JoystickTypeEnum, JoystickType>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(JoystickType::CD32_PAD);

    static const char *_key(JoystickType value)
    {
        switch (value) {

            case JoystickType::STANDARD:    return "STANDARD";
            case JoystickType::CD32_PAD:    return "CD32_PAD";
        }
        return "???";
    }
    static const char *help(JoystickType value)
    {
        switch (value) {

            case JoystickType::STANDARD:    return "Standard joystick";
            case JoystickType::CD32_PAD:    return "CD32 game pad";
        }
        return "???";
    }
};

/* An action performed on a game pad. The CD32 pad uses PRESS_FIRE for the red
 * button and PRESS_FIRE2 for the blue button. The GUI stores the raw values in
 * the user defaults. Hence, new actions must be added at the end.
 */
/// An action performed on a game pad.
enum class GamePadAction : long
{
    PULL_UP = 0,    // Pull the joystick up
    PULL_DOWN,      // Pull the joystick down
    PULL_LEFT,      // Pull the joystick left
    PULL_RIGHT,     // Pull the joystick right
    PRESS_FIRE,     // Press the first joystick button
    PRESS_FIRE2,    // Press the second joystick button
    PRESS_FIRE3,    // Press the third joystick button
    PRESS_LEFT,     // Press the left mouse button
    PRESS_MIDDLE,   // Press the middle mouse button
    PRESS_RIGHT,    // Press the right mouse button
    RELEASE_X,      // Move back to neutral horizontally
    RELEASE_Y,      // Move back to neutral vertically
    RELEASE_XY,     // Move back to neutral
    RELEASE_FIRE,   // Release the first joystick button
    RELEASE_FIRE2,  // Release the second joystick button
    RELEASE_FIRE3,  // Release the third joystick button
    RELEASE_LEFT,   // Release the left mouse button
    RELEASE_MIDDLE, // Release the middle mouse button
    RELEASE_RIGHT,  // Release the right mouse button
    PRESS_GREEN,    // Press the green button (CD32 pad)
    PRESS_YELLOW,   // Press the yellow button (CD32 pad)
    PRESS_REWIND,   // Press the left shoulder button (CD32 pad)
    PRESS_FORWARD,  // Press the right shoulder button (CD32 pad)
    PRESS_PLAY,     // Press the play button (CD32 pad)
    RELEASE_GREEN,  // Release the green button (CD32 pad)
    RELEASE_YELLOW, // Release the yellow button (CD32 pad)
    RELEASE_REWIND, // Release the left shoulder button (CD32 pad)
    RELEASE_FORWARD,// Release the right shoulder button (CD32 pad)
    RELEASE_PLAY    // Release the play button (CD32 pad)
};

struct GamePadActionEnum : utl::Reflectable<GamePadActionEnum, GamePadAction>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(GamePadAction::RELEASE_PLAY);
    
    static const char *_key(GamePadAction value)
    {
        switch (value) {
                
            case GamePadAction::PULL_UP:        return "PULL_UP";
            case GamePadAction::PULL_DOWN:      return "PULL_DOWN";
            case GamePadAction::PULL_LEFT:      return "PULL_LEFT";
            case GamePadAction::PULL_RIGHT:     return "PULL_RIGHT";
            case GamePadAction::PRESS_FIRE:     return "PRESS_FIRE";
            case GamePadAction::PRESS_FIRE2:    return "PRESS_FIRE2";
            case GamePadAction::PRESS_FIRE3:    return "PRESS_FIRE3";
            case GamePadAction::PRESS_LEFT:     return "PRESS_LEFT";
            case GamePadAction::PRESS_MIDDLE:   return "PRESS_MIDDLE";
            case GamePadAction::PRESS_RIGHT:    return "PRESS_RIGHT";
            case GamePadAction::RELEASE_X:      return "RELEASE_X";
            case GamePadAction::RELEASE_Y:      return "RELEASE_Y";
            case GamePadAction::RELEASE_XY:     return "RELEASE_XY";
            case GamePadAction::RELEASE_FIRE:   return "RELEASE_FIRE";
            case GamePadAction::RELEASE_FIRE2:  return "RELEASE_FIRE2";
            case GamePadAction::RELEASE_FIRE3:  return "RELEASE_FIRE3";
            case GamePadAction::RELEASE_LEFT:   return "RELEASE_LEFT";
            case GamePadAction::RELEASE_MIDDLE: return "RELEASE_MIDDLE";
            case GamePadAction::RELEASE_RIGHT:  return "RELEASE_RIGHT";
            case GamePadAction::PRESS_GREEN:    return "PRESS_GREEN";
            case GamePadAction::PRESS_YELLOW:   return "PRESS_YELLOW";
            case GamePadAction::PRESS_REWIND:   return "PRESS_REWIND";
            case GamePadAction::PRESS_FORWARD:  return "PRESS_FORWARD";
            case GamePadAction::PRESS_PLAY:     return "PRESS_PLAY";
            case GamePadAction::RELEASE_GREEN:  return "RELEASE_GREEN";
            case GamePadAction::RELEASE_YELLOW: return "RELEASE_YELLOW";
            case GamePadAction::RELEASE_REWIND: return "RELEASE_REWIND";
            case GamePadAction::RELEASE_FORWARD:return "RELEASE_FORWARD";
            case GamePadAction::RELEASE_PLAY:   return "RELEASE_PLAY";
        }
        return "???";
    }
    static const char *help(GamePadAction value)
    {
        return "";
    }
};


//
// Structures
//

/// Configuration options of a joystick.
typedef struct
{
    JoystickType type;                      ///< Joystick type
    bool autofire;                          ///< Autofire
    bool autofireBursts;                    ///< Burst mode
    isize autofireBullets;                  ///< Number of bullets per burst
    isize autofireDelay;                    ///< Autofire delay (in frames)
}
JoystickConfig;

/// State of a joystick.
typedef struct
{
    bool button;                            ///< The fire button is pressed
    isize axisX;                            ///< Horizontal axis (-1 left, 0 neutral, 1 right)
    isize axisY;                            ///< Vertical axis (-1 up, 0 neutral, 1 down)
}
JoystickInfo;

}
