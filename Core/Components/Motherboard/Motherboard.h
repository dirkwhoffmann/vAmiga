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
#include "Ramsey.h"
#include "SuperDMAC.h"
#include "IDEController.h"

namespace vamiga {

/* The motherboard owns the chips that are specific to a certain Amiga model.
 * The selected model decides which of these chips are present and which
 * revision they have:
 *
 *     Model   Ramsey      SuperDMAC   IDE controller
 *     ---------------------------------------------
 *     A3000   Ramsey-04   SDMAC-04    -
 *     A4000   Ramsey-07   -           yes
 *
 * All other models carry none of these chips. Furthermore, the model decides
 * about model specific details of the memory map and the width of the data
 * bus.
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
    Ramsey ramsey = Ramsey(amiga);
    SuperDMAC sdmac = SuperDMAC(amiga);
    IDEController ide = IDEController(amiga);


    //
    // Methods
    //

public:

    Motherboard(Amiga& ref);

    Motherboard& operator= (const Motherboard& other) {

        CLONE(ramsey)
        CLONE(sdmac)
        CLONE(ide)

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

    // Checks which model specific chips are installed
    bool hasRamsey() const;
    bool hasSdmac() const;
    bool hasIde() const;

    // Returns the revisions of the installed chips
    RamseyRevision ramseyRevision() const;
    SDMACRevision sdmacRevision() const;
};

}
