// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Joystick.h"
#include "Amiga.h"
#include "utl/io.h"
#include <climits>
#include <sstream>

namespace vamiga {

Joystick::Joystick(Amiga& ref, ControlPort& pref) : SubComponent(ref, pref.objid), port(pref)
{
    info.bind([this] { return cacheInfo(); } );
};

JoystickInfo
Joystick::cacheInfo() const
{
    JoystickInfo info;

    info.button = button;
    info.axisX  = axisX;
    info.axisY  = axisY;

    return info;
}

i64
Joystick::getOption(Opt option) const
{
    switch (option) {

        case Opt::JOY_TYPE:                return (i64)config.type;
        case Opt::JOY_AUTOFIRE:            return (i64)config.autofire;
        case Opt::JOY_AUTOFIRE_BURSTS:     return (i64)config.autofireBursts;
        case Opt::JOY_AUTOFIRE_BULLETS:    return (i64)config.autofireBullets;
        case Opt::JOY_AUTOFIRE_DELAY:      return (i64)config.autofireDelay;

        default:
            fatalError;
    }
}

void
Joystick::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::JOY_TYPE:

            if (!JoystickTypeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, JoystickTypeEnum::keyList());
            }
            return;

        case Opt::JOY_AUTOFIRE:
        case Opt::JOY_AUTOFIRE_BURSTS:
        case Opt::JOY_AUTOFIRE_BULLETS:
        case Opt::JOY_AUTOFIRE_DELAY:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
Joystick::setOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::JOY_TYPE:

            config.type = JoystickType(value);
            return;

        case Opt::JOY_AUTOFIRE:

            config.autofire = bool(value);
            return;

        case Opt::JOY_AUTOFIRE_BURSTS:

            config.autofireBursts = bool(value);
            return;

        case Opt::JOY_AUTOFIRE_BULLETS:

            config.autofireBullets = isize(value);
            return;

        case Opt::JOY_AUTOFIRE_DELAY:

            config.autofireDelay = isize(value);
            return;

        default:
            fatalError;
    }
}

void
Joystick::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("Button 1 pressed") << bol(button) << std::endl;
        os << tab("Button 2 pressed") << bol(button2) << std::endl;
        os << tab("Button 3 pressed") << bol(button3) << std::endl;

        if (isCD32Pad()) {

            os << tab("Green button pressed") << bol(green) << std::endl;
            os << tab("Yellow button pressed") << bol(yellow) << std::endl;
            os << tab("Rewind button pressed") << bol(rewind) << std::endl;
            os << tab("Forward button pressed") << bol(forward) << std::endl;
            os << tab("Play button pressed") << bol(play) << std::endl;
            os << tab("Serial mode") << bol(pin5Low) << std::endl;
            os << tab("Shift register") << hex(shiftReg) << std::endl;
        }
        os << tab("X axis") << dec(axisX) << std::endl;
        os << tab("Y axis") << dec(axisY) << std::endl;
    }
}

void
Joystick::_didLoad()
{
    // Discard any active joystick movements
    button = false;
    green = yellow = rewind = forward = play = false;
    axisX = 0;
    axisY = 0;
}

void
Joystick::setButton(bool value)
{
    logmsg(LOG_PRT, "Button = %d\n", value);
    button = value;
}

bool
Joystick::isAutofiring()
{
    return bulletCounter > 0;
}

void
Joystick::startAutofire()
{
    logmsg(LOG_PRT, "startAutofire()\n");

    // Load magazine
    reload(config.autofireBursts ? config.autofireBullets : INT_MAX);

    // Fire the first shot
    setButton(true);

    // Schedule the release event
    nextAutofireReleaseFrame = agnus.pos.frame + config.autofireDelay;
}

void
Joystick::stopAutofire()
{
    logmsg(LOG_PRT, "stopAutofire()\n");

    // Release button and empty the bullet counter
    setButton(false);
    bulletCounter = 0;

    // Clear all events
    nextAutofireFrame = nextAutofireReleaseFrame = 0;
}

void
Joystick::reload(isize bullets)
{
    bulletCounter = bullets;
}

u8
Joystick::padButtons() const
{
    u8 pressed = 0;

    if (button2) SET_BIT(pressed, 0);   // Blue
    if (button)  SET_BIT(pressed, 1);   // Red
    if (yellow)  SET_BIT(pressed, 2);
    if (green)   SET_BIT(pressed, 3);
    if (forward) SET_BIT(pressed, 4);
    if (rewind)  SET_BIT(pressed, 5);
    if (play)    SET_BIT(pressed, 6);

    return (u8)~pressed;
}

void
Joystick::updatePins(bool pin5, bool pin6)
{
    if (!pin5 && !pin5Low) {

        // Latch the buttons when serial mode is entered
        shiftReg = padButtons();

    } else if (!pin5 && pin6 && pin6Low) {

        // Shift on a rising clock edge
        shiftReg >>= 1;
    }

    pin5Low = !pin5;
    pin6Low = !pin6;
}

