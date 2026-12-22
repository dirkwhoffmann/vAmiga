// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "GuardList.h"

#pragma once

namespace vamiga {

class Beamtraps : public GuardList {

    class Agnus &agnus;

public:

    // Beam position at which the most recent trap fired
    i16 hitV = 0;
    i16 hitH = 0;

    Beamtraps(Agnus& ref);
    virtual ~Beamtraps() { }

    void setNeedsCheck(bool value) override;

    void serviceEvent();

    /* Schedules the event for the next trap. A trap at the current beam
     * position fires right away, unless the position has to be passed first.
     */
    void scheduleNextEvent(bool passed = false);
};

}
