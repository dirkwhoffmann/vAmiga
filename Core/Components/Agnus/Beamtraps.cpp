// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Beamtraps.h"
#include "Amiga.h"
#include <climits>

namespace vamiga {

Beamtraps::Beamtraps(Agnus& ref) : GuardList(ref.amiga, GuardType::BEAMTRAP), agnus(ref)
{

}

void
Beamtraps::setNeedsCheck(bool value)
{
    // printf("Beamtraps::setNeedsCheck(%d)\n", value);
    scheduleNextEvent();
}

void
Beamtraps::serviceEvent()
{
    // printf("Beamtraps::serviceEvent()\n");
    /* The event alone doesn't pause the emulator. The run-ahead instance
     * inherits it from the main instance, but has no traps of its own.
     */
    if (eval(HI_W_LO_W(agnus.pos.v, agnus.pos.h))) {

        hitV = i16(agnus.pos.v);
        hitH = i16(agnus.pos.h);
        agnus.amiga.setFlag(RL::BEAMTRAP_REACHED);
    }

    // Don't schedule the trap that has just fired for this position again
    scheduleNextEvent(true);
}

void 
Beamtraps::scheduleNextEvent(bool passed)
{
    agnus.cancel<SLOT_BTR>();

    for (isize i = 0, next = INT_MAX; i < elements(); i++) {
        
        const auto guard = guardNr(i);
        
        if (guard && guard->enabled) {
            
            auto v = HI_WORD(guard->addr);
            auto h = LO_WORD(guard->addr);
            auto d = passed ? (agnus.pos + 1).diff(v, h) : agnus.pos.diff(v, h);
            if (passed && d >= 0) d++;
            
            // printf("Beamtrap (%d,%d) diff: %lld\n", v, h, d);
            if (d >= 0 && d < next) {
                
                next = d;
                agnus.scheduleRel<SLOT_BTR>(DMA_CYCLES(d), BTR_TRIGGER);
            }
        }
    }
}

}
