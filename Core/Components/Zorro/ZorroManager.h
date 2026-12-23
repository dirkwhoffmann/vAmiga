// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SubComponent.h"
#include "RamExpansion.h"
#include "Z3RamExpansion.h"
#include "HdController.h"
#include "CdtvDmac.h"
#include "DiagBoard.h"

namespace vamiga {

class ZorroManager final : public SubComponent {
    
    Descriptions descriptions = {{

        .type           = Class::ZorroManager,
        .name           = "ZorroManager",
        .description    = "Zorro Manager",
        .shell          = "zorro"
    }};

    Options options = {

    };

public:

    // Number of emulated Zorro slots
    static constexpr isize slotCount = 8;
    
private:
    
    /* The Extended Rom of the CDTV expects the DMA controller at $E90000. This is
     * the first address Kickstart assigns to an I/O board. Therefore, the DMA
     * controller has to be configured before all other I/O boards.
     */
    ZorroBoard *slots[slotCount + 1] = {
        
        &ramExpansion,
        &z3RamExpansion,
        &dmac,
        &hd0con.board,
        &hd1con.board,
        &hd2con.board,
        &hd3con.board,
        &diagBoard,
        nullptr
    };
    

    //
    // Initializing
    //
    
public:
    
    using SubComponent::SubComponent;
    ZorroManager& operator= (const ZorroManager& other) { return *this; }

    //
    // Methods from CoreObject
    //
    
private:
    
    void _dump(Category category, std::ostream &os) const override;

    
    //
    // Methods from CoreComponent
    //
    
private:
    
    template <class T>
    void serialize(T& worker) { } SERIALIZERS(serialize);

public:

    const Descriptions &getDescriptions() const override { return descriptions; }
    const Options &getOptions() const override { return options; }

    //
    // Accessing
    //
    
public:
    
    // Returns the board in the specified slot
    ZorroBoard *getBoard(isize i) const;
    
    // Reads a value from Zorro board space
    u8 peek8(u32 addr);
    u16 peek16(u32 addr);
    u32 peek32(u32 addr);
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;

    // Writes a value into Zorro board space
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);
    void poke32(u32 addr, u32 value);

    // Read a byte from autoconfig space
    u8 peekACF(u32 addr) const;
    u8 spypeekACF(u32 addr) const { return peekACF(addr); }
    
    // Write a byte or a word into autoconfig space
    void pokeACF(u32 addr, u8 value);
    void pokeACF16(u32 addr, u16 value);

    // Returns the active Zorro III board an address belongs to (if any)
    ZorroBoard *zorro3Device(u32 addr) const;
    
    // Asks all boards to update the memory map
    void updateMemSrcTables();
    
private:
    
    // Returns the mapped in device for a given address
    ZorroBoard *mappedInDevice(u32 addr) const;

    // Returns the board that currently answers in autoconfig space (if any)
    ZorroBoard *configuringDevice() const;
};

}
