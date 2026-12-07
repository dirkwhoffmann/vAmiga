// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "IDEController.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

void
IDEController::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("Present");
        os << bol(isPresent()) << std::endl;
        os << tab("Interrupt status");
        os << hex(spypeek8(IDE_IRQ)) << std::endl;
        os << std::endl;

        motherboard.ata.dump(category, os);
    }
}

bool
IDEController::isPresent() const
{
    return motherboard.hasIde();
}

isize
IDEController::regNr(u32 addr)
{
    addr &= 0xFFFF;

    if (addr == IDE_IRQ || addr == IDE_IRQ + 1) return -1;

    return AtaPort::regNr(addr);
}

u8
IDEController::peek8(u32 addr)
{
    auto nr = regNr(addr);
    return nr >= 0 ? motherboard.ata.peek8(nr) : spypeek8(addr);
}

u16
IDEController::peek16(u32 addr)
{
    auto nr = regNr(addr);
    return nr >= 0 ? motherboard.ata.peek16(nr) : spypeek16(addr);
}

u8
IDEController::spypeek8(u32 addr) const
{
    addr &= 0xFFFF;

    // Interrupt status register
    if (addr == IDE_IRQ) return motherboard.ata.irqLine() ? 0x80 : 0x00;

    // Registers of the ATA port
    if (auto nr = regNr(addr); nr >= 0) return motherboard.ata.spypeek8(nr);

    // Unused area
    return 0;
}

u16
IDEController::spypeek16(u32 addr) const
{
    if (auto nr = regNr(addr); nr >= 0) return motherboard.ata.spypeek16(nr);

    return HI_LO(spypeek8(addr), spypeek8(addr + 1));
}

void
IDEController::poke8(u32 addr, u8 value)
{
    logmsg(LOG_IDE, "poke8(%x, %02x)\n", addr, value);

    if (auto nr = regNr(addr); nr >= 0) motherboard.ata.poke8(nr, value);
}

void
IDEController::poke16(u32 addr, u16 value)
{
    logmsg(LOG_IDE, "poke16(%x, %04x)\n", addr, value);

    if (auto nr = regNr(addr); nr >= 0) motherboard.ata.poke16(nr, value);
}

}
