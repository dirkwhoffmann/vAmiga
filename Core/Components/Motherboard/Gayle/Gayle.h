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

/* Gayle is the gate array of the A600 and the A1200. It provides the IDE
 * interface and the PCMCIA card slot. The CPU sees two register banks:
 *
 *     $DA0000 - $DA3FFF : IDE registers (spaced by four bytes)
 *     $DA8000           : GAYLE_CS   Card status
 *     $DA9000           : GAYLE_IRQ  Interrupt request flags
 *     $DAA000           : GAYLE_INT  Interrupt enable flags
 *     $DAB000           : GAYLE_CFG  Card configuration
 *     $DE1000           : Gayle ID
 *
 * The ID register is read bit by bit. Each read returns the next bit of the
 * ID in bit 7, starting with the MSB. A write to the $DE0000 bank restarts the
 * sequence. The A600 Gayle identifies as $D0, the A1200 Gayle as $D1. The CD32
 * has no Gayle, but its chip set answers the same way and identifies as $F1.
 *
 * The IDE registers belong to the ATA port (see AtaPort). If no drive is
 * connected, the status register reads $7F and the other IDE registers read
 * $FF, which makes Kickstart give up on the IDE bus immediately. The
 * interrupt line of the port sets the IDE bit of GAYLE_IRQ. A level 2
 * interrupt is requested while this bit is set in GAYLE_IRQ and in GAYLE_INT.
 *
 * The card slot is a stub that follows UAE. No card is inserted, hence the
 * card detect bit stays clear. The other card related bits of the interrupt
 * and configuration registers are plain storage locations. The PCMCIA memory
 * areas ($600000 - $9FFFFF, $A00000 - $A5FFFF) remain unmapped.
 */
class Gayle final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Gayle,
        .name           = "Gayle",
        .description    = "Gate Array",
        .shell          = "gayle"
    }};

    Options options = {

    };

    // Number of ID bits read so far
    u8 idCount = 0;

    // Card status (GAYLE_CS) and the stored upper bits written to it
    u8 cs = 0;
    u8 csMask = 0;

    // Interrupt request flags (GAYLE_IRQ)
    u8 irq = 0;

    // Interrupt enable flags (GAYLE_INT)
    u8 intena = 0;

    // Card configuration (GAYLE_CFG)
    u8 cfg = 0;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    Gayle& operator= (const Gayle& other) {

        CLONE(idCount)
        CLONE(cs)
        CLONE(csMask)
        CLONE(irq)
        CLONE(intena)
        CLONE(cfg)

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

        << idCount
        << cs
        << csMask
        << irq
        << intena
        << cfg;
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

    // Checks whether Gayle is installed (decided by the motherboard)
    bool isPresent() const;

    // Returns the chip ID
    u8 getId() const;

    // Returns true if Gayle requests a level 2 interrupt for the IDE port
    bool ideIrqActive() const;


    //
    // Managing interrupts
    //

public:

    // Informs Gayle about the state of the interrupt line of the ATA port
    void setIdeIrq(bool line);


    //
    // Accessing the $DA0000 bank (IDE and card slot registers)
    //

public:

    u8 peek8(u32 addr);
    u16 peek16(u32 addr);
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);


    //
    // Accessing the $DE0000 bank (ID register)
    //

public:

    u8 peekId8(u32 addr);
    u8 spypeekId8(u32 addr) const;
    void pokeId8(u32 addr, u8 value);
};

}
