// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MotherboardTypes.h"
#include "SubComponent.h"
#include "FatGary.h"
#include "Gayle.h"
#include "Ramsey.h"
#include "SuperDMAC.h"
#include "IDEController.h"
#include "AtaPort.h"

namespace vamiga {

/* The motherboard owns the chips that are specific to a certain Amiga model.
 * The selected model decides which of these chips are present and which
 * revision they have:
 *
 *     Model   Fat Gary   Ramsey      SuperDMAC   IDE controller   Gayle   Zorro III
 *     ----------------------------------------------------------------------------
 *     A600    -          -           -           -                $D0     -
 *     A1200   -          -           -           -                $D1     -
 *     A3000   yes        Ramsey-04   SDMAC-04    -                -       yes
 *     A4000   yes (1)    Ramsey-07   -           yes              -       yes
 *
 *     (1) Following UAE, the A4000 provides the registers of Fat Gary.
 *
 * All other models carry none of these chips. Furthermore, the model decides
 * about model specific details of the memory map and the width of the data
 * bus.
 *
 * On the A600 and the A1200, the $DE0000 bank belongs to Gayle (ID register).
 * Fat Gary and Ramsey share the $DE0000 bank. The motherboard decodes the bank
 * like UAE: The registers are mirrored every four bytes. Bytes 0 to 2 belong
 * to Fat Gary, byte 3 belongs to Ramsey. Writes beyond $DE8000 are ignored.
 */
class Motherboard final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Motherboard,
        .name           = "Motherboard",
        .description    = "Motherboard",
        .shell          = "motherboard"
    }};

    Options options = {

        Opt::MOBO_MODEL
    };

    // The current configuration
    MotherboardConfig config = {};

public:

    // Model specific chips
    FatGary fatGary = FatGary(amiga);
    Gayle gayle = Gayle(amiga);
    Ramsey ramsey = Ramsey(amiga);
    SuperDMAC sdmac = SuperDMAC(amiga);
    IDEController ide = IDEController(amiga);

    // The IDE channel (A600, A1200, A4000)
    AtaPort ata = AtaPort(amiga);


    //
    // Methods
    //

public:

    Motherboard(Amiga& ref);

    Motherboard& operator= (const Motherboard& other) {

        CLONE(fatGary)
        CLONE(gayle)
        CLONE(ramsey)
        CLONE(sdmac)
        CLONE(ide)
        CLONE(ata)
        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << config.model;

    } SERIALIZERS(serialize);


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

    const MotherboardConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt option, i64 value) override;
    void setOption(Opt option, i64 value) override;


    //
    // Analyzing
    //

public:

    // Returns the motherboard model
    MotherboardModel getModel() const { return config.model; }

    // Checks which model specific chips and buses are present
    bool hasFatGary() const;
    bool hasRamsey() const;
    bool hasSdmac() const;
    bool hasIde() const;
    bool hasGayle() const;
    bool hasZorro3() const;

    // Checks whether the motherboard has an IDE channel (A600, A1200, A4000)
    bool hasAta() const { return hasIde() || hasGayle(); }

    // Returns the revisions of the installed chips
    RamseyRevision ramseyRevision() const;
    SDMACRevision sdmacRevision() const;


    //
    // Managing interrupts
    //

public:

    // Returns true if the IDE channel requests a level 2 interrupt
    bool int2Line() const;

    // Informs the IDE front end that the interrupt line of the ATA port has changed
    void updateAtaIrq();


    //
    // Accessing registers
    //

public:

    // Accesses the registers in the $DE0000 bank (Fat Gary and Ramsey, or Gayle)
    u8 peek8(u32 addr);
    u8 spypeek8(u32 addr) const;
    void poke8(u32 addr, u8 value);
};

}
