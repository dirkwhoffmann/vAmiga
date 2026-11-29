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
        os << tab("Drives");
        os << "None" << std::endl;
        os << tab("Status");
        os << hex(EMPTY_STATUS) << std::endl;
        os << std::endl;
        os << tab("Error / Feature");
        os << hex(regs[1]) << std::endl;
        os << tab("Sector count");
        os << hex(regs[2]) << std::endl;
        os << tab("Sector number");
        os << hex(regs[3]) << std::endl;
        os << tab("Cylinder low");
        os << hex(regs[4]) << std::endl;
        os << tab("Cylinder high");
        os << hex(regs[5]) << std::endl;
        os << tab("Drive / Head");
        os << hex(regs[6]) << std::endl;
        os << tab("Command");
        os << hex(regs[7]) << std::endl;
        os << tab("Device control");
        os << hex(devcon) << std::endl;
    }
}

bool
IDEController::isPresent() const
{
    return amiga.getConfig().motherboard == Motherboard::A4000;
}

isize
IDEController::regNr(u32 addr)
{
    addr &= 0xFFFF;

    if (addr >= 0x4000) return -1;
    if (addr == IDE_IRQ || addr == IDE_IRQ + 1) return -1;

    return isize((addr & ~0x2020) >> 2);
}

u8
IDEController::spypeek8(u32 addr) const
{
    addr &= 0xFFFF;

    // Interrupt status register (no drive, no interrupt)
    if (addr == IDE_IRQ || addr == IDE_IRQ + 1) return 0;

    // Unused area
    if (addr >= 0x4000) return 0;

    // The empty bus
    return regNr(addr) == IDE_STATUS ? EMPTY_STATUS : EMPTY_REGISTER;
}

u16
IDEController::spypeek16(u32 addr) const
{
    // The data register is 16 bit wide
    if (regNr(addr) == IDE_DATA) return 0xFFFF;

    return HI_LO(spypeek8(addr), spypeek8(addr + 1));
}

void
IDEController::poke8(u32 addr, u8 value)
{
    logmsg(LOG_IDE, "poke8(%x, %02x)\n", addr, value);

    auto nr = regNr(addr);

    if (nr >= 1 && nr <= 7) regs[nr] = value;
    if (nr == IDE_DEVCON) devcon = value;
}

void
IDEController::poke16(u32 addr, u16 value)
{
    logmsg(LOG_IDE, "poke16(%x, %04x)\n", addr, value);

    // The data register is 16 bit wide
    if (regNr(addr) == IDE_DATA) return;

    poke8(addr, HI_BYTE(value));
    poke8(addr + 1, LO_BYTE(value));
}

}
