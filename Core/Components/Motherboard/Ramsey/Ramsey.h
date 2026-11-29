// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "RamseyTypes.h"
#include "SubComponent.h"

namespace vamiga {

/* Ramsey is the DRAM controller of the A3000 and the A4000. It manages the
 * motherboard RAM which is located at the top of the 16 MB window
 * $07000000 - $07FFFFFF. The CPU accesses its registers in the $DE0000 bank:
 *
 *     $DE0003 : Control register
 *     $DE0043 : Revision register
 *
 * Like UAE, the registers are mirrored: Byte 3 of each group of four selects
 * the control register if address bits 6 and 7 are 00, and the revision
 * register if they are 01. All other locations read as $FF. Bytes 0 to 2
 * belong to Fat Gary (see Motherboard).
 *
 * Bits of the control register:
 *
 *     0 : Page mode enable
 *     1 : Burst mode enable
 *     2 : Wrap (burst wrap-around)
 *     3 : DRAM size (0 = 256K x 4, 1 = 1M x 4)
 *     4 : Skip (static column) mode
 *   5-6 : Refresh rate
 *     7 : Test mode
 *
 * The control bits only affect timing which is not emulated. The register is
 * emulated as a plain storage location.
 */
class Ramsey final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Ramsey,
        .name           = "Ramsey",
        .description    = "Memory Controller",
        .shell          = "ramsey"
    }};

    Options options = {

    };

    // The control register
    u8 control = 0;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    Ramsey& operator= (const Ramsey& other) {

        CLONE(control)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        worker

        << control;
    }

    void operator << (SerResetter &worker) override { serialize(worker); }
    void operator << (SerChecker &worker) override { serialize(worker); }
    void operator << (SerCounter &worker) override { serialize(worker); }
    void operator << (SerReader &worker) override { serialize(worker); }
    void operator << (SerWriter &worker) override { serialize(worker); }


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Analyzing
    //

public:

    // Checks whether Ramsey is installed (decided by the motherboard)
    bool isPresent() const;

    // Returns the chip revision (decided by the motherboard)
    RamseyRevision getRevision() const;

    // Returns the value of the revision register
    u8 revisionId() const;


    //
    // Accessing registers
    //

public:

    // Reads a register (addr is an address inside the $DE0000 bank)
    u8 peek8(u32 addr) const { return spypeek8(addr); }
    u8 spypeek8(u32 addr) const;

    // Writes a register (addr is an address inside the $DE0000 bank)
    void poke8(u32 addr, u8 value);
};

}
