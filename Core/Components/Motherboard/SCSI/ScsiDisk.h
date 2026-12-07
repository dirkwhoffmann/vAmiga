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
#include "NativeLayout.h"

namespace vamiga {

/* A hard drive on the SCSI bus of the A3000
 *
 * This class is the target side of the bus. It knows nothing about the chip
 * that drives the bus. The initiator selects the target and then exchanges
 * the bytes of the current phase, one at a time:
 *
 *     select(atn)    : Selection (with ATN, the target starts with MSG_OUT)
 *     getPhase()     : The phase the target requests (REQ)
 *     read()         : The byte the target offers in an input phase
 *     ack(atn)       : The initiator has taken the byte offered by read()
 *     write(b, atn)  : The initiator sends a byte in an output phase
 *
 * The ATN signal is sampled with every byte. If it is asserted, the target
 * switches to MSG_OUT at the next opportunity.
 *
 * Hard drive hdn appears as SCSI ID n, LUN 0. The drive follows SCSI-2 (ANSI
 * X3.131-1994) for a direct-access device. It never disconnects, and it
 * answers a synchronous data transfer request with offset 0, i.e., it stays
 * asynchronous. FORMAT UNIT is accepted, but the data is left untouched.
 * After a reset, the first command (except INQUIRY and REQUEST SENSE) is
 * answered with UNIT ATTENTION, as required by the standard.
 *
 * The blocks are accessed through a NativeLayout, which provides the virtual
 * Rigid Disk Block for images without one.
 */
class ScsiDisk final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::ScsiDisk,
            .name           = "ScsiDisk0",
            .description    = "SCSI Target 0",
            .shell          = ""
        },
        {
            .type           = Class::ScsiDisk,
            .name           = "ScsiDisk1",
            .description    = "SCSI Target 1",
            .shell          = ""
        },
        {
            .type           = Class::ScsiDisk,
            .name           = "ScsiDisk2",
            .description    = "SCSI Target 2",
            .shell          = ""
        },
        {
            .type           = Class::ScsiDisk,
            .name           = "ScsiDisk3",
            .description    = "SCSI Target 3",
            .shell          = ""
        }
    };

    Options options = {

    };

public:

    // Number of blocks the data buffer holds
    static constexpr isize bufferBlocks = 16;

private:

    // The phase the target requests
    ScsiPhase phase = ScsiPhase::BUS_FREE;

    // The phase the target continues with after the message phases
    ScsiPhase resume = ScsiPhase::BUS_FREE;

    // Logical unit from the IDENTIFY message
    u8 lun = 0;
    bool identified = false;

    // The message being received
    u8 msgOut[8] = {};
    isize msgOutLen = 0;

    // The messages to be sent
    u8 msgIn[8] = {};
    isize msgInLen = 0;
    isize msgInPos = 0;

    // The command descriptor block
    u8 cdb[12] = {};
    isize cdbLen = 0;
    isize cdbPos = 0;

    // The data buffer and the read or write position inside
    u8 buffer[512 * bufferBlocks] = {};
    isize bufPos = 0;
    isize bufLen = 0;

    // The running block transfer
    i64 block = 0;
    isize remaining = 0;

    // Indicates that data out bytes are received and discarded
    bool discard = false;

    // Indicates that FORMAT UNIT is receiving its parameter list header
    bool formatHeader = false;

    // The status byte of the current command
    u8 status = 0;

    // Sense data
    u8 senseKey = 0;
    u8 asc = 0;
    u8 ascq = 0;
    u32 senseInfo = 0;
    bool senseValid = false;

    // Indicates that a reset has occurred that has not been reported yet
    bool unitAttention = true;

    // Set when a command has been executed (the initiator charges a delay)
    bool busy = false;

    // The layout of the drive
    mutable NativeLayout layout;

    // Number of executed commands
    isize cmdCount[256] = {};


    //
    // Initializing
    //

public:

    using SubComponent::SubComponent;

    ScsiDisk& operator= (const ScsiDisk& other) {

        CLONE(phase)
        CLONE(resume)
        CLONE(lun)
        CLONE(identified)
        CLONE_ARRAY(msgOut)
        CLONE(msgOutLen)
        CLONE_ARRAY(msgIn)
        CLONE(msgInLen)
        CLONE(msgInPos)
        CLONE_ARRAY(cdb)
        CLONE(cdbLen)
        CLONE(cdbPos)
        CLONE_ARRAY(buffer)
        CLONE(bufPos)
        CLONE(bufLen)
        CLONE(block)
        CLONE(remaining)
        CLONE(discard)
        CLONE(formatHeader)
        CLONE(status)
        CLONE(senseKey)
        CLONE(asc)
        CLONE(ascq)
        CLONE(senseInfo)
        CLONE(senseValid)
        CLONE(unitAttention)
        CLONE(busy)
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

        << phase
        << resume
        << lun
        << identified
        << msgOut
        << msgOutLen
        << msgIn
        << msgInLen
        << msgInPos
        << cdb
        << cdbLen
        << cdbPos
        << buffer
        << bufPos
        << bufLen
        << block
        << remaining
        << discard
        << formatHeader
        << status
        << senseKey
        << asc
        << ascq
        << senseInfo
        << senseValid
        << unitAttention
        << busy;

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

    // Checks whether the target answers a selection
    bool isPresent() const;

    // Returns the phase the target requests
    ScsiPhase getPhase() const { return phase; }

private:

    class HardDrive &drive() const;
    const NativeLayout &getLayout() const;


    //
    // Operating the bus (called by the initiator)
    //

public:

    // Selects the target
    bool select(bool atn);

    // Releases the bus (Disconnect, Abort)
    void busFree();

    // Resets the target (RST signal)
    void busReset();

    // Transfers a byte from the target to the initiator
    u8 read() const;
    void ack(bool atn);

    // Transfers a byte from the initiator to the target
    void write(u8 value, bool atn);

    // Informs whether the target needs time to execute a command
    bool isBusy() const { return busy; }
    void setReady() { busy = false; }

private:

    // Switches to MSG_OUT if the initiator asks for it, else to the given phase
    void enter(ScsiPhase next, bool atn);

    // Processes a complete message from the initiator
    void processMessage();

    // Queues a message for the initiator
    void queueMessage(const u8 *msg, isize len);


    //
    // Executing commands
    //

private:

    void execute();

    void cmdInquiry();
    void cmdRequestSense();
    void cmdModeSense();
    void cmdReadCapacity();
    void cmdRead(i64 lba, isize count);
    void cmdWrite(i64 lba, isize count);
    void cmdVerify(i64 lba, isize count);

    // Checks a block range
    bool inRange(i64 lba, isize count) const;

    // Reads the next chunk of a READ command into the buffer
    void fillBuffer();

    // Writes the buffer of a WRITE command
    void flushBuffer();

    // Data phases
    void sendData(const u8 *data, isize len, isize allocation);
    void receiveData(isize len);

    // Status phase
    void good();
    void checkCondition(u8 key, u8 code, u32 info = 0, bool valid = false);

    // Returns the sense data in fixed format
    void senseData(u8 *dst) const;
};

}
