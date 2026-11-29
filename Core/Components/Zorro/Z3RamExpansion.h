// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "ZorroBoard.h"

namespace vamiga {

/* A Zorro III RAM expansion
 *
 * The board provides the Zorro III RAM of the Memory component (MEM_Z3_RAM).
 * It requires a motherboard with a Zorro III bus. Kickstart maps it into the
 * Zorro III address space, usually at $40000000. The RAM has a 32 bit port
 * and is cacheable. Like the Fast RAM of the Zorro II RAM expansion, it is
 * accessed by the Memory component directly.
 */
class Z3RamExpansion : public ZorroBoard {

    //
    // Constructing
    //
    
public:
    
    using ZorroBoard::ZorroBoard;
    
    Z3RamExpansion& operator= (const Z3RamExpansion& other) {

        CLONE(baseAddr)
        CLONE(state)

        return *this;
    }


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
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        worker

        << baseAddr
        << state;

    } SERIALIZERS(serialize);

    void _didReset(bool hard) override;
    
public:

    const Descriptions &getDescriptions() const override { return descriptions; }


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Methods from ZorroBoard
    //

    virtual bool pluggedIn() const override;
    virtual isize pages() const override;
    virtual u8 type() const override             { return ERT_ZORROIII | ERTF_MEMLIST; }
    virtual u8 product() const override          { return 0x68; }
    virtual u8 flags() const override            { return ERFF_MEMSPACE; }
    virtual u16 manufacturer() const override    { return 0x07B9; }
    virtual u32 serialNumber() const override    { return 31415; }
    virtual u16 initDiagVec() const override     { return 0x0; }
    virtual string vendorName() const override   { return "VAMIGA"; }
    virtual string productName() const override  { return "Zorro III RAM Expansion board"; }
    virtual string revisionName() const override { return "1.0"; }
    virtual bool cacheable() const override      { return true; }


    //
    // Querying the memory map
    //

public:

    // Checks whether an address belongs to the configured RAM
    bool mappedInRam(u32 addr) const;
};

}
