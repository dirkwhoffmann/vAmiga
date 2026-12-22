// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "BasicTypes.h"

namespace vamiga {

/* A serial EEPROM of type 24C08 (1024 x 8 bits). The CD32 stores high scores
 * and saved games in this chip.
 *
 * The chip is connected via an I2C bus which consists of a clock line (SCL) and
 * a data line (SDA). Both lines are high if nobody pulls them down. The master
 * changes SDA while SCL is low. There are two exceptions: A falling edge of SDA
 * while SCL is high starts a transfer (START) and a rising edge ends it (STOP).
 *
 * All data is transmitted in frames of nine clock pulses. The first eight carry
 * a byte (MSB first). During the ninth, the receiver pulls SDA low to
 * acknowledge the byte. A transfer starts with the device address:
 *
 *     1 0 1 0 x A9 A8 R/W
 *
 * If R/W is 0, the next frame carries the lower eight address bits and all
 * following frames carry data to be written. If R/W is 1, the chip sends data,
 * starting at the current address, until a byte is not acknowledged.
 *
 * Data is written in pages of 16 bytes. The chip collects the bytes and
 * programs the page when the transfer is stopped. The time this takes on the
 * real chip is not emulated.
 */
class Eeprom {

public:

    // Capacity in bytes
    static constexpr isize SIZE = 1024;

    // Size of a page that can be written at once
    static constexpr isize PAGE_SIZE = 16;

    // Memory contents
    u8 mem[SIZE] = {};

private:

    enum class Mode : u8
    {
        IDLE,       // Waiting for a START condition
        DEVICE,     // Receiving the device address
        ADDRESS,    // Receiving the lower address bits
        WRITE,      // Receiving data
        READ        // Sending data
    };

    // Current state of the transfer
    Mode mode = Mode::IDLE;

    // Bus lines as driven by the master
    bool scl = true;
    bool sda = true;

    // Data line as driven by the chip
    bool out = true;

    // Number of clock pulses seen in the current frame
    u8 pulses = 0;

    // The byte being received or sent
    u8 shift = 0;

    // The current memory address
    u16 addr = 0;

    // The page to be written and a bit mask marking the received bytes
    u8 page[PAGE_SIZE] = {};
    u16 pageMask = 0;

public:

    // Serializes the bus state (the memory contents is persistent)
    template <class T>
    void serialize(T& worker)
    {
        worker

        << mode
        << scl
        << sda
        << out
        << pulses
        << shift
        << addr
        << page
        << pageMask;
    }

    // Releases the bus and aborts the current transfer
    void reset();

    /* Sets the bus lines. If both lines change, the clock changes first.
     * Returns true if the memory contents has changed.
     */
    bool setLines(bool scl, bool sda);

    // Returns the levels of the bus lines
    bool getSCL() const { return scl; }
    bool getSDA() const { return sda && out; }

private:

    void setSCL(bool value);
    bool setSDA(bool value);

    // Processes the received byte. Returns true if it is acknowledged.
    bool receive();

    // Writes the received bytes into memory. Returns true if anything changed.
    bool program();
};

}
