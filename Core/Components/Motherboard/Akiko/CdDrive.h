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

/* The CD-ROM drive of the CD32 (Chinon O-658). Discs are not supported yet. The
 * drive behaves as if the lid is closed and no disc is inserted.
 *
 * The drive has its own microcontroller, which talks to Akiko byte by byte. A
 * command consists of a command byte, a fixed number of parameters, and a
 * checksum. The lower four bits of the command byte select the command and the
 * upper four bits carry a sequence number. The checksum is chosen such that the
 * sum of all bytes is $FF. Replies are built the same way. They start with a
 * copy of the command byte, which allows the driver to match commands and
 * replies.
 *
 *     Command       Length  Reply length  (without checksum)
 *     ------------------------------------------------------------------
 *     0 : Sync          1        1
 *     1 : Stop          2        2        Status
 *     2 : Pause         1        2        Status
 *     3 : Unpause       1        2        Status
 *     4 : Multi        12        2        Status (seek, play, or read)
 *     5 : LED           2     0 or 2      LED state (if requested)
 *     6 : SubQ          1       15        Position information
 *     7 : Info          1       20        Status and firmware version
 *
 * The drive accepts no command while a command is executed or a reply is
 * pending.
 */
class CdDrive {

public:

    // Size of the longest command and the longest reply (with checksum)
    static constexpr isize MAX_COMMAND = 13;
    static constexpr isize MAX_REPLY = 21;

    // Status and error codes
    static constexpr u8 LID_CLOSED      = 0x01;
    static constexpr u8 ERR_COMMAND     = 0x80;
    static constexpr u8 ERR_CHECKSUM    = 0x88;
    static constexpr u8 ERR_NO_DISC     = 0xF8;

private:

    // Indicates whether the microcontroller has started up
    bool ready = false;

    // The front panel LED
    bool led = false;

    // The command being received
    u8 command[MAX_COMMAND] = {};
    u8 commandLen = 0;

    // The reply being sent
    u8 reply[MAX_REPLY] = {};
    u8 replyLen = 0;
    u8 replyPos = 0;

public:

    template <class T>
    void serialize(T& worker)
    {
        worker

        << ready
        << led
        << command
        << commandLen
        << reply
        << replyLen
        << replyPos;
    }

    void reset() { *this = CdDrive(); }

    bool getLED() const { return led; }

    // Checks whether the drive accepts a command byte
    bool acceptsByte() const { return ready && !commandComplete() && !hasReply(); }

    // Transmits a command byte to the drive
    void write(u8 value);

    // Checks whether the drive has reply bytes to deliver
    bool hasReply() const { return replyPos < replyLen; }

    // Fetches the next reply byte from the drive
    u8 read();

    /* Runs the microcontroller. This function is called once per scanline.
     * Returns true if a command has been executed that creates no reply.
     */
    bool execute();

private:

    // Returns the length of the current command without checksum (0 = invalid)
    isize expectedLen() const;

    // Checks whether the command is ready to be executed
    bool commandComplete() const;

    // Composes the reply to the current command. Returns the length.
    isize processCommand();
};

}
