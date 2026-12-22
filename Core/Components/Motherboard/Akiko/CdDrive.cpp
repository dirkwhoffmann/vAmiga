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
#include <cstring>
#include <numeric>

namespace vamiga {

void
CdDrive::serializeDisc(SerCounter &worker)
{
    worker.count += 8 + (disc ? isize(disc->getPath().string().size()) : 0);
}

void
CdDrive::serializeDisc(SerWriter &worker)
{
    auto path = disc ? disc->getPath().string() : "";

    i64 len = i64(path.size());
    worker << len;
    std::memcpy(worker.ptr, path.data(), path.size());
    worker.ptr += len;
}

void
CdDrive::serializeDisc(SerReader &worker)
{
    i64 len;
    worker << len;
    auto path = fs::path(string((const char *)worker.ptr, size_t(len)));
    worker.ptr += len;

    // Keep the disc if it is the same
    if (disc && disc->getPath() == path) return;

    disc = nullptr;
    if (path.empty()) return;

    // If the image can't be opened, the drive is left without a disc
    try { disc = std::make_shared<CdImage>(path); } catch (std::exception &) { }
}

void
CdDrive::reset()
{
    auto old = disc;
    *this = CdDrive();
    disc = old;
}

void
CdDrive::setDisc(std::shared_ptr<CdImage> disc)
{
    this->disc = disc;

    // Stop all activities. The host is informed in the next scanline.
    readStart = -1;
    tocCounter = -1;
    playing = false;
    paused = false;
    notification = Notification::NONE;

    // It takes some time until the new disc is recognized
    spinUp = SPIN_UP_TIME;
}

CdDriveState
CdDrive::getState() const
{
    if (!disc) return CdDriveState::NO_DISC;
    if (playing) return paused ? CdDriveState::PAUSED : CdDriveState::PLAYING;
    if (tocCounter >= 0) return CdDriveState::READING;
    return CdDriveState::IDLE;
}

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
    if (spinUp) spinUp--;

    if (commandComplete()) {

        std::fill(std::begin(reply), std::end(reply), u8(0));
        auto len = processCommand();
        commandLen = 0;
        send(len);
        return len == 0;
    }

    if (commandLen == 0 && !hasReply()) sendMessage();
    return false;
}

void
CdDrive::send(isize len)
{
    replyPos = 0;
    replyLen = 0;

    if (len) {

        // Add the checksum
        reply[len] = u8(0xFF - std::accumulate(reply, reply + len, 0));
        replyLen = u8(len + 1);
    }
}

void
CdDrive::sendMessage()
{
    std::fill(std::begin(reply), std::end(reply), u8(0));

    if (discReported != hasDisc()) {

        discReported = hasDisc();
        reply[0] = 0x0A;
        reply[1] = discReported;
        send(2);

    } else if (notification != Notification::NONE && !seekDelay) {

        reply[0] = 0x04;
        reply[1] = LID_CLOSED | (notification == Notification::STARTED ? PLAYING | READING :
                                 notification == Notification::FAILED ? ERR : 0);
        notification = Notification::NONE;
        send(2);

    } else if (tocDue) {

        composeTocEntry();
        tocDue = false;
        send(15);
    }
}

void
CdDrive::composeTocEntry()
{
    auto &tracks = disc->getTracks();
    auto control = [](const CdImage::Track &track) { return u8(track.audio ? 0x01 : 0x41); };

    reply[0] = 0x06;
    reply[1] = PLAYING | READING;

    // Running time inside the lead-in area
    CdImage::toMsf((99 * 60 + 24) * CdImage::SECTORS_PER_SEC + tocCounter, reply + 6);

    switch (auto nr = tocCounter / TOC_REPEAT) {

        case 0: // First track

            reply[3] = control(tracks.front());
            reply[5] = 0xA0;
            reply[10] = CdImage::bcd(tracks.front().number);
            break;

        case 1: // Last track

            reply[3] = control(tracks.back());
            reply[5] = 0xA1;
            reply[10] = CdImage::bcd(tracks.back().number);
            break;

        case 2: // Lead-out area

            reply[3] = control(tracks.back());
            reply[5] = 0xA2;
            CdImage::toMsf(disc->getLeadOut() + CdImage::LEAD_IN, reply + 10);
            break;

        default: // Track
        {
            auto &track = tracks[nr - 3];
            reply[3] = control(track);
            reply[5] = CdImage::bcd(track.number);
            CdImage::toMsf(track.start + CdImage::LEAD_IN, reply + 10);
        }
    }

    if (++tocCounter == TOC_REPEAT * (isize(tracks.size()) + 3)) tocCounter = -1;
}

