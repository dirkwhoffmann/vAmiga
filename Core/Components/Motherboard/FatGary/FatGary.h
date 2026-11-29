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

namespace vamiga {

/* Fat Gary (MOS 390540) is the gate array of the A3000 that generates the
 * system control signals. The CPU sees three flag registers in the $DE0000
 * bank. Each register holds a single flag in bit 7:
 *
 *     $DE0000 : TIMEOUT   Bus timeout flag
 *     $DE0001 : TOENB     Bus timeout enable
 *     $DE0002 : COLDBOOT  Cold boot flag (set on power-up)
 *
 * The registers are mirrored every four bytes. Byte 3 of each group belongs to
 * Ramsey (see Motherboard). The unused bits read as 1.
 *
 * The emulation is a stub. Like UAE, the flags are plain storage locations
 * and bus timeouts are not emulated. Following UAE, the A4000 provides the
 * same registers.
 */
class FatGary final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::FatGary,
        .name           = "FatGary",
        .description    = "System Controller",
        .shell          = "fatgary"
    }};

    Options options = {

    };

    // Flag registers
    bool timeout = false;
    bool toenb = false;
    bool coldboot = true;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    FatGary& operator= (const FatGary& other) {

        CLONE(timeout)
        CLONE(toenb)
        CLONE(coldboot)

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

        << timeout
        << toenb
        << coldboot;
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
    void _didReset(bool hard) override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Analyzing
    //

public:

    // Checks whether Fat Gary is installed (decided by the motherboard)
    bool isPresent() const;


    //
    // Accessing registers
    //

public:

    // Accesses a register (addr is an address inside the $DE0000 bank)
    u8 peek8(u32 addr) const { return spypeek8(addr); }
    u8 spypeek8(u32 addr) const;
    void poke8(u32 addr, u8 value);
};

}
