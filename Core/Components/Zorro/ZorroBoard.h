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
#include "utl/hints.h"
#include "ZorroBoardTypes.h"

namespace vamiga {

class ZorroBoard : public SubComponent {
    
protected:
    
    Descriptions descriptions = {{

        .type           = Class::ZorroBoard,
        .name           = "ZorroBoard",
        .description    = "Zorro Board",
        .shell          = ""
    }};

    Options options = {

    };

    friend class ZorroManager;
    
protected:
    
    // Base address of this device (assigned by Kickstart after configuring)
    u32 baseAddr = 0;
    
    // Current state
    BoardState state = BoardState::AUTOCONF;
    
    
    //
    // Constructing
    //
    
public:
    
    using SubComponent::SubComponent;

    
    //
    // Methods from CoreObject
    //
    
protected:

    void _dump(Category category, std::ostream &os) const override;

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

    
    //
    // Querying
    //
    
public:
    
    // Checks whether the board is plugged in
    virtual bool pluggedIn() const = 0;
    
    // Returns product information
    virtual isize pages() const = 0;
    virtual u8 type() const = 0;
    virtual u8 product() const = 0;
    virtual u8 flags() const = 0;
    virtual u16 manufacturer() const = 0;
    virtual u32 serialNumber() const = 0;
    virtual u16 initDiagVec() const = 0;
    virtual string vendorName() const = 0;
    virtual string productName() const = 0;
    virtual string revisionName() const = 0;

    // Checks whether this is a Zorro III board (derived from the type field)
    bool zorro3() const { return (type() & 0xC0) == ERT_ZORROIII; }

    // Checks whether the system provides the bus this board requires
    bool supported() const;

    // Checks whether the CPU may cache the board's address space (CIIN)
    virtual bool cacheable() const { return false; }
    
    
    //
    // Configuring (AutoConfig)
    //
    
protected:

    u8 peekACF8(u32 addr) const;
    u8 spypeekACF8(u32 addr) const { return peekACF8(addr); }

private:

    void pokeACF8(u32 addr, u8 value);
    void pokeACF16(u32 addr, u16 value);

    // Reads a single byte from configuration space
    u8 getDescriptorByte(isize offset) const;

    // Checks whether the size is encoded with the extended Zorro III codes
    bool extendedSize() const;

    // Assigns the base address of a Zorro III board and activates it
    void assignZorro3Base(u32 addr);

    
    //
    // Accessing
    //
    
private:
    
    virtual u8 peek8(u32 addr) { fatalError; }
    virtual u16 peek16(u32 addr) { fatalError; }
    virtual u8 spypeek8(u32 addr) const { fatalError; }
    virtual u16 spypeek16(u32 addr) const { fatalError; }
    virtual void poke8(u32 addr, u8 value) { fatalError; }
    virtual void poke16(u32 addr, u16 value) { fatalError; }

    // Zorro III boards have a 32 bit port (the default splits the access)
    virtual u32 peek32(u32 addr) { u32 hi = peek16(addr); u32 lo = peek16(addr + 2); return hi << 16 | lo; }
    virtual void poke32(u32 addr, u32 value) { poke16(addr, HI_WORD(value)); poke16(addr + 2, LO_WORD(value)); }


    //
    // Querying the memory map
    //
    
public:
    
    // Returns the base address
    u32 getBaseAddr() const { return baseAddr; }
    
    // Returns the first or the last page this device is mapped to
    isize firstPage() const { return baseAddr / 0x10000; }
    isize lastPage() const { return firstPage() + pages() - 1; }
    
    // Checks if the specified address belongs to this device
    bool mappedIn(u32 addr) const;
    
    
    //
    // Changing state
    //
    
private:
    
    // Called when autoconfig is complete
    virtual void activate();
    
    // Called when the board is supposed to shut up by software
    virtual void shutup();
    
    // Updates the current memory map
    virtual void updateMemSrcTables() { };
};

}
