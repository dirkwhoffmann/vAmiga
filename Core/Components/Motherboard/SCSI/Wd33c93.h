// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "ScsiTypes.h"
#include "SubComponent.h"
#include "ScsiDisk.h"
#include "AgnusTypes.h"

namespace vamiga {

/* The WD33C93A SCSI bus interface controller
 *
 * The emulation follows the Western Digital WD33C93A manual. The chip is
 * accessed indirectly: the host writes a register number into the address
 * register (SASR) and then reads or writes the register (SCMD). Except for
 * the Auxiliary Status, the Data, and the Command register, the address
 * register advances after each access.
 *
 * The chip acts as an initiator only. Supported commands:
 *
 *     $00 Reset                      $08 Select-with-ATN-and-Transfer
 *     $01 Abort                      $09 Select-without-ATN-and-Transfer
 *     $02 Assert ATN                 $0F Set IDI
 *     $03 Negate ACK                 $20 Transfer Info
 *     $04 Disconnect                 $21 Transfer Pad
 *     $06 Select-with-ATN
 *     $07 Select-without-ATN
 *
 * Target mode commands and Translate Address are rejected as invalid. The
 * targets are the four hard drives (ScsiDisk), at SCSI IDs 0 to 3. They
 * respond without delay, except for the time they take to execute a command.
 *
 * In polled mode, bytes are exchanged through the Data register under control
 * of the DBR bit. If the Control register selects a DMA mode, the bytes of the
 * data phases are exchanged with the DMA controller instead (DRQ).
 */
class Wd33c93 final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Wd33c93,
        .name           = "WD33C93A",
        .description    = "SCSI Bus Interface Controller",
        .shell          = ""
    }};

    Options options = {

    };

public:

    // Registers
    static constexpr u8 REG_OWN_ID      = 0x00;
    static constexpr u8 REG_CONTROL     = 0x01;
    static constexpr u8 REG_TIMEOUT     = 0x02;
    static constexpr u8 REG_CDB1        = 0x03;
    static constexpr u8 REG_TARGET_LUN  = 0x0F;
    static constexpr u8 REG_CMD_PHASE   = 0x10;
    static constexpr u8 REG_SYNC        = 0x11;
    static constexpr u8 REG_COUNT_HI    = 0x12;
    static constexpr u8 REG_DEST_ID     = 0x15;
    static constexpr u8 REG_SOURCE_ID   = 0x16;
    static constexpr u8 REG_STATUS      = 0x17;
    static constexpr u8 REG_COMMAND     = 0x18;
    static constexpr u8 REG_DATA        = 0x19;
    static constexpr u8 REG_AUX         = 0x1F;

    // Auxiliary Status bits
    static constexpr u8 AUX_INT         = 0x80;
    static constexpr u8 AUX_LCI         = 0x40;
    static constexpr u8 AUX_BSY         = 0x20;
    static constexpr u8 AUX_CIP         = 0x10;
    static constexpr u8 AUX_PE          = 0x02;
    static constexpr u8 AUX_DBR         = 0x01;

    // Control register bits
    static constexpr u8 CTRL_EDI        = 0x08;
    static constexpr u8 CTRL_IDI        = 0x04;

    // Clock frequency in kHz (determines the selection timeout)
    static constexpr i64 clock = 14318;

    // Execution times
    static constexpr Cycle resetDelay   = USEC(10);
    static constexpr Cycle selectDelay  = USEC(20);
    static constexpr Cycle commandDelay = USEC(100);
    static constexpr Cycle serviceDelay = USEC(8);

