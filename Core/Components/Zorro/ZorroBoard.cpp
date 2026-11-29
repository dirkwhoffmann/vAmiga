// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "ZorroBoard.h"
#include "Memory.h"
#include "Motherboard.h"
#include "CPU.h"
#include "utl/io.h"

namespace vamiga {

void
ZorroBoard::_dump(Category category, std::ostream &os) const
{
    using namespace utl;
    
    if (category == Category::Properties) {
        
        os << tab("Product");
        os << productName() << std::endl;
        os << tab("Vendor");
        os << vendorName() << std::endl;
        os << tab("Revision");
        os << revisionName() << std::endl;
        os << tab("Product code");
        os << hex(product()) << std::endl;
        os << tab("Manufacturer code");
        os << hex(manufacturer()) << std::endl;
        os << tab("Serial number");
        os << hex(serialNumber()) << std::endl;
        os << tab("Type");
        os << hex(type()) << std::endl;
        os << tab("Flags");
        os << hex(flags())<< std::endl;
    }
    
    if (category == Category::State) {
        
        auto first = u8(firstPage());
        auto last = u8(lastPage());
        
        os << tab("State");
        os << BoardStateEnum::key(state) << std::endl;
        
        os << tab("Mapped at");
        if (zorro3()) {
            os << hex(baseAddr) << " - " << hex(u32(baseAddr + pages() * KB(64) - 1)) << std::endl;
        } else if (first == last) {
            os << hex(first) << std::endl;
        } else {
            os << hex(first) << " - " << hex(last) << std::endl;
        }
    }
}

u8
ZorroBoard::getDescriptorByte(isize offset) const
{
    assert((usize)offset <= 15);

    auto sizeBits = [&]() {
        
        // Zorro III boards above 8 MB use the extended size codes (16 MB << code)
        if (extendedSize()) {

            switch (pages()) {

                case 0x0100: return (u8)0b000;
                case 0x0200: return (u8)0b001;
                case 0x0400: return (u8)0b010;
                case 0x0800: return (u8)0b011;
                case 0x1000: return (u8)0b100;
                case 0x2000: return (u8)0b101;
                case 0x4000: return (u8)0b110;

                default:
                    fatalError;
            }
        }

        switch (pages()) {
                
            case 0x01: return (u8)0b001;
            case 0x02: return (u8)0b010;
            case 0x04: return (u8)0b011;
            case 0x08: return (u8)0b100;
            case 0x10: return (u8)0b101;
            case 0x20: return (u8)0b110;
            case 0x40: return (u8)0b111;
            case 0x80: return (u8)0b000;
                
            default:
                fatalError;
        }
    };
    
    switch (offset) {
            
        case 0x0: return type() | sizeBits();
        case 0x1: return product();
        case 0x2: return flags() | (zorro3() ? ERFF_ZORRO_III : 0) | (extendedSize() ? ERFF_EXTENDED : 0);
        case 0x3: return 0;
        case 0x4: return BYTE1(manufacturer());
        case 0x5: return BYTE0(manufacturer());
        case 0x6: return BYTE3(serialNumber());
        case 0x7: return BYTE2(serialNumber());
        case 0x8: return BYTE1(serialNumber());
        case 0x9: return BYTE0(serialNumber());
        case 0xA: return BYTE1(initDiagVec());
        case 0xB: return BYTE0(initDiagVec());

        default:
            return 0;
    }
}

u8
ZorroBoard::peekACF8(u32 addr) const
{
    u8 result = 0xFF;
    u8 offset = addr & 0xFF;

    if (IS_EVEN(offset) && offset < 0x40) {

        result = getDescriptorByte(offset >> 2);

        result = (offset & 2) ? LO_NIBBLE(result) : HI_NIBBLE(result);
        result = (offset < 4) ? (u8)(result << 4) : (u8)~(result << 4);

    } else if (offset == 0x40 || offset == 0x42) {
        
        // Interrupt pending register
        result = 0x00;
    }
    
    logmsg(LOG_ACF, "peekACF8(%06x) = %02x\n", offset, result);
    return result;
}

bool
ZorroBoard::supported() const
{
    // Zorro II boards work everywhere
    if (!zorro3()) return true;

    // Zorro III boards need a Zorro III bus and a CPU with a 32 bit address bus
    return motherboard.hasZorro3() && cpu.getAddrMask() == 0xFFFFFFFF;
}

bool
ZorroBoard::extendedSize() const
{
    return zorro3() && pages() > 0x80;
}

void
ZorroBoard::assignZorro3Base(u32 addr)
{
    baseAddr = addr;

    // Activate the board
    state = BoardState::ACTIVE;

    // Update the memory map
    mem.updateMemSrcTables();

    logmsg(LOG_ACF, "Device mapped to $%08x\n", baseAddr);
}

void
ZorroBoard::pokeACF8(u32 addr, u8 value)
{
    logmsg(LOG_ACF, "pokeACF8(%06x,%02x)\n", addr, value);

    /* Zorro III boards are configured in Zorro II space, too. They receive
     * A31 - A16 of their base address at $44. A byte write provides A31 - A24.
     */
    if (zorro3()) {

        if ((addr & 0xFFFF) == 0x44) assignZorro3Base(u32(value) << 24);
        return;
    }
    
    switch (addr & 0xFFFF) {

        case 0x48: // Base address (A23 - A20, 0x--X-0000)
            
            baseAddr |= (value & 0xF0) << 16;

            // Activate the board
            state = BoardState::ACTIVE;
            
            // Update the memory map
            mem.updateMemSrcTables();

            logmsg(LOG_ACF, "Device mapped to $%06x\n", baseAddr);
            return;
            
        case 0x4A: // ec_BaseAddress (A19 - A16, 0x---X0000)
            
            baseAddr |= (value & 0xF0) << 12;
            return;
    }
}

void
ZorroBoard::pokeACF16(u32 addr, u16 value)
{
    logmsg(LOG_ACF, "pokeACF16(%06x,%04x)\n", addr, value);

    // Kickstart writes the base address of a Zorro III board as a word
    if (zorro3() && (addr & 0xFFFF) == 0x44) {

        assignZorro3Base(u32(value) << 16);
        return;
    }

    pokeACF8(addr, HI_BYTE(value));
    if (state == BoardState::AUTOCONF) pokeACF8(addr + 1, LO_BYTE(value));
}

bool
ZorroBoard::mappedIn(u32 addr) const
{
    isize page = addr / 0x10000;
    
    return page >= firstPage() && page <= lastPage();
}

void
ZorroBoard::activate()
{
    state = BoardState::ACTIVE;
}

void
ZorroBoard::shutup()
{
    state = BoardState::SHUTUP;
}

}