bool
CdDrive::spin(isize linesPerSecond)
{
    sectorClock += u32(sectorsPerSecond());
    if (sectorClock < u32(linesPerSecond)) return false;
    sectorClock -= u32(linesPerSecond);

    if (!hasDisc()) return false;
    if (seekDelay) { seekDelay--; return false; }

    if (tocCounter >= 0) tocDue = true;

    // The end of playback is not checked until the start has been reported
    if (playing && !paused && notification == Notification::NONE && ++head >= playEnd) {

        playing = false;
        notification = Notification::ENDED;
    }

    return true;
}

isize
CdDrive::currentAudioSector() const
{
    if (!hasDisc() || !playing || seekDelay || notification != Notification::NONE) return -1;

    return std::max(head, playStart);
}

bool
CdDrive::readAudio(isize lba, u8 (&dst)[CdImage::SECTOR_SIZE])
{
    return hasDisc() && !disc->isData(lba) && disc->readSector(lba, dst);
}

bool
CdDrive::readSector(isize nr, u8 (&dst)[CdImage::SECTOR_SIZE])
{
    if (!hasDisc() || readStart < 0) return false;

    auto lba = readStart + nr;
    if (!disc->isData(lba) || !disc->readSector(lba, dst)) return false;

    head = i32(lba);
    return true;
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

            playing = false;
            paused = false;
            notification = Notification::NONE;
            reply[1] = hasDisc() ? 0 : ERR_NO_DISC | LID_CLOSED;
            return 2;

        case 2: // Pause
        case 3: // Unpause

            paused = (command[0] & 0xF) == 2;
            if (paused) { tocCounter = -1; tocDue = false; }
            reply[1] = (hasDisc() ? (playing ? PLAYING : 0) : ERR_NO_DISC) | LID_CLOSED;
            return 2;

        case 4: // Multi

            reply[1] = hasDisc() ? processMulti() : LID_CLOSED;
            return 2;

        case 5: // LED

            led = command[1] & 0x01;
            if (!(command[1] & 0x80)) return 0;

            reply[1] = led;
            return 2;

        case 6: // SubQ

            // If no audio is played, all position information is zero
            if (playing) composePosition();
            return 15;

        case 7: // Info
        {
            static constexpr char firmware[] = "CHINON  O-658-2 24";
            static_assert(sizeof(firmware) == 19);

            // The ROM ignores a disc message if it repeats the state reported here
            reply[1] = discReported = hasDisc();
            std::copy(firmware, firmware + 18, reply + 2);
            return 20;
        }
        default:

            return 0;
    }
}

u8
CdDrive::processMulti()
{
    auto start = CdImage::fromMsf(command + 1) - CdImage::LEAD_IN;
    auto end = CdImage::fromMsf(command + 4) - CdImage::LEAD_IN;

    speed = command[8] & 0x40 ? 2 : 1;
    readStart = -1;
    tocCounter = -1;
    tocDue = false;
    playing = false;
    paused = false;
    notification = Notification::NONE;

    // Read data
    if (command[7] & 0x80) {

        seek(start);
        readStart = i32(start);
        return READING;
    }

    // Read the table of contents
    if (start < 0) {

        tocCounter = 0;
        return 0;
    }

    // Skip data tracks
    for (auto &track : disc->getTracks()) {
        if (disc->isData(start) && track.start > start) start = track.start;
    }

    // Play audio
    if (disc->trackAt(start) && !disc->isData(start)) {

        seek(start);
        playStart = i32(start);
        playEnd = i32(std::min(end, disc->getLeadOut()));
        playing = true;

        // The first sector becomes current when it reaches the pickup
        head = playStart - 1;
        notification = Notification::STARTED;

    } else {

        notification = Notification::FAILED;
    }

    return STARTING | READING;
}

void
CdDrive::seek(isize lba)
{
    /* Short distances are covered by moving the lens. For all others, the sled
     * needs to be moved. The numbers are estimates.
     */
    auto distance = std::abs(lba - head);
    seekDelay = distance < 100 ? 1 : u8(std::min(10 + distance / 1000, isize(100)));
}

void
CdDrive::composePosition()
{
    if (!disc) return;

    u8 q[12];
    disc->composeQ(std::max(head, playStart), q);
    std::copy(q, q + 10, reply + 3);
}

}
