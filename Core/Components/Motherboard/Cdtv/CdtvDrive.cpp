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
CdtvDrive::reset()
{
    auto old = disc;
    *this = CdtvDrive();
    disc = old;

    // The disc has to be recognized again
    if (disc) spinUp = SPIN_UP_TIME;
}

void
CdtvDrive::setDisc(std::shared_ptr<CdImage> disc)
{
    this->disc = disc;
    stop();
    head = 0;

    // Report the removal of the old disc
    if (status & DISC) {

        status &= ~(DISC | MOTOR);
        statusChanged = true;
    }

    // It takes some time until the new disc is recognized
    spinUp = disc ? SPIN_UP_TIME : 0;
}

void
CdtvDrive::didLoad()
{
    // Eject the disc if the image was not found
    if (!disc) setDisc(nullptr);
}

CdDriveState
CdtvDrive::getState() const
{
    if (!disc) return CdDriveState::NO_DISC;
    if (playEnd) return paused ? CdDriveState::PAUSED : CdDriveState::PLAYING;
    return CdDriveState::IDLE;
}

void
CdtvDrive::pressMediaKey(MediaKey key)
{
    if (!hasDisc() || seeking || isReading()) return;

    switch (key) {

        case MediaKey::STOP:

            if (!playEnd) break;

            // The driver waits for the end of playback. If playback hasn't been
            // reported as started, an error makes it stop waiting.
            if ((status & PLAYING) && !statusChanged) statusChanged = true; else fail();
            stop();
            break;

        case MediaKey::PLAY:

            if (playEnd) {

                pause(!paused);
                break;
            }
            for (auto &track : disc->getTracks()) {

                if (!track.audio) continue;
                play(track.start, disc->getLeadOut());
                break;
            }
            break;

        case MediaKey::PREV:

            skipTrack(-1);
            break;

        case MediaKey::NEXT:

            skipTrack(1);
            break;

        default:
            break;
    }
}

void
CdtvDrive::skipTrack(isize delta)
{
    auto *current = playEnd ? disc->trackAt(head) : nullptr;
    if (!current) return;

    // If there is no other audio track, the current one starts again
    auto start = current->start;
    for (auto &track : disc->getTracks()) {
        if (track.audio && track.number == current->number + delta) start = track.start;
    }
    play(start, disc->getLeadOut());
}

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
    if (spinUp && --spinUp == 0) {

        status |= DISC;
        statusChanged = true;
    }

    frameClock += u32(CdImage::SECTORS_PER_SEC);
    if (frameClock < u32(linesPerSecond)) return false;
    frameClock -= u32(linesPerSecond);

    if (seekDelay) {

        // Report the end of a seek command
        if (--seekDelay == 0 && seeking) {

            seeking = false;
            status |= FINISHED;
            statusChanged = true;
        }

        // Report the start of playback
        if (seekDelay == 0 && playEnd) {

            status |= PLAYING;
            audioStatus = paused ? AUDIO_PAUSED : AUDIO_PLAYING;
            statusChanged = true;
        }

    } else if (readCount && !hasData()) {

        loadSector();

    } else if (playEnd && !paused) {

        advance();
    }
    return true;
}

void
CdtvDrive::loadSector()
{
    u8 sector[CdImage::SECTOR_SIZE];

    if (sectorSize < 2048 || !disc->isData(readNext) || !disc->readSector(readNext, sector)) {

        stop();
        fail();
        return;
    }

    // In mode 2, the user data is preceded by a subheader
    isize offset = 16;
    if (sectorSize == 2048 && sector[15] == 2) offset = 24;
    if (sectorSize == 2052 || sectorSize == 2340) offset = 12;

    std::copy_n(sector + offset, sectorSize, buffer);
    bufferLen = sectorSize;
    bufferPos = 0;

    head = readNext++;
    if (--readCount == 0) status |= FINISHED;
}

bool
CdtvDrive::readAudio(isize lba, u8 (&dst)[CdImage::SECTOR_SIZE])
{
    return disc && !disc->isData(lba) && disc->readSector(lba, dst);
}

void
CdtvDrive::play(isize start, isize end)
{
    stop();
    if (!hasDisc()) { fail(); return; }

    // Playback has to start in an audio track
    if (!disc->trackAt(start) || disc->isData(start)) {

        fail();
        audioStatus = AUDIO_ERROR;
        return;
    }

    seek(start);
    head = i32(start);
    playEnd = i32(std::clamp(end, start + 1, disc->getLeadOut()));
    status |= MOTOR;
}

void
CdtvDrive::playTrack(isize first, isize last)
{
    isize start = -1, end = 0;

    if (hasDisc()) {

        // By default, play until the end of the disc
        end = disc->getLeadOut();

        for (auto &track : disc->getTracks()) {

            if (track.number == first) start = track.start;
            if (track.number == last) end = track.start;
        }
    }
    play(start, end);
}

void
CdtvDrive::pause(bool value)
{
    paused = playEnd && value;
    if (status & PLAYING) audioStatus = paused ? AUDIO_PAUSED : AUDIO_PLAYING;
}

void
CdtvDrive::advance()
{
    if (head + 1 < playEnd && !disc->isData(head + 1)) { head++; return; }

    // Wait until the start of playback has been signaled
    if (statusChanged) return;

    stop();
    status |= FINISHED;
    statusChanged = true;
    audioStatus = AUDIO_COMPLETED;
}

