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
#include "Eeprom.h"

namespace vamiga {

/* Akiko is the gate array of the CD32. The CPU sees the following registers:
 *
 *     $B80000 - $B80003 : Chip ID ($C0CACAFE)
 *     $B80004 - $B8002F : CD-ROM controller (not emulated yet, reads as zero)
 *     $B80030           : I2C bus, line levels    (bit 7 = SCL, bit 6 = SDA)
 *     $B80032           : I2C bus, data direction (1 = output)
 *     $B80038 - $B8003B : Chunky-to-planar converter
 *
 * The registers are mirrored every 64 bytes in the lower half of the bank. The
 * upper half reads as zero.
 *
 * Chunky-to-planar converter: The CPU writes eight longwords (32 pixels, one
 * byte each) and reads back eight longwords (one per bitplane, starting with
 * bitplane 0). Writing restarts the read sequence and vice versa. A sequence
 * advances when the least significant byte of the register is accessed. Hence,
 * a longword can be transferred in one, two, or four steps.
 *
 * I2C bus: The bus connects to a serial EEPROM (see Eeprom). The contents of
 * the EEPROM is kept in a file, if a path has been set. Like the contents of a
 * hard drive, it is no part of a snapshot. Otherwise, going back to an old
 * snapshot would delete all games saved in the meantime.
 */
class Akiko final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Akiko,
        .name           = "Akiko",
        .description    = "CD32 Gate Array",
        .shell          = "akiko"
    }};

    Options options = {

    };

    // Chunky-to-planar converter: Input, output, and the current positions
    u32 chunky[8] = {};
    u32 planar[8] = {};
    u8 c2pWrite = 0;
    u8 c2pRead = 0;

    // I2C bus: Values written into the level and the direction register
    u8 i2cData = 0;
    u8 i2cDir = 0;

    // The EEPROM storing high scores and saved games
    Eeprom eeprom;

    // The file storing the contents of the EEPROM (optional)
    fs::path nvramPath;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    Akiko& operator= (const Akiko& other) {

        CLONE_ARRAY(chunky)
        CLONE_ARRAY(planar)
        CLONE(c2pWrite)
        CLONE(c2pRead)
        CLONE(i2cData)
        CLONE(i2cDir)
        CLONE(eeprom)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        worker

        << chunky
        << planar
        << c2pWrite
        << c2pRead
        << i2cData
        << i2cDir;

        eeprom.serialize(worker);

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;
    void _powerOn() override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Analyzing
    //

public:

    // Checks whether Akiko is installed (decided by the motherboard)
    bool isPresent() const;


    //
    // Accessing the $B80000 bank
    //

public:

    u8 peek8(u32 addr);
    u16 peek16(u32 addr);
    u32 peek32(u32 addr);
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);
    void poke32(u32 addr, u32 value);


    //
    // Converting chunky pixels to planar data
    //

private:

    void pokeC2P(isize byte, u8 value);
    void convert();


    //
    // Managing the EEPROM
    //

public:

    // Assigns a file to the EEPROM and reads in the contents, if it exists
    void setNvramPath(const fs::path &path);

private:

    // Transfers the values of the I2C registers to the bus
    void updateI2C();

    // Reads or writes the assigned file
    void loadNvram();
    void saveNvram();
};

}
