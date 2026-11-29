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

/* The IDE controller is the on-board hard-drive interface of the A4000. It
 * occupies the $DD0000 bank. The task file registers are located at
 *
 *     $DD2020 + 4 * n  (n = 0 ... 7)
 *
 * with a device control register (alternate status register) in the $DD3000
 * area. Address bits 5 and 13 are not decoded. Register $DD3020 holds the
 * interrupt status (bit 7 = IDE interrupt). Bank addresses beyond $DD4000
 * read as zero.
 *
 * The emulation is a stub. No drives are connected. Following UAE, the
 * controller mimics an "IDE killer": The status register reads $7F and all
 * other registers read $FF. This makes Kickstart give up on the IDE bus
 * immediately instead of waiting for a drive to become ready. Writes are
 * recorded for debugging purposes, only.
 */
class IDEController final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::IDEController,
        .name           = "IDEController",
        .description    = "IDE Controller",
        .shell          = "ide"
    }};

    Options options = {

    };

    // Register numbers
    static constexpr isize IDE_DATA     = 0;
    static constexpr isize IDE_STATUS   = 7;
    static constexpr isize IDE_DEVCON   = 0x406;

    // Offset of the interrupt status register inside the $DD0000 bank
    static constexpr u32 IDE_IRQ        = 0x3020;

    // Values read from an empty IDE bus
    static constexpr u8 EMPTY_STATUS    = 0x7F;
    static constexpr u8 EMPTY_REGISTER  = 0xFF;

    // Last values written into the task file registers
    u8 regs[8] = {};

    // Last value written into the device control register
    u8 devcon = 0;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    IDEController& operator= (const IDEController& other) {

        CLONE_ARRAY(regs)
        CLONE(devcon)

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

        << regs
        << devcon;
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

    // Checks whether the IDE controller is installed (decided by the motherboard)
    bool isPresent() const;

private:

    // Translates a bank offset into a register number (-1 = none)
    static isize regNr(u32 addr);


    //
    // Accessing registers
    //

public:

    // Accesses a register (addr is an address inside the $DD0000 bank)
    u8 peek8(u32 addr) { return spypeek8(addr); }
    u16 peek16(u32 addr) { return spypeek16(addr); }
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);
};

}
