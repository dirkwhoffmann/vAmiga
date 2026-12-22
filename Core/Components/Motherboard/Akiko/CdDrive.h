// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "CdDriveTypes.h"
#include "CdImage.h"
#include "Serializable.h"
#include <memory>

namespace vamiga {

/* The CD-ROM drive of the CD32 (Chinon O-658).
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
 *     7 : Info          1       20        Disc state (as in 0A) and firmware version
 *
 * The drive accepts no command while a command is executed or a reply is
 * pending.
 *
 * Command 4 positions the pickup. If the start position is located in front of
 * the first track, the drive reads the table of contents. Otherwise, it either
 * reads data or plays audio.
 *
 * Some messages are sent without being asked for. They have the same format as
 * replies:
 *
 *     0A : A disc has been inserted (1) or removed (0)
 *     04 : Playback has started, ended, or failed
 *     06 : An entry of the table of contents
 */
class CdDrive {

public:

    // Size of the longest command and the longest reply (with checksum)
    static constexpr isize MAX_COMMAND = 13;
    static constexpr isize MAX_REPLY = 21;

    // Status and error codes
    static constexpr u8 LID_CLOSED      = 0x01;
    static constexpr u8 READING         = 0x02;
    static constexpr u8 PLAYING         = 0x08;
    static constexpr u8 STARTING        = 0x40;
    static constexpr u8 ERR             = 0x80;
    static constexpr u8 ERR_COMMAND     = 0x80;
    static constexpr u8 ERR_CHECKSUM    = 0x88;
    static constexpr u8 ERR_NO_DISC     = 0xF8;

    // Number of scanlines until a newly inserted disc is recognized
    static constexpr u16 SPIN_UP_TIME   = 2 * 15625;

    // Number of times each entry of the table of contents is sent
    static constexpr isize TOC_REPEAT   = 3;

private:

    enum class Notification : u8 { NONE, STARTED, ENDED, FAILED };

    // The inserted disc (shared with the run-ahead instance)
    std::shared_ptr<CdImage> disc;

    // Number of scanlines until the disc is recognized
    u16 spinUp = 0;

    // The presence of a disc as reported to the host
    bool discReported = false;

    // Current speed (1 or 2) and the clock generating the sector rate
    u8 speed = 1;
    u32 sectorClock = 0;

    // The most recent pickup position
    i32 head = 0;

    // Number of sectors that pass by until a seek operation is finished
    u8 seekDelay = 0;

    // Reading data: The first sector (-1 = off)
    i32 readStart = -1;

    // Reading the table of contents: Number of the next message (-1 = off)
    i16 tocCounter = -1;
    bool tocDue = false;

    // Playing audio
    bool playing = false;
    bool paused = false;
    i32 playStart = 0;
    i32 playEnd = 0;
    Notification notification = Notification::NONE;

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

        << spinUp
        << discReported
        << speed
        << sectorClock
        << head
        << seekDelay
        << readStart
        << tocCounter
        << tocDue
        << playing
        << paused
        << playStart
        << playEnd
        << notification
        << ready
        << led
        << command
        << commandLen
        << reply
        << replyLen
        << replyPos;

        serializeDisc(worker);
    }

private:

    /* A snapshot contains the path of the image, but not the image itself. If
     * the image can't be opened when the snapshot is restored, the drive is
     * left without a disc. The path is not stored as a serialized string,
     * because those are limited to 255 characters.
     */
    void serializeDisc(SerCounter &worker);
    void serializeDisc(SerWriter &worker);
    void serializeDisc(SerReader &worker);
    void serializeDisc(SerChecker &worker) { }
    void serializeDisc(SerResetter &worker) { }

public:

    // Resets the drive. The disc remains inserted.
    void reset();


    //
    // Handling discs
    //

    // Returns the inserted disc or nullptr
    const CdImage *getDisc() const { return disc.get(); }

    // Inserts a disc (nullptr = eject)
    void setDisc(std::shared_ptr<CdImage> disc);

private:

    // Checks whether a disc is ready to be used
    bool hasDisc() const { return disc && !spinUp; }


    //
    // Communicating with Akiko
    //

public:

    bool getLED() const { return led; }

    // Returns the current activity (reading data is reported by Akiko)
    CdDriveState getState() const;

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

    /* Moves the disc. This function is called once per scanline. Returns true
     * if the pickup has reached the end of a sector.
     */
    bool spin(isize linesPerSecond);

    // Returns the number of sectors passing by in a second
    isize sectorsPerSecond() const { return CdImage::SECTORS_PER_SEC * speed; }

    // Returns the number of scanlines that have passed since the last sector
    double scanlinesSinceSector() const { return double(sectorClock) / double(sectorsPerSecond()); }

    /* Returns the audio sector the pickup is located at or -1 if no audio is
     * played. While playback is paused, the drive stays at the same position.
     */
    isize currentAudioSector() const;
    bool isPaused() const { return paused; }

    // Reads an audio sector. Data tracks are silent.
    bool readAudio(isize lba, u8 (&dst)[CdImage::SECTOR_SIZE]);

    // Returns the most recent pickup position
    isize getHead() const { return head; }

    // Returns the pickup position or the location it is moving to for playback
    isize getPosition() const { return playing ? std::max(head, playStart) : head; }

    /* Reads a data sector. The number is relative to the start position. Returns
     * false if the drive is not reading data or the sector is not readable.
     */
    bool readSector(isize nr, u8 (&dst)[CdImage::SECTOR_SIZE]);

private:

    // Attaches the checksum to a reply and makes it available
    void send(isize len);

    // Sends an unsolicited message if there is something to report
    void sendMessage();

    // Composes the next message carrying an entry of the table of contents
    void composeTocEntry();

    // Returns the length of the current command without checksum (0 = invalid)
    isize expectedLen() const;

    // Checks whether the command is ready to be executed
    bool commandComplete() const;

    // Composes the reply to the current command. Returns the length.
    isize processCommand();

    // Processes command 4 and returns the status
    u8 processMulti();

    // Determines the time to move the pickup
    void seek(isize lba);

    // Composes the reply to command 6
    void composePosition();
};

}