void
CdtvDrive::stop()
{
    seekDelay = 0;
    seeking = false;
    readCount = 0;
    bufferLen = 0;
    bufferPos = 0;
    playEnd = 0;
    paused = false;
    audioStatus = AUDIO_NONE;
    status &= ~PLAYING;
}

void
CdtvDrive::seek(isize lba)
{
    /* Short distances are covered by moving the lens. For all others, the sled
     * needs to be moved. The numbers are estimates (see CdDrive::seek).
     */
    auto distance = std::abs(lba - head);
    seekDelay = distance < 100 ? 1 : u8(std::min(10 + distance / 1000, isize(100)));
}

void
CdtvDrive::putPosition(isize lba, bool msf, u8 *dst)
{
    if (msf) {

        // In contrast to the subcode data, the numbers are not BCD coded
        auto frames = lba + CdImage::LEAD_IN;
        dst[0] = u8(frames / (60 * CdImage::SECTORS_PER_SEC));
        dst[1] = u8(frames / CdImage::SECTORS_PER_SEC % 60);
        dst[2] = u8(frames % CdImage::SECTORS_PER_SEC);

    } else {

        dst[0] = BYTE2(lba);
        dst[1] = BYTE1(lba);
        dst[2] = BYTE0(lba);
    }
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

            // The driver waits for the end of playback
            if (status & PLAYING) statusChanged = true;

            stop();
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

            // Changing the error correction has no effect
            if (command[1] & 0x80) { status |= FINISHED; break; }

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

            sendPosition();
            break;

        case 0x88:  // Unknown

            send({ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 });
            break;

        case 0x8B:  // Pause, unpause

            pause(!(command[1] & 0x80));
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

            stop();
            if (!hasDisc()) { fail(); break; }

            seek(HI_HI_LO(command[2], command[3], command[4]));
            head = i32(HI_HI_LO(command[2], command[3], command[4]));
            seeking = true;
            status |= MOTOR;
            break;

        case 0x02:  // Read

            stop();
            if (!hasDisc()) { fail(); break; }

            readNext = i32(HI_HI_LO(command[1], command[2], command[3]));
            readCount = HI_LO(command[4], command[5]);
            seek(readNext);
            status |= MOTOR;
            break;

        case 0x09:  // Play (LSN)
        {
            isize start = HI_HI_LO(command[1], command[2], command[3]);
            isize count = HI_HI_LO(command[4], command[5], command[6]);

            play(start, start + count);
            break;
        }
        case 0x0A:  // Play (MSF)
        {
            // In contrast to the subcode data, the numbers are not BCD coded
            auto lba = [&](const u8 *p) {
                return (p[0] * 60 + p[1]) * CdImage::SECTORS_PER_SEC + p[2] - CdImage::LEAD_IN;
            };

            // If all positions are zero, playback is stopped. The drive reports
            // this as an error, which makes the driver finish the play request.
            if (std::all_of(command + 1, command + 7, [](u8 v) { return v == 0; })) {

                stop();
                fail();
                break;
            }
            play(lba(command + 1), lba(command + 4));
            break;
        }
        case 0x0B:  // Play (Track)

            // The index numbers are ignored, because images only contain index 1
            playTrack(command[1], command[3]);
            break;

        case 0x86:  // Capacity

            if (hasDisc()) {

                u8 pos[3];
                putPosition(disc->getLeadOut() - 1, false, pos);
                send({ pos[0], pos[1], pos[2], HI_BYTE(sectorSize), LO_BYTE(sectorSize) });

            } else {

                status |= ERR;
            }
            break;

        case 0x89:  // Disc info

            if (hasDisc()) sendDiscInfo();
            break;

        case 0x8A:  // TOC entry

            if (hasDisc()) sendTocEntry();
            break;

        default:

            status |= ERR;
            break;
    }
}

void
CdtvDrive::sendPosition()
{
    u8 q[12] = {}, abs[3] = {}, rel[3] = {};
    bool msf = command[1] & 0x02;

    if (hasDisc()) {

        disc->composeQ(head, q);
        auto *track = disc->trackAt(head);

        // The start of a track is located at time stamp 00:00:00
        putPosition(head, msf, abs);
        if (track) putPosition(head - track->start - (msf ? CdImage::LEAD_IN : 0), msf, rel);
    }

    send({ audioStatus, u8(q[0] << 4 | q[0] >> 4),
        u8(CdImage::fromBcd(q[1])), u8(CdImage::fromBcd(q[2])),
        0, abs[0], abs[1], abs[2],
        0, rel[0], rel[1], rel[2], 0 });
}

void
CdtvDrive::sendDiscInfo()
{
    auto &tracks = disc->getTracks();

    u8 pos[3];
    putPosition(disc->getLeadOut(), true, pos);
    send({ u8(tracks.front().number), u8(tracks.back().number), pos[0], pos[1], pos[2] });

    status |= MOTOR | FINISHED;
}

void
CdtvDrive::sendTocEntry()
{
    status |= MOTOR;

    for (auto &track : disc->getTracks()) {

        if (track.number != command[2]) continue;

        u8 pos[3];
        putPosition(track.start, command[1] & 0x02, pos);
        send({ 0, u8(track.audio ? 0x10 : 0x14), u8(track.number),
            u8(disc->getTracks().size()), 0, pos[0], pos[1], pos[2] });

        status |= FINISHED;
        return;
    }
}

}
