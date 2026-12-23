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

/* The battery-backed memory of the CDTV. The operating system stores bookmarks
 * (such as high scores) and the user's preferences here.
 *
 * The memory shares the $DC0000 bank with the real-time clock. The clock
 * occupies the lower half, the memory the upper half ($DC8000 - $DCFFFF). The
 * contents is repeated every 4 KB. The size is derived from the Extended Rom:
 *
 *     Rev 1.0 : Determines the size by looking for mirrors
 *     Rev 2.3 : Uses 4 KB
 *     Rev 2.7 : Uses 2 KB
 *
 * The contents is kept in a file, if a path has been set. Like the contents of
 * a hard drive, it is not part of a snapshot. Changes are collected and written
 * at the end of a frame, because the Rom formats the memory word by word.
 */
class BatteryRam final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::BatteryRam,
        .name           = "BatteryRam",
        .description    = "Battery-backed Memory",
        .shell          = "batram"
    }};

    Options options = {

    };

public:

    // Capacity in bytes
    static constexpr isize SIZE = 4096;

private:

    // Memory contents
    u8 ram[SIZE] = {};

    // Indicates whether there are changes that haven't been written to the file
    bool dirty = false;

    // The file storing the contents (optional)
    fs::path path;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    BatteryRam& operator= (const BatteryRam& other) {

        CLONE_ARRAY(ram)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _powerOn() override;
    void _powerOff() override;
    void _pause() override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Analyzing
    //

public:

    // Checks whether the memory is installed (decided by the motherboard)
    bool isPresent() const;


    //
    // Accessing memory
    //

public:

    u8 peek8(u32 addr) const { return ram[addr % SIZE]; }
    void poke8(u32 addr, u8 value);


    //
    // Managing the file
    //

public:

    // Assigns a file and reads in the contents, if it exists
    void setPath(const fs::path &path);

    // Called at the end of each frame
    void eofHandler() { if (dirty) save(); }

private:

    void load();
    void save();
};

}
