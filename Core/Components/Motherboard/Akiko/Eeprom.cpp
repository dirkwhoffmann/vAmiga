// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Eeprom.h"

namespace vamiga {

void
Eeprom::reset()
{
    mode = Mode::IDLE;
    scl = sda = out = true;
    pulses = 0;
    pageMask = 0;
}

bool
Eeprom::setLines(bool scl, bool sda)
{
    setSCL(scl);
    return setSDA(sda);
}

void
Eeprom::setSCL(bool value)
{
    if (scl == value) return;
    scl = value;

    if (mode == Mode::IDLE) return;

    if (scl) {

        pulses++;

        if (mode != Mode::READ) {

            // Sample the data line
            if (pulses <= 8) shift = u8(shift << 1 | (sda ? 1 : 0));

        } else if (pulses == 9 && sda) {

            // The master did not acknowledge the byte
            mode = Mode::IDLE;
        }
        return;
    }

    // The chip changes its output after the falling edge
    out = true;

    if (pulses == 8) {

        // Acknowledge the received byte or give way to the master
        if (mode != Mode::READ) {

            if (receive()) { out = false; } else { mode = Mode::IDLE; }
        }
        return;
    }

    if (pulses >= 9) {

        // Begin with the next frame
        pulses = 0;

        if (mode == Mode::DEVICE) {
            mode = (shift & 1) ? Mode::READ : Mode::ADDRESS;
        } else if (mode == Mode::ADDRESS) {
            mode = Mode::WRITE;
        }
        if (mode == Mode::READ) {

            shift = mem[addr];
            addr = (addr + 1) % SIZE;
        }
    }

    if (mode == Mode::READ) out = shift & (0x80 >> pulses);
}

bool
Eeprom::setSDA(bool value)
{
    if (sda == value) return false;
    sda = value;

    // Data may change freely while the clock is low
    if (!scl) return false;

    out = true;
    pulses = 0;

    if (!sda) {

        // START condition
        mode = Mode::DEVICE;
        pageMask = 0;
        return false;
    }

    // STOP condition
    mode = Mode::IDLE;
    return program();
}

bool
Eeprom::receive()
{
    switch (mode) {

        case Mode::DEVICE:

            if ((shift & 0xF0) != 0xA0) return false;

            // The upper address bits are only taken over when writing
            if (!(shift & 1)) addr = u16((shift & 0b110) << 7 | (addr & 0xFF));
            return true;

        case Mode::ADDRESS:

            addr = u16((addr & 0x300) | shift);
            return true;

        case Mode::WRITE:

            // The address wraps around inside the page
            page[addr % PAGE_SIZE] = shift;
            pageMask |= u16(1 << (addr % PAGE_SIZE));
            addr = u16((addr & ~(PAGE_SIZE - 1)) | ((addr + 1) % PAGE_SIZE));
            return true;

        default:
            return false;
    }
}

bool
Eeprom::program()
{
    bool changed = false;

    for (isize i = 0; i < PAGE_SIZE; i++) {

        if (pageMask & (1 << i)) {

            auto &cell = mem[(addr & ~(PAGE_SIZE - 1)) + i];
            changed |= cell != page[i];
            cell = page[i];
        }
    }
    pageMask = 0;
    return changed;
}

}
