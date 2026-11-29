// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Gayle.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

// Register offsets inside the $DA0000 bank
static constexpr u32 GAYLE_IDE_END  = 0x4000;
static constexpr u32 GAYLE_CS       = 0x8000;
static constexpr u32 GAYLE_IRQ      = 0x9000;
static constexpr u32 GAYLE_INT      = 0xA000;
static constexpr u32 GAYLE_CFG      = 0xB000;

// Bits of GAYLE_IRQ that are set (not cleared) by writing a 1
static constexpr u8 GAYLE_IRQ_RESET = 0x02;
static constexpr u8 GAYLE_IRQ_BERR  = 0x01;

// IDE status register
static constexpr isize IDE_STATUS   = 7;

void
Gayle::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("ID");
        os << hex(getId()) << std::endl;
        os << tab("ID bits read");
        os << dec(idCount) << std::endl;
        os << tab("GAYLE_CS");
        os << hex(u8(csMask | cs)) << std::endl;
        os << tab("GAYLE_IRQ");
        os << hex(irq) << std::endl;
        os << tab("GAYLE_INT");
        os << hex(intena) << std::endl;
        os << tab("GAYLE_CFG");
        os << hex(u8(cfg & 0x0F)) << std::endl;
    }
}

void
Gayle::_didReset(bool hard)
{
    // Like UAE, a reset clears the interrupt registers
    irq = 0;
    intena = 0;
}

bool
Gayle::isPresent() const
{
    return motherboard.hasGayle();
}

u8
Gayle::getId() const
{
    return motherboard.getModel() == MotherboardModel::A1200 ? 0xD1 : 0xD0;
}

u8
Gayle::spypeek8(u32 addr) const
{
    auto offset = addr & 0xFFFF;

    // IDE registers (no drive connected)
    if (offset < GAYLE_IDE_END) {

        auto reg = ((offset & ~0x2020) >> 2) & 7;
        return reg == IDE_STATUS ? 0x7F : 0xFF;
    }

    switch (offset) {

        case GAYLE_CS:  return csMask | cs;
        case GAYLE_IRQ: return irq;
        case GAYLE_INT: return intena;
        case GAYLE_CFG: return cfg & 0x0F;

        default:
            return 0;
    }
}

u16
Gayle::spypeek16(u32 addr) const
{
    return HI_LO(spypeek8(addr), spypeek8(addr + 1));
}

void
Gayle::poke8(u32 addr, u8 value)
{
    logmsg(LOG_GAY, "poke8(%x, %02x)\n", addr, value);

    switch (addr & 0xFFFF) {

        case GAYLE_CS:

            cs = value & 0x03;
            csMask = value & ~0x03;
            break;

        case GAYLE_IRQ:

            // Writing a 0 clears a flag, except for RESET and BERR which are set by a 1
            irq = (irq & value) | (value & (GAYLE_IRQ_RESET | GAYLE_IRQ_BERR));
            break;

        case GAYLE_INT:

            intena = value;
            break;

        case GAYLE_CFG:

            cfg = value;
            break;

        default:

            // IDE registers (no drive connected) and unused addresses
            break;
    }
}

void
Gayle::poke16(u32 addr, u16 value)
{
    poke8(addr, HI_BYTE(value));
    poke8(addr + 1, LO_BYTE(value));
}

u8
Gayle::peekId8(u32 addr)
{
    auto result = spypeekId8(addr);

    // Each read of the ID register advances to the next bit
    if ((addr & 0xFFFF) == 0x1000 && idCount < 0xFF) idCount++;

    return result;
}

u8
Gayle::spypeekId8(u32 addr) const
{
    if ((addr & 0xFFFF) != 0x1000) return 0;

    // Return the next ID bit in bit 7 (all bits beyond the eighth read as 0)
    return idCount < 8 && (getId() << idCount) & 0x80 ? 0x80 : 0x00;
}

void
Gayle::pokeId8(u32 addr, u8 value)
{
    logmsg(LOG_GAY, "pokeId8(%x, %02x)\n", addr, value);

    // Any write restarts the ID sequence
    idCount = 0;
}

}
