// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "CdtvDrive.h"
#include "utl/support.h"
#include <algorithm>

namespace vamiga {

void
CdtvDrive::write(u8 value)
{
    command[commandLen++] = value;

    if (commandLen >= expectedLen(command[0])) {

        execute();
        commandLen = 0;
    }
}

u8
CdtvDrive::read()
{
    if (hasReply()) {

        lastByte = reply[replyPos++];
        replyDue = hasReply();
    }
    return lastByte;
}

bool
CdtvDrive::spin(isize linesPerSecond)
{
    frameClock += u32(FRAMES_PER_SEC);
    if (frameClock < u32(linesPerSecond)) return false;

    frameClock -= u32(linesPerSecond);
    return true;
}

isize
CdtvDrive::expectedLen(u8 cmd)
{
    switch (cmd) {

        case 0x00: case 0x80:

            return 2;

        case 0x01: case 0x02: case 0x04: case 0x05: case 0x09: case 0x0A: case 0x0B:
        case 0x82: case 0x83: case 0x84: case 0x87: case 0x89: case 0x8A: case 0x8B:
        case 0xA3:

            return 7;

        default:
            return 1;
    }
}

void
CdtvDrive::send(std::initializer_list<u8> bytes)
{
    assert(isize(bytes.size()) <= MAX_REPLY);

    std::copy(bytes.begin(), bytes.end(), reply);
    replyLen = u8(bytes.size());
    replyPos = 0;
    replyDue = true;
}

void
CdtvDrive::fail()
{
    status |= ERR;
    statusChanged = true;
}

void
CdtvDrive::execute()
{
    switch (command[0]) {

        case 0x00:  // Test
        case 0x80:

            send({ 0xAA, 0x55 });
            break;

        case 0x04:  // Motor on

            status |= MOTOR | FINISHED;
            break;

        case 0x05:  // Motor off

            status &= ~MOTOR;
            status |= FINISHED;
            break;

        case 0x81:  // Status

            send({ status });
            status &= ~FINISHED;
            break;

        case 0x82:  // Error

            send({ 0, 0, u8(status & ERR), 0, 0, 0 });
            status &= ~ERR;
            status |= FINISHED;
            break;

        case 0x83:  // Model name

            send({ 'M', 'A', 'T', 'S', 'H', 'I', 'T', 'A', '0', '.', '9', '6' });
            status |= FINISHED;
            break;

        case 0x84:  // Set mode

            switch (u16 size = u16(HI_LO(command[2], command[3])); size) {

                case 512: case 1024: case 2048: case 2052: case 2336: case 2340:

                    sectorSize = size;
                    break;

                default:
                    status |= ERR;
            }
            status |= FINISHED;
            break;

        case 0x85:  // Get mode

            send({ HI_BYTE(sectorSize), LO_BYTE(sectorSize) });
            break;

        case 0x87:  // SubQ

            send({ AUDIO_NONE, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 });
            break;

        case 0x88:  // Unknown

            send({ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 });
            break;

        case 0x8B:  // Pause, unpause

            status |= FINISHED;
            break;

        case 0xA2:  // Unknown

            send({ 0, 0, 0, 0 });
            break;

        case 0xA3:  // Front panel

            frontPanel = command[1] != 0;
            status |= FINISHED;
            break;

        case 0x01:  // Seek
        case 0x02:  // Read
        case 0x09:  // Play (LSN)
        case 0x0A:  // Play (MSF)
        case 0x0B:  // Play (Track)

            fail();
            break;

        case 0x86:  // Capacity

            status |= ERR;
            break;

        case 0x89:  // Disc info
        case 0x8A:  // TOC entry

            break;

        default:

            status |= ERR;
            break;
    }
}

}
