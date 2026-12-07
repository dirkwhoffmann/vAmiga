// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "HdControllerTypes.h"
#include "ZorroBoard.h"
#include "HDFFile.h"
#include "RomFileTypes.h"

namespace vamiga {

/* The Zorro II hard drive board
 *
 * The board carries an expansion Rom with a device driver that talks to the
 * emulator through a set of magic registers. It connects a hard drive to
 * Amigas without a built-in controller. The board belongs to an HdController,
 * which holds the configuration and decides whether the board is used.
 */
class ZorroHdBoard final : public ZorroBoard {

    Descriptions descriptions = {
        {
            .type           = Class::ZorroHdBoard,
            .name           = "HdBoard0",
            .description    = "Hard Drive 0 Zorro Board",
            .shell          = ""
        },
        {
            .type           = Class::ZorroHdBoard,
            .name           = "HdBoard1",
            .description    = "Hard Drive 1 Zorro Board",
            .shell          = ""
        },
        {
            .type           = Class::ZorroHdBoard,
            .name           = "HdBoard2",
            .description    = "Hard Drive 2 Zorro Board",
            .shell          = ""
        },
        {
            .type           = Class::ZorroHdBoard,
            .name           = "HdBoard3",
            .description    = "Hard Drive 3 Zorro Board",
            .shell          = ""
        }
    };

    Options options = {

    };

    // The controller this board belongs to
    class HdController &controller;

    // The connected hard drive
    class HardDrive &drive;

    // The expansion Rom
    Buffer<u8> rom;

    // Number of partitions the driver has mounted so far
    isize numPartitions = 0;

    // Address of the I/O request handed over by the driver
    u32 pointer = 0;

    // Number of executed commands
    HdcMetrics stats = {};


    //
    // Initializing
    //

public:

    ZorroHdBoard(Amiga& ref, HdController& hdc, HardDrive& hdr);

    ZorroHdBoard& operator= (const ZorroHdBoard& other) {

        CLONE(baseAddr)
        CLONE(state)

        CLONE(rom)
        CLONE(numPartitions)
        CLONE(pointer)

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

        << baseAddr
        << state
        << numPartitions
        << pointer;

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
    // Methods from ZorroBoard
    //

public:

    virtual bool pluggedIn() const override;
    virtual isize pages() const override         { return 1; }
    virtual u8 type() const override             { return ERT_ZORROII | ERTF_DIAGVALID; }
    virtual u8 product() const override          { return 0x88; }
    virtual u8 flags() const override            { return 0x00; }
    virtual u16 manufacturer() const override    { return 0x0539; }
    virtual u32 serialNumber() const override    { return 31415 + u32(objid); }
    virtual u16 initDiagVec() const override     { return 0x40; }
    virtual string vendorName() const override   { return "RASTEC"; }
    virtual string productName() const override  { return "HD controller"; }
    virtual string revisionName() const override { return "0.3"; }

private:

    void updateMemSrcTables() override;


    //
    // Analyzing
    //

public:

    // Returns the number of executed commands
    const HdcMetrics &getStats() const { return stats; }

    // Informs whether the driver is compatible with a certain Kickstart
    static bool isCompatible(u32 crc32);
    bool isCompatible() const;


    //
    // Accessing the board
    //

public:

    u8 peek8(u32 addr) override;
    u16 peek16(u32 addr) override;
    u8 spypeek8(u32 addr) const override;
    u16 spypeek16(u32 addr) const override;
    void poke8(u32 addr, u8 value) override;
    void poke16(u32 addr, u16 value) override;

private:

    /* The NSD command list, and where it lives.
     *
     * NSCMD_DEVICEQUERY has to hand the caller a pointer to the list of
     * commands this device understands, and that list has to stay readable
     * for as long as the device exists. It is served from the board's own
     * address window, just behind the Rom and the magic registers (see
     * spypeek16), so nothing has to be allocated on the Amiga side.
     */
    static const u16 *nsdCommands();
    static isize nsdCommandCount();
    static isize nsdCommandOffset();
    u32 nsdCommandAddr() const;

    void processCmd(u32 ptr);
    void processInit(u32 ptr);
    void processResource(u32 ptr);
    void processInfoReq(u32 ptr);
    void processInitSeg(u32 ptr);
};

}
