// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "TriPort.h"
#include <bit>

namespace vamiga {

u8
TriPort::activeInterrupts() const
{
    if (!interruptMode()) return 0;

    u8 pending = latches & mask;
    if (!(cr & CR_IP)) return pending;

    // Only report the interrupt with the highest priority
    u8 highest = std::bit_floor(pending);
    return highest > serviced ? highest : 0;
}

u8
TriPort::peek(isize reg)
{
    u8 result = spypeek(reg);

    if (reg == 7) {

        // Acknowledge the reported interrupts
        latches &= ~result;
        if (cr & CR_IP) serviced |= result;
    }
    return result;
}

u8
TriPort::spypeek(isize reg) const
{
    switch (reg) {

        case 0:  return getPA();
        case 1:  return getPB();
        case 2:

            if (interruptMode()) return u8(0xC0 | (irqLine() ? 0x20 : 0) | latches);
            return u8((prc & ddrc) | (pinsC & ~ddrc));

        case 3:  return ddra;
        case 4:  return ddrb;
        case 5:  return interruptMode() ? mask : ddrc;
        case 6:  return cr;
        case 7:  return activeInterrupts();

        default:
            fatalError;
    }
}

void
TriPort::poke(isize reg, u8 value)
{
    switch (reg) {

        case 0: pra = value; break;
        case 1: prb = value; break;
        case 2: if (interruptMode()) latches &= value; else prc = value; break;
        case 3: ddra = value; break;
        case 4: ddrb = value; break;
        case 5: if (interruptMode()) mask = value & 0x1F; else ddrc = value; break;
        case 6: cr = value; break;

        case 7: // Finish the most recent interrupt

            serviced &= ~std::bit_floor(serviced);
            break;

        default:
            fatalError;
    }
}

}
