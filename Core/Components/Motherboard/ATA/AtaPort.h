// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "AtaTypes.h"
#include "SubComponent.h"
#include "Devices/DeviceDescriptors.h"

namespace vamiga {

/* The ATA port is the IDE channel of the A600, the A1200, and the A4000. It
 * connects up to two hard drives (device 0 and device 1) to the system. Hard
 * drive hd0 becomes device 0, hd1 becomes device 1, provided that their
 * controllers are set to HdcType::NATIVE. The port is accessed through the
 * IDE controller of the A4000 or through Gayle, which decode the addresses
 * and translate the interrupt line into their own registers.
 *
 * The emulation follows the ATA specification (PIO transfers only). A
 * register is selected by its number:
 *
 *     0 : Data (16 bit)                8 : -
 *     1 : Error / Feature              ...
 *     2 : Sector count                 14 : Alternate status / Device control
 *     3 : Sector number (LBA 0 - 7)    15 : -
 *     4 : Cylinder low (LBA 8 - 15)
 *     5 : Cylinder high (LBA 16 - 23)
 *     6 : Device / Head (LBA 24 - 27)
 *     7 : Status / Command
 *
 * The data bus is wired byte-swapped: DD7-0 of the ATA bus appears in the
 * upper half of the 16-bit word the CPU sees. Since ATA transfers the first
 * byte of a block on DD7-0, the bytes of a block appear in their natural
 * order to the Amiga. The words of IDENTIFY DEVICE, in contrast, appear
 * byte-swapped. Kickstart's scsi.device swaps them back.
 *
 * If an image has no Rigid Disk Block, the port can place a virtual one in
 * front of it (Opt::HDC_RDB_EMULATION). The device then reports a larger
 * capacity, serves the first blocks from the generated RDB, and refuses all
 * writes into this area. The image itself is not modified.
 */
class AtaPort final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::AtaPort,
        .name           = "AtaPort",
        .description    = "ATA Port",
        .shell          = "ata"
    }};

    Options options = {

    };

public:

    // Largest number of sectors per DRQ block (READ/WRITE MULTIPLE)
    static constexpr isize maxMultiple = 16;

    // Register numbers
    static constexpr isize REG_DATA     = 0;
    static constexpr isize REG_ERROR    = 1;
    static constexpr isize REG_COUNT    = 2;
    static constexpr isize REG_SECTOR   = 3;
    static constexpr isize REG_CYL_LO   = 4;
    static constexpr isize REG_CYL_HI   = 5;
    static constexpr isize REG_DEVHEAD  = 6;
    static constexpr isize REG_STATUS   = 7;
    static constexpr isize REG_ALTSTAT  = 14;