void
Joystick::changePotgo(u16 &potgo) const
{
    u16 maskR = port.isPort1() ? 0x0400 : 0x4000;
    u16 maskM = port.isPort1() ? 0x0100 : 0x1000;

    if (isCD32Pad()) {

        // Pin 9 carries the serial data or the state of the blue button
        bool level = pin5Low ? shiftReg & 1 : !button2;

        // Lines driven by the Amiga keep their level (output enable bits)
        if (!level) {
            potgo &= ~maskR;
        } else if (!(paula.potgo & (maskR << 1))) {
            potgo |= maskR;
        }
        if (!(paula.potgo & (maskM << 1))) {
            potgo |= maskM;
        }
        return;
    }

    if (button2) {
        potgo &= ~maskR;
    } else {
        potgo |= maskR;
    }

    if (button3) {
        potgo &= ~maskM;
    } else { 
        potgo |= maskM;
    }
}

void
Joystick::changePra(u8 &pra) const
{
    u16 mask = port.isPort1() ? 0x40 : 0x80;

    // In serial mode, the red button is disconnected from the fire button line
    if (isCD32Pad() && pin5Low) return;

    if (button) pra &= ~mask;
}

u16
Joystick::joydat() const
{
    // logmsg("joydat\n");

    u16 result = 0;

    /* 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
     * Y7 Y6 Y5 Y4 Y3 Y2 Y1 Y0 X7 X6 X5 X4 X3 X2 X1 X0
     *
     *      Left: Y1 = 1
     *     Right: X1 = 1
     *        Up: Y0 xor Y1 = 1
     *      Down: X0 xor X1 = 1
     */

    if (axisX == -1) result |= 0x0300;
    else if (axisX == 1) result |= 0x0003;

    if (axisY == -1) result ^= 0x0100;
    else if (axisY == 1) result ^= 0x0001;

    return result;
}

u8
Joystick::ciapa() const
{
    return button ? (port.isPort1() ? 0xBF : 0x7F) : 0xFF;
}

void
Joystick::trigger(GamePadAction event)
{
    GamePadActionEnum::validate(event);

    logmsg(LOG_PRT, "trigger(%s)\n", GamePadActionEnum::key(event));

    switch (event) {

        case GamePadAction::PULL_UP:       axisY = -1; break;
        case GamePadAction::PULL_DOWN:     axisY =  1; break;
        case GamePadAction::PULL_LEFT:     axisX = -1; break;
        case GamePadAction::PULL_RIGHT:    axisX =  1; break;
        case GamePadAction::PRESS_FIRE2:   button2 = true; break;
        case GamePadAction::PRESS_FIRE3:   button3 = true; break;
        case GamePadAction::RELEASE_X:     axisX =  0; break;
        case GamePadAction::RELEASE_Y:     axisY =  0; break;
        case GamePadAction::RELEASE_XY:    axisX = axisY = 0; break;
        case GamePadAction::RELEASE_FIRE2: button2 = false; break;
        case GamePadAction::RELEASE_FIRE3: button3 = false; break;

        case GamePadAction::PRESS_GREEN:     green = true; break;
        case GamePadAction::PRESS_YELLOW:    yellow = true; break;
        case GamePadAction::PRESS_REWIND:    rewind = true; break;
        case GamePadAction::PRESS_FORWARD:   forward = true; break;
        case GamePadAction::PRESS_PLAY:      play = true; break;
        case GamePadAction::RELEASE_GREEN:   green = false; break;
        case GamePadAction::RELEASE_YELLOW:  yellow = false; break;
        case GamePadAction::RELEASE_REWIND:  rewind = false; break;
        case GamePadAction::RELEASE_FORWARD: forward = false; break;
        case GamePadAction::RELEASE_PLAY:    play = false; break;

        case GamePadAction::PRESS_FIRE:

            // If autofire is enabled...
            if (config.autofire) {

                // ...check if we are currently firing.
                if (isAutofiring()) {

                    // If yes, the required action depends on the autofire mode.
                    if (config.autofireBursts) {

                        // In burst mode, reload the magazine.
                        reload(config.autofireBullets);

                    } else {

                        // Otherwise, stop firing.
                        stopAutofire();
                    }

                } else {

                    // We are currently not firing. Initiate the first shot.
                    startAutofire();
                }

            } else {

                setButton(true);
            }
            break;

        case GamePadAction::RELEASE_FIRE:

            if (!config.autofire) setButton(false);
            break;

        default:
            break;
    }
    port.setDevice(ControlPortDevice::JOYSTICK);
}

void
Joystick::trigger(const std::array<bool, 5> &state, const std::array<bool, 5> &previous)
{
    trigger(state[0] ? GamePadAction::PULL_UP : state[1] ? GamePadAction::PULL_DOWN : GamePadAction::RELEASE_Y);
    trigger(state[2] ? GamePadAction::PULL_LEFT : state[3] ? GamePadAction::PULL_RIGHT : GamePadAction::RELEASE_X);

    // Forward the fire button only if it has changed (a repeated press would toggle autofire)
    if (state[4] != previous[4]) {

        trigger(state[4] ? GamePadAction::PRESS_FIRE : GamePadAction::RELEASE_FIRE);
    }
}

void
Joystick::eofHandler()
{
    if (isAutofiring()) {

        if (agnus.pos.frame == nextAutofireFrame) {

            setButton(true);
            nextAutofireReleaseFrame = nextAutofireFrame + config.autofireDelay;
        }

        if (agnus.pos.frame == nextAutofireReleaseFrame) {

            setButton(false);
            if (--bulletCounter > 0) {
                nextAutofireFrame = nextAutofireReleaseFrame + config.autofireDelay;
            } else {
                stopAutofire();
            }
        }
    }
}

}
