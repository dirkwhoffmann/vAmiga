// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "KeyboardTypes.h"
#include "AgnusTypes.h"
#include "SubComponent.h"
#include "CmdQueue.h"
#include "utl/storage.h"
#include "utl/wrappers.h"

namespace vamiga {

class Keyboard final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Keyboard,
        .name           = "Keyboard",
        .description    = "Keyboard",
        .shell          = "keyboard"
    }};

    Options options = {

        Opt::KBD_ACCURACY
    };

public:

    // Result of the latest inspection
    utl::Backed<KeyboardInfo> info;

private:

    // Current configuration
    KeyboardConfig config;

    // The current keyboard state
    KbState state;
    
    // Shift register storing the transmission bits
    u8 shiftReg;
    
    /* Time stamps recording an Amiga triggered change of the SP line. The SP
     * line is driven by the Amiga to transmit a handshake.
     */
    Cycle spLow;
    Cycle spHigh;

    // The keycode type-ahead buffer. The Amiga can hold up to 10 keycodes
    utl::RingBuffer<KeyCode, 10> queue;

    // Remebers the keys that are currently held down
    bool keyDown[128];

    // Marks keys that stay down when release() is called
    bool locked[128] = { };

    // Remembers the media keys that are processed by the CD drive (CDTV)
    bool intercepted[128] = { };

    // Delayed keyboard commands (used, e.g., for auto-typing)
    utl::SortedRingBuffer<Command, 1024> pending;


    //
    // Methods
    //
    
public:
    
    Keyboard(Amiga& ref);

    Keyboard& operator= (const Keyboard& other) {

        CLONE(state)
        CLONE(shiftReg)
        CLONE(spLow)
        CLONE(spHigh)
        CLONE(queue)
        CLONE(pending)
        CLONE_ARRAY(intercepted)

        CLONE(config)

        return *this;
    }

    
    //
    // Methods from CoreObject
    //
    
private:
    
    void _dump(Category category, std::ostream &os) const override;
    
    
    //
    // Methods from CoreComponent
    //

private:
    
    template <class T>
    void serialize(T& worker)
    {
        worker

        << state
        << shiftReg
        << spLow
        << spHigh
        << queue;

        if (isResetter(worker)) return;

        worker

        << config.accurate;

    } SERIALIZERS(serialize);

    void _didReset(bool hard) override;
    
public:

    const Descriptions &getDescriptions() const override { return descriptions; }

    
    //
    // Analyzing
    //

public:

    KeyboardInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:
    
    const KeyboardConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt option, i64 value) override;

    
    //
    // Pressing and releasing keys
    //
    
public:

    // Checks whether a certain key is pressed
    bool isPressed(KeyCode keycode) const;

    // Presses or releases a key
    void press(KeyCode keycode);
    void release(KeyCode keycode);
    void toggle(KeyCode keycode);
    void releaseAll();

    // Checks whether a certain key is locked
    bool isLocked(KeyCode keycode) const;

    // Locks or unlocks a key. A locked key stays down until it is unlocked,
    // even if release() is called on it.
    void lock(KeyCode keycode);
    void unlock(KeyCode keycode);
    void unlockAll();

    /* Returns the key that types a character on a US keyboard, and whether
     * it has to be combined with SHIFT. Newline maps to RETURN, tab to TAB,
     * and backspace to BACKSPACE.
     */
    static optional<std::pair<KeyCode, bool>> keyFor(char c);

    /* Auto-types a string. The key events are queued with increasing delays,
     * so the function can be called from any thread. Characters without a
     * key on a US keyboard are skipped.
     */
    void autoType(const string &text);

    // Discards all pending key events
    void abortTyping();
    
private:

    // Checks whether a key is processed by the CD drive instead of the Amiga
    bool isIntercepted(KeyCode keycode) const;

    // Wake up the keyboard if it has gone idle
    void wakeUp();
    

    //
    // Talking to the Amiga
    //
    
public:

    /* Emulates a change on the SP line. This function is called whenever the
     * CIA switches the serial register from input mode to output mode or vice
     * versa. The SP line is controlled by the Amiga to signal a handshake.
     */
    void setSPLine(bool value, Cycle cycle);
    
    // Services a keyboard event
    void serviceKeyboardEvent(EventID id);

    // Services an auto typing event
    void serviceKeyEvent();
    
    
    //
    // Running the device
    //

private:

    // Processes a detected handshake
    void processHandshake();

    // Performs all actions according to the current state
    void execute();
    
    // Sends a keycode to the Amiga
    void sendKeyCode(u8 keyCode);

    // Sends a sync pulse to the Amiga
    void sendSyncPulse();


    //
    // Processing commands and events
    //

public:

    // Processes a command from the command queue
    void processCommand(const Command &cmd);
};

}