private:

    // The state of a single device
    struct Device {

        u8 status = 0;
        u8 error = 0;
        u8 command = 0;
        AtaPhase phase = AtaPhase::IDLE;

        // Interrupt request
        bool intrq = false;

        // The sector buffer and the read or write position inside
        u8 buffer[512 * maxMultiple] = {};
        isize index = 0;
        isize length = 0;

        // The next block of the running command and the number of blocks left
        i64 block = 0;
        isize remaining = 0;

        // Sectors per DRQ block of the running command
        isize blockSize = 1;

        // Sectors per DRQ block for READ/WRITE MULTIPLE (0 = disabled)
        isize multiple = 0;

        // Current CHS translation (INITIALIZE DEVICE PARAMETERS)
        isize heads = 0;
        isize sectors = 0;
    };

    /* What a device looks like from the outside
     *
     * The layout is derived from the image in the drive. It is rebuilt
     * whenever the image or the RDB emulation setting changes, and it is
     * neither cloned nor serialized.
     */
    struct Layout {

        // The settings this layout was built for
        const void *image = nullptr;
        bool emulation = false;
        retro::vault::GeometryDescriptor geometry;

        // Default CHS geometry and capacity in blocks (virtual RDB included)
        isize cylinders = 0;
        isize heads = 0;
        isize sectors = 0;
        i64 blocks = 0;

        // The virtual Rigid Disk Block area (empty if not needed)
        std::vector<u8> rdb;
        i64 rdbBlocks() const { return i64(rdb.size() / 512); }
    };

    // The task file registers (written to both devices)
    u8 feature = 0;
    u8 count = 0;
    u8 sector = 0;
    u8 cylLo = 0;
    u8 cylHi = 0;
    u8 devHead = 0;

    // The device control register
    u8 devCtrl = 0;

    // Device 0 and device 1
    Device dev[2];

    // Layouts of device 0 and device 1
    mutable Layout layout[2];

    // Number of executed commands
    isize cmdCount[256] = {};


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    AtaPort& operator= (const AtaPort& other) {

        CLONE(feature)
        CLONE(count)
        CLONE(sector)
        CLONE(cylLo)
        CLONE(cylHi)
        CLONE(devHead)
        CLONE(devCtrl)
        CLONE_ARRAY(dev)
        CLONE_ARRAY(cmdCount)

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

        << feature
        << count
        << sector
        << cylLo
        << cylHi
        << devHead
        << devCtrl;

        for (auto &d : dev) {

            worker

            << d.status
            << d.error
            << d.command
            << d.phase
            << d.intrq
            << d.buffer
            << d.index
            << d.length
            << d.block
            << d.remaining
            << d.blockSize
            << d.multiple
            << d.heads
            << d.sectors;
        }

    } SERIALIZERS(serialize);

    void _didReset(bool hard) override;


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

    // Checks whether a hard drive is connected as device 0 or device 1
    bool isPresent(isize nr) const;

    // Checks whether any device is connected
    bool isPresent() const { return isPresent(0) || isPresent(1); }

    // Returns the number of the selected device
    isize selected() const { return (devHead & ATA_DEVHEAD_DEV) ? 1 : 0; }

    // Returns the state of the interrupt line
    bool irqLine() const;

    // Returns the layout of a device, rebuilding it if necessary
    const Layout &getLayout(isize nr) const;

private:

    // Builds the layout of a device
    void buildLayout(isize nr) const;

    // Returns the hard drive connected as device 'nr'
    class HardDrive &drive(isize nr) const;


    //
    // Accessing registers
    //

public:

    /* Accesses a register by number (see above). Reading the status register
     * acknowledges the interrupt, reading the data register advances the
     * transfer. Use spypeek to read without side effects.
     */
    u8 peek8(isize nr);
    u16 peek16(isize nr);
    u8 spypeek8(isize nr) const;
    u16 spypeek16(isize nr) const;
    void poke8(isize nr, u8 value);
    void poke16(isize nr, u16 value);

    // Decodes a bank offset into a register number (-1 = no register)
    static isize regNr(u32 offset);

private:

    void pokeCommand(u8 value);
    void pokeDevCtrl(u8 value);


    //
    // Executing commands
    //

public:

    // Services an event scheduled by device 'nr'
    void serviceEvent(isize nr);

private:

    void execute(isize nr);
    void identify(isize nr);
    void startRead(isize nr);
    void startWrite(isize nr);
    void fetchBlock(isize nr);
    void storeBlock(isize nr);
    void completeReset(isize nr);

    // Finishes a command
    void complete(isize nr);
    void abort(isize nr, u8 error);

    // Reads the start block and the block count of a command from the task file
    std::optional<i64> taskBlock(isize nr) const;
    isize taskCount() const { return count ? count : 256; }

    // Writes a block number back into the task file
    void setTaskBlock(isize nr, i64 block);

    // Accesses blocks, taking the virtual RDB into account
    u8 readBlocks(isize nr, i64 block, isize count, u8 *dst);
    u8 writeBlocks(isize nr, i64 block, isize count, const u8 *src);

    // Puts the reset signature into the task file
    void signature();

    // Changes the interrupt request of a device
    void setIntrq(isize nr, bool value);

    // Schedules an event for device 'nr'
    void schedule(isize nr, Cycle delay);
};

}