private:

    // The running Level II command
    enum class State : long { IDLE, SELECT, TRANSFER, SELECT_AND_TRANSFER };

    // Register file
    u8 regs[32] = {};

    // Address register
    u8 sasr = 0;

    // Auxiliary Status bits
    bool intrq = false;
    bool lci = false;

    // Data Buffer Ready (or DRQ in DMA mode)
    bool dbr = false;

    // Indicates that the host has written a byte to be sent
    bool written = false;

    // The connected target (-1 if disconnected)
    i8 target = -1;

    // SCSI signals controlled by the initiator
    bool atn = false;
    bool ackHeld = false;

    // The running Level II command
    State state = State::IDLE;
    u8 command = 0;

    // The phase of the running transfer
    ScsiPhase xferPhase = ScsiPhase::BUS_FREE;

    // Remaining bytes of a single byte transfer (SBT)
    isize sbtCount = 0;

    // Indicates that the current REQ has been reported to the host
    bool reqReported = false;

    // Indicates that a disconnect interrupt is to be reported
    bool discPending = false;

public:

    // The targets on the bus
    ScsiDisk disk0 = ScsiDisk(amiga, 0);
    ScsiDisk disk1 = ScsiDisk(amiga, 1);
    ScsiDisk disk2 = ScsiDisk(amiga, 2);
    ScsiDisk disk3 = ScsiDisk(amiga, 3);

    ScsiDisk *disks[4] = { &disk0, &disk1, &disk2, &disk3 };


    //
    // Initializing
    //

public:

    Wd33c93(Amiga& ref);

    Wd33c93& operator= (const Wd33c93& other) {

        CLONE_ARRAY(regs)
        CLONE(sasr)
        CLONE(intrq)
        CLONE(lci)
        CLONE(dbr)
        CLONE(written)
        CLONE(target)
        CLONE(atn)
        CLONE(ackHeld)
        CLONE(state)
        CLONE(command)
        CLONE(xferPhase)
        CLONE(sbtCount)
        CLONE(reqReported)
        CLONE(discPending)

        CLONE(disk0)
        CLONE(disk1)
        CLONE(disk2)
        CLONE(disk3)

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

        << regs
        << sasr
        << intrq
        << lci
        << dbr
        << written
        << target
        << atn
        << ackHeld
        << state
        << command
        << xferPhase
        << sbtCount
        << reqReported
        << discPending;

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

    // Returns the state of the interrupt request line
    bool irq() const { return intrq; }

    // Returns the state of the DMA request line
    bool drq() const { return dbr && dmaMode(); }

private:

    // Checks whether the bytes of the current phase go through the DMA port
    bool dmaMode() const;

    // Returns the phase of the running transfer or the bus phase
    ScsiPhase busPhase() const;

    // Returns the connected target
    ScsiDisk &disk() const { return *disks[target]; }

    // Accesses the Transfer Count register
    u32 getCount() const;
    void setCount(u32 value);

    // Returns the number of bytes left in the running transfer
    isize bytesLeft() const;

    // Counts a transferred byte
    void countByte();

    // Returns the length of the CDB in the CDB registers
    isize cdbLength() const;


    //
    // Accessing registers
    //

public:

    // Host interface (A0 = 0: address / auxiliary status, A0 = 1: register)
    u8 peekAux() const;
    u8 peekReg();
    u8 spypeekReg() const;
    void pokeAddr(u8 value);
    void pokeReg(u8 value);

    // DMA interface
    u8 dmaRead();
    void dmaWrite(u8 value);

    // Master reset (MR- pin)
    void hardReset();

private:

    void advance();


    //
    // Executing commands
    //

private:

    void execute(u8 value);

    void cmdReset();
    void cmdAbort();
    void cmdNegateAck();
    void cmdDisconnect();
    void cmdSelect();
    void cmdTransfer();

    // Continues the running command
    void step();
    void stepTransfer();
    void stepSelectAndTransfer();

    // Moves a byte across the bus in the current phase (returns false to wait)
    bool moveByte(ScsiPhase phase);

    // Finishes the running command with an interrupt
    void finish(u8 status);

    // Releases the bus
    void disconnect();

    // Raises an interrupt
    void interrupt(u8 status);

    // Reports a REQ or a disconnect that occurred while no command was running
    void checkService();

    // Informs the DMA controller about a change of DRQ
    void updateDrq();


    //
    // Servicing events
    //

public:

    void serviceEvent();

private:

    void scheduleEvent(Cycle delay, EventID id);
};

}
