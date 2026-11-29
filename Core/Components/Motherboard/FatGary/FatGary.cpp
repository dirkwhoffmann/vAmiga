// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "FatGary.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

void
FatGary::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("TIMEOUT");
        os << bol(timeout) << std::endl;
        os << tab("TOENB");
        os << bol(toenb) << std::endl;
        os << tab("COLDBOOT");
        os << bol(coldboot) << std::endl;
    }
}

void
FatGary::_didReset(bool hard)
{
    // The cold boot flag is set on power-up
    if (hard) coldboot = true;
}

bool
FatGary::isPresent() const
{
    return motherboard.hasFatGary();
}

u8
FatGary::spypeek8(u32 addr) const
{
    bool flag = false;

    switch (addr & 3) {

        case 0: flag = timeout; break;
        case 1: flag = toenb; break;
        case 2: flag = coldboot; break;

        default:
            break;
    }

    return (flag ? 0x80 : 0x00) | 0x7F;
}

void
FatGary::poke8(u32 addr, u8 value)
{
    logmsg(LOG_GRY, "poke8(%x, %02x)\n", addr, value);

    switch (addr & 3) {

        case 0: timeout = value & 0x80; break;
        case 1: toenb = value & 0x80; break;
        case 2: coldboot = value & 0x80; break;

        default:
            break;
    }
}

}
