// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "ZorroManager.h"
#include "Amiga.h"
#include "Memory.h"
#include "utl/io.h"

namespace vamiga {

void
ZorroManager::_dump(Category category, std::ostream &os) const
{
    using namespace utl;
    
    if (category == Category::Slots) {
        
        for (isize i = 0; i < slotCount; i++) {
            
            os << tab("Slot " + std::to_string(i));
            
            if (auto board = getBoard(i); board != nullptr) {
                os << slots[i]->productName() << std::endl;
            } else {
                os << "Empty"<< std::endl;
            }
        }
    }
}

ZorroBoard *
ZorroManager::getBoard(isize i) const
{
    // Return nullptr if there is no device
    if (usize(i) >= slotCount || !slots[i]) return nullptr;
    
    // Only return the device if it is plugged in and the bus is present
    return slots[i]->pluggedIn() && slots[i]->supported() ? slots[i] : nullptr;
}

u8
ZorroManager::peek8(u32 addr)
{
    return mappedInDevice(addr)->peek8(addr);
}

u16
ZorroManager::peek16(u32 addr)
{
    return mappedInDevice(addr)->peek16(addr);
}

u32
ZorroManager::peek32(u32 addr)
{
    return mappedInDevice(addr)->peek32(addr);
}

u8
ZorroManager::spypeek8(u32 addr) const
{
    return mappedInDevice(addr)->spypeek8(addr);
}

u16
ZorroManager::spypeek16(u32 addr) const
{
    return mappedInDevice(addr)->spypeek16(addr);
}

void
ZorroManager::poke8(u32 addr, u8 value)
{
    return mappedInDevice(addr)->poke8(addr, value);
}

void
ZorroManager::poke16(u32 addr, u16 value)
{
    return mappedInDevice(addr)->poke16(addr, value);
}

void
ZorroManager::poke32(u32 addr, u32 value)
{
    return mappedInDevice(addr)->poke32(addr, value);
}

/* Autoconfig
 *
 * The boards form a chain. The first board that has not been configured yet
 * answers in autoconfig space. Zorro II and Zorro III boards share the chain
 * and both answer at $E80000. The Zorro III specification provides a separate
 * configuration space at $FF000000, but Kickstart doesn't use it (as observed
 * by UAE). A Zorro III board only takes part if the motherboard provides a
 * Zorro III bus and the CPU has a 32 bit address bus (see ZorroBoard::supported).
 */

ZorroBoard *
ZorroManager::configuringDevice() const
{
    for (isize i = 0; slots[i]; i++) {

        if (slots[i]->state == BoardState::AUTOCONF && slots[i]->supported()) {

            return slots[i];
        }
    }
    return nullptr;
}

u8
ZorroManager::peekACF(u32 addr) const
{
    auto board = configuringDevice();
    return board ? board->peekACF8(addr) : 0xFF;
}

void
ZorroManager::pokeACF(u32 addr, u8 value)
{
    if (auto board = configuringDevice()) board->pokeACF8(addr, value);
}

void
ZorroManager::pokeACF16(u32 addr, u16 value)
{
    // Zorro III boards receive their base address as a word
    if (auto board = configuringDevice(); board && board->zorro3()) {

        board->pokeACF16(addr, value);
        return;
    }

    // Zorro II boards see two byte writes
    pokeACF(addr, HI_BYTE(value));
    pokeACF(addr + 1, LO_BYTE(value));
}

ZorroBoard *
ZorroManager::zorro3Device(u32 addr) const
{
    for (isize i = 0; slots[i]; i++) {

        auto board = slots[i];

        if (board->zorro3() && board->state == BoardState::ACTIVE && board->mappedIn(addr)) {

            return board;
        }
    }
    return nullptr;
}

void
ZorroManager::updateMemSrcTables()
{
    for (isize i = 0; slots[i]; i++) {
        
        slots[i]->updateMemSrcTables();
    }
}

ZorroBoard *
ZorroManager::mappedInDevice(u32 addr) const
{
    for (isize i = 0; slots[i]; i++) {
        if (slots[i]->mappedIn(addr)) return slots[i];
    }
    fatalError;
}

}
