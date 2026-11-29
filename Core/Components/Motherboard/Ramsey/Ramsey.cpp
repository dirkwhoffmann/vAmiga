// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Ramsey.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

void
Ramsey::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("Revision");
        os << RamseyRevisionEnum::help(getRevision());
        os << " (" << hex(revisionId()) << ")" << std::endl;
        os << tab("Control");
        os << hex(control) << std::endl;
        os << tab("Page mode");
        os << bol(control & 0x01) << std::endl;
        os << tab("Burst mode");
        os << bol(control & 0x02) << std::endl;
        os << tab("Wrap");
        os << bol(control & 0x04) << std::endl;
        os << tab("DRAM size");
        os << ((control & 0x08) ? "1M x 4" : "256K x 4") << std::endl;
        os << tab("Skip mode");
        os << bol(control & 0x10) << std::endl;
        os << tab("Refresh rate");
        os << dec((control >> 5) & 0b11) << std::endl;
        os << tab("Test mode");
        os << bol(control & 0x80) << std::endl;
    }
}

bool
Ramsey::isPresent() const
{
    return motherboard.hasRamsey();
}

RamseyRevision
Ramsey::getRevision() const
{
    return motherboard.ramseyRevision();
}

u8
Ramsey::revisionId() const
{
    switch (getRevision()) {

        case RamseyRevision::REV04:  return 0x0D;
        case RamseyRevision::REV07:  return 0x0F;
    }
    return 0x00;
}

u8
Ramsey::spypeek8(u32 addr) const
{
    // The registers are mirrored throughout the bank (Motherboard selects byte 3)
    switch ((addr >> 6) & 3) {

        case 0: return control;
        case 1: return revisionId();

        default:
            return 0xFF;
    }
}

void
Ramsey::poke8(u32 addr, u8 value)
{
    logmsg(LOG_RMY, "poke8(%x, %02x)\n", addr, value);

    // The registers are mirrored throughout the bank (Motherboard selects byte 3)
    if (((addr >> 6) & 3) == 0) control = value;
}

}
