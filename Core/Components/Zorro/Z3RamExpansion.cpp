// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Z3RamExpansion.h"
#include "Memory.h"

namespace vamiga {

void
Z3RamExpansion::_dump(Category category, std::ostream &os) const
{
    ZorroBoard::_dump(category, os);
}

void
Z3RamExpansion::_didReset(bool hard)
{
    if (hard) {

        // Enter autoconfig state, if Zorro III RAM should be emulated
        state = mem.z3RamSize() ? BoardState::AUTOCONF : BoardState::SHUTUP;
    }
}

bool
Z3RamExpansion::pluggedIn() const
{
    return mem.z3RamSize() != 0;
}

isize
Z3RamExpansion::pages() const
{
    return mem.z3RamSize() / KB(64);
}

bool
Z3RamExpansion::mappedInRam(u32 addr) const
{
    return state == BoardState::ACTIVE && addr - baseAddr < u32(mem.z3RamSize());
}

}
