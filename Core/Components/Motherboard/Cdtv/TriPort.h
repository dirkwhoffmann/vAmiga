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

/* The 6525 Tri-Port Interface. In the CDTV, it connects the CD drive and the
 * audio converter to the system. The chip has eight registers:
 *
 *     0 : PRA       Port A
 *     1 : PRB       Port B
 *     2 : PRC       Port C (mode 0), Interrupt latches (mode 1)
 *     3 : DDRA      Data direction of port A
 *     4 : DDRB      Data direction of port B
 *     5 : DDRC      Data direction of port C (mode 0), Interrupt mask (mode 1)
 *     6 : CR        Control register
 *     7 : AIR       Active interrupt register
 *
 * Bit 0 of the control register selects the mode. In mode 1, the lower five
 * pins of port C are interrupt inputs. A falling edge sets the corresponding
 * latch. An interrupt is requested if a latch is set that is enabled in the
 * mask register. Writing a 0 into a latch clears it.
 *
 * Reading the active interrupt register clears the latches it reports. Bit 1 of
 * the control register selects between two ways of doing this:
 *
 *     Without priorities : AIR reports all pending interrupts at once.
 *     With priorities    : AIR reports the pending interrupt with the highest
 *                          number. Until the CPU writes into AIR, only
 *                          interrupts with a higher number are let through.
 */
class TriPort {

public:

    // Control register bits
    static constexpr u8 CR_MC = 0x01;       // Mode
    static constexpr u8 CR_IP = 0x02;       // Interrupt priorities

private:

    // Output registers
    u8 pra = 0;
    u8 prb = 0;
    u8 prc = 0;

    // Data direction registers (1 = output)
    u8 ddra = 0;
    u8 ddrb = 0;
    u8 ddrc = 0;

    // Interrupt latches and interrupt mask (mode 1)
    u8 latches = 0;
    u8 mask = 0;

    // Interrupts being serviced (mode 1 with priorities)
    u8 serviced = 0;

    // Control register
    u8 cr = 0;

public:

    // Values applied to the input pins
    u8 pinsA = 0xFF;
    u8 pinsB = 0xFF;
    u8 pinsC = 0xFF;

    template <class T>
    void serialize(T& worker)
    {
        worker

        << pra
        << prb
        << prc
        << ddra
        << ddrb
        << ddrc
        << latches
        << mask
        << serviced
        << cr
        << pinsA
        << pinsB
        << pinsC;
    }

    // Resets the chip
    void reset() { *this = TriPort(); }

    // Accesses a register
    u8 peek(isize reg);
    u8 spypeek(isize reg) const;
    void poke(isize reg, u8 value);

    // Checks whether the lower pins of port C are interrupt inputs
    bool interruptMode() const { return cr & CR_MC; }

    // Returns the levels at the pins of port A and port B
    u8 getPA() const { return u8((pra & ddra) | (pinsA & ~ddra)); }
    u8 getPB() const { return u8((prb & ddrb) | (pinsB & ~ddrb)); }

    // Signals a falling edge at one of the interrupt inputs (0 - 4)
    void trigger(isize nr) { if (interruptMode()) latches |= u8(1 << nr); }

    // Checks whether the chip requests an interrupt
    bool irqLine() const { return activeInterrupts() != 0; }

private:

    // Computes the value of the active interrupt register
    u8 activeInterrupts() const;
};

}
