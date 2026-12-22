// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "JoystickTypes.h"
#include <array>
#include "SubComponent.h"
#include "utl/wrappers.h"

namespace vamiga {

class Joystick final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::Joystick,
            .name           = "Joystick1",
            .description    = "Joystick in Port 1",
            .shell          = "joystick1"
        },
        {
            .type           = Class::Joystick,
            .name           = "Joystick2",
            .description    = "Joystick in Port 2",
            .shell          = "joystick2"
        }
    };

    Options options = {

        Opt::JOY_TYPE,
        Opt::JOY_AUTOFIRE,
        Opt::JOY_AUTOFIRE_BURSTS,
        Opt::JOY_AUTOFIRE_BULLETS,
        Opt::JOY_AUTOFIRE_DELAY
    };

public:

    // Result of the latest inspection
    utl::Backed<JoystickInfo> info;

private:

    // Reference to control port this device belongs to
    ControlPort &port;

    // Current configuration
    JoystickConfig config = {};

    // Button state
    bool button = false;
    bool button2 = false;
    bool button3 = false;

    // Additional buttons of the CD32 pad
    bool green = false;
    bool yellow = false;
    bool rewind = false;
    bool forward = false;
    bool play = false;

    /* Serial interface of the CD32 pad
     *
     * As long as pin 5 is high, the pad behaves like a joystick with two
     * buttons (red = fire button, blue = second button). If the Amiga pulls pin
     * 5 low, the state of all buttons is latched in a shift register whose
     * output is connected to pin 9 (0 = pressed). Pin 6, the fire button line,
     * becomes the clock input. Each rising edge shifts out the next bit:
     *
     *     Blue, Red, Yellow, Green, Forward, Rewind, Play, 1, 0, 0, ...
     *
     * Software detects the pad by checking the bits following the buttons.
     */
    u8 shiftReg = 0;
    bool pin5Low = false;
    bool pin6Low = false;

    // Horizontal joystick position (-1 = left, 1 = right, 0 = released)
    isize axisX = 0;

    // Vertical joystick position (-1 = up, 1 = down, 0 = released)
    isize axisY = 0;

    // Bullet counter used in autofire mode
    isize bulletCounter = 0;

    // Next frame to auto-press or auto-release the fire button
    i64 nextAutofireFrame = 0;
    i64 nextAutofireReleaseFrame = 0;

    
    //
    // Initializing
    //
    
public:
    
    Joystick(Amiga& ref, ControlPort& pref);

    Joystick& operator= (const Joystick& other) {

        CLONE(config)

        CLONE(button)
        CLONE(button2)
        CLONE(button3)
        CLONE(green)
        CLONE(yellow)
        CLONE(rewind)
        CLONE(forward)
        CLONE(play)
        CLONE(shiftReg)
        CLONE(pin5Low)
        CLONE(pin6Low)
        CLONE(axisX)
        CLONE(axisY)
        CLONE(bulletCounter)
        CLONE(nextAutofireFrame)
        CLONE(nextAutofireReleaseFrame)

        return *this;
    }

    
    //
    // Methods from Serializable
    //

private:
    
    template <class T>
    void serialize(T& worker)
    {
        worker

        << shiftReg
        << pin5Low
        << pin6Low;

        if (isResetter(worker)) {

            worker

            << button
            << button2
            << button3
            << green
            << yellow
            << rewind
            << forward
            << play
            << axisX
            << axisY
            << bulletCounter
            << nextAutofireFrame
            << nextAutofireReleaseFrame;

        } else {

            worker

            << config.type
            << config.autofire
            << config.autofireBursts
            << config.autofireBullets
            << config.autofireDelay;
        }

    } SERIALIZERS(serialize);

    void _didLoad() override;


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Analyzing
    //

private:

    JoystickInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const JoystickConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt option, i64 value) override;


    //
    // Using the device
    //
    
public:

    // Checks if this device is a CD32 pad
    bool isCD32Pad() const { return config.type == JoystickType::CD32_PAD; }

    // Informs the device about the levels the Amiga drives on pin 5 and pin 6
    void updatePins(bool pin5, bool pin6);

    // Modifies the POTGOR bits according to the current button state
    void changePotgo(u16 &potgo) const;

    // Modifies the PRA bits of CIA A according to the current button state
    void changePra(u8 &pra) const;

    // Callback handler for function ControlPort::joydat()
    u16 joydat() const;

    // Callback handler for function ControlPort::ciapa()
    u8 ciapa() const;
    
    // Triggers a joystick event
    void trigger(GamePadAction event);

    /* Sets the complete joystick state (up, down, left, right, fire). The
     * directions are applied as given. The fire button is only forwarded if
     * it differs in the previous state, because pressing the button again
     * would toggle autofire.
     */
    void trigger(const std::array<bool, 5> &state, const std::array<bool, 5> &previous);

    // To be called after each frame
    void eofHandler();
    
private:

    // Returns the state of all CD32 pad buttons in shift register format
    u8 padButtons() const;

    // Sets the button state
    void setButton(bool value);

    // Checks whether autofiring is active
    bool isAutofiring();

    // Starts or stops autofire mode
    void startAutofire();
    void stopAutofire();

    // Reloads the autofire magazine
    void reload(isize bullets);
};

}
