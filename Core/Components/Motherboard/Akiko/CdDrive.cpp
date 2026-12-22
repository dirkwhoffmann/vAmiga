// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "CdDrive.h"
#include <algorithm>
#include <numeric>

namespace vamiga {

isize
CdDrive::expectedLen() const
{
    // Commands 8 to 10 exist, but their purpose is unknown
    static constexpr u8 len[16] = { 1, 2, 1, 1, 12, 2, 1, 1, 4, 1, 2, 0, 0, 0, 0, 0 };

    return len[command[0] & 0xF];
}

bool
CdDrive::commandComplete() const
{
    if (commandLen == 0) return false;

    // The drive rejects invalid commands right after the first byte
    auto len = expectedLen();
    return len == 0 || commandLen == len + 1;
}

void
CdDrive::write(u8 value)
{
    assert(acceptsByte());
    command[commandLen++] = value;
}

u8
CdDrive::read()
{
    assert(hasReply());
    return reply[replyPos++];
}

bool
CdDrive::execute()
{
    ready = true;

    if (!commandComplete()) return false;

    // Compose the reply
    std::fill(std::begin(reply), std::end(reply), u8(0));
    auto len = processCommand();
    commandLen = 0;
    replyPos = 0;
    replyLen = 0;

    if (len == 0) return true;

    // Add the checksum
    reply[len] = u8(0xFF - std::accumulate(reply, reply + len, 0));
    replyLen = u8(len + 1);
    return false;
}

isize
CdDrive::processCommand()
{
    auto len = expectedLen();
    auto sum = u8(std::accumulate(command, command + commandLen, 0));

    if (len == 0 || sum != 0xFF) {

        reply[0] = (command[0] & 0xF0) | 5;
        reply[1] = (len == 0 ? ERR_COMMAND : ERR_CHECKSUM) | LID_CLOSED;
        return 2;
    }

    reply[0] = command[0];

    switch (command[0] & 0xF) {

        case 0: // Sync

            return 1;

        case 1: // Stop
        case 2: // Pause
        case 3: // Unpause

            reply[1] = ERR_NO_DISC | LID_CLOSED;
            return 2;

        case 4: // Multi

            // Without a disc, there is nothing to seek, play, or read
            reply[1] = LID_CLOSED;
            return 2;

        case 5: // LED

            led = command[1] & 0x01;
            if (!(command[1] & 0x80)) return 0;

            reply[1] = led;
            return 2;

        case 6: // SubQ

            // Without a disc, all position information is zero
            return 15;

        case 7: // Info
        {
            static constexpr char firmware[] = "CHINON  O-658-2 24";
            static_assert(sizeof(firmware) == 19);

            reply[1] = LID_CLOSED;
            std::copy(firmware, firmware + 18, reply + 2);
            return 20;
        }
        default:

            return 0;
    }
}

}
