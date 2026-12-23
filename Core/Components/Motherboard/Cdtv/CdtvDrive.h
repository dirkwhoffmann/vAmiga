// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "BasicTypes.h"

namespace vamiga {

/* The CD drive of the CDTV (Matsushita). The drive has its own microcontroller,
 * which exchanges bytes with the driver. The first byte of a command selects
 * the command and determines the number of bytes to follow. There are neither
 * checksums nor sequence numbers:
 *
 *     Command             Length  Reply length
 *     ------------------------------------------------------------------
 *     00, 80 : Test          2        2
 *     01 : Seek              7        -
 *     02 : Read              7        -
 *     04 : Motor on          7        -
 *     05 : Motor off         7        -
 *     09 : Play (LSN)        7        -
 *     0A : Play (MSF)        7        -
 *     0B : Play (Track)      7        -
 *     81 : Status            1        1
 *     82 : Error             7        6
 *     83 : Model name        7       12
 *     84 : Set mode          7        -     Sector size
 *     85 : Get mode          1        2
 *     86 : Capacity          1        5
 *     87 : SubQ              7       13     Position information
 *     88 : Unknown           1       14
 *     89 : Disc info         7        5     First and last track, size
 *     8A : TOC entry         7        8
 *     8B : Pause, unpause    7        -
 *     A2 : Unknown           1        4
 *     A3 : Front panel       7        -     Enables or disables the keys
 *
 * Commands that need a disc create no reply if they fail. The driver waits for
 * a while and gives up.
 *
 * The drive reports events by pulling one of its status lines low:
 *
 *     STEN : A reply byte is available
 *     STCH : The status has changed
 *     SCOR : Start of a subcode frame (75 times per second)
 *
 * The current implementation behaves like a drive without a disc.
 */
class CdtvDrive {

public:

    // Size of the longest command and the longest reply
    static constexpr isize MAX_COMMAND = 7;
    static constexpr isize MAX_REPLY = 14;

    // Number of subcode frames per second
    static constexpr isize FRAMES_PER_SEC = 75;

    // Status flags
    static constexpr u8 READY           = 0x01;
    static constexpr u8 PLAYING         = 0x04;
    static constexpr u8 FINISHED        = 0x08;
    static constexpr u8 ERR             = 0x10;
    static constexpr u8 MOTOR           = 0x20;
    static constexpr u8 DISC            = 0x40;

    // Audio status codes
    static constexpr u8 AUDIO_NONE      = 0x15;

private:

    // The current status
    u8 status = READY;

    // The selected sector size
    u16 sectorSize = 2048;

    // Indicates whether the keys on the front panel are enabled
    bool frontPanel = true;

    // The command being received
    u8 command[MAX_COMMAND] = {};
    u8 commandLen = 0;

    // The reply being sent
    u8 reply[MAX_REPLY] = {};
    u8 replyLen = 0;
    u8 replyPos = 0;

    // The most recently transmitted byte
    u8 lastByte = 0;

    // Events that haven't been signaled yet
    bool replyDue = false;
    bool statusChanged = false;

    // Clock generating the frame rate
    u32 frameClock = 0;

public:

    template <class T>
    void serialize(T& worker)
    {
        worker

        << status
        << sectorSize
        << frontPanel
        << command
        << commandLen
        << reply
        << replyLen
        << replyPos
        << lastByte
        << replyDue
        << statusChanged
        << frameClock;
    }

    // Resets the drive
    void reset() { *this = CdtvDrive(); }

    u8 getStatus() const { return status; }
    isize getSectorSize() const { return sectorSize; }
    bool frontPanelEnabled() const { return frontPanel; }

    // Transmits a command byte to the drive
    void write(u8 value);

    // Checks whether the drive has reply bytes to deliver
    bool hasReply() const { return replyPos < replyLen; }

    // Fetches the next reply byte. Without a reply, the last byte is repeated.
    u8 read();
    u8 spyread() const { return hasReply() ? reply[replyPos] : lastByte; }

    // Checks for a pending event and clears it
    bool fetchReplyDue() { return std::exchange(replyDue, false); }
    bool fetchStatusChange() { return std::exchange(statusChanged, false); }

    /* Turns the disc. This function is called once per scanline. Returns true
     * if a new subcode frame starts.
     */
    bool spin(isize linesPerSecond);

private:

    // Returns the length of a command (1 = unknown command)
    static isize expectedLen(u8 cmd);

    // Executes the current command
    void execute();

    // Makes a reply available
    void send(std::initializer_list<u8> bytes);

    // Called if a command can't be executed
    void fail();
};

}
