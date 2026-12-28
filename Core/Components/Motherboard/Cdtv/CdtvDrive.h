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
#include "KeyboardTypes.h"
#include <memory>
#include <utility>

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
 *     84 : Set mode          7        -     Sector size, error correction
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
 * A read command makes the drive deliver a sequence of sectors. Each sector is
 * put into a buffer, from where it is fetched by the DMA controller. If the
 * buffer is still in use, the drive waits. The selected sector size determines
 * which part of a raw sector is delivered:
 *
 *     2048 : User data
 *     2052 : Header and user data
 *     2336 : Everything behind the header
 *     2340 : Header and everything behind
 *
 * The drive also accepts 512 and 1024 bytes, but it is not known how sectors
 * are addressed then. Reading data in these modes is not supported.
 *
 * A play command makes the drive play a range of audio sectors. The status
 * changes when playback starts and when it ends. Data tracks can't be played. The
 * drive has a single pickup, which means that each command moving the pickup
 * stops the current operation.
 *
 * Command A3 selects who processes the media keys (stop, play, etc.). If the front
 * panel is enabled, the drive reacts to the keys and the Amiga doesn't see them.
 * Otherwise, the keys are sent to the Amiga like all other keys. The CD player in
 * the extended Rom disables the front panel, most games don't. How the real drive
 * reacts to the keys is not documented. The emulated behavior is an assumption:
 *
 *     Stop           : Stops playback
 *     Play           : Pauses or resumes playback. If no audio is played, playback
 *                      starts with the first audio track.
 *     Previous, next : Changes the track while audio is played
 *     Rewind, fast forward : No effect
 *
 * Reading data is never interrupted.
 */
class CdtvDrive {

public:

    // Size of the longest command and the longest reply
    static constexpr isize MAX_COMMAND = 7;
    static constexpr isize MAX_REPLY = 14;

    // Size of the largest sector
    static constexpr isize MAX_SECTOR = 2340;

    // Number of scanlines until a newly inserted disc is recognized
    static constexpr u16 SPIN_UP_TIME = 2 * 15625;

    // Status flags
    static constexpr u8 READY           = 0x01;
    static constexpr u8 PLAYING         = 0x04;
    static constexpr u8 FINISHED        = 0x08;
    static constexpr u8 ERR             = 0x10;
    static constexpr u8 MOTOR           = 0x20;
    static constexpr u8 DISC            = 0x40;

    // Audio status codes
    static constexpr u8 AUDIO_PLAYING   = 0x11;
    static constexpr u8 AUDIO_PAUSED    = 0x12;
    static constexpr u8 AUDIO_COMPLETED = 0x13;
    static constexpr u8 AUDIO_ERROR     = 0x14;
    static constexpr u8 AUDIO_NONE      = 0x15;

private:

    // The inserted disc (shared with the run-ahead instance)
    std::shared_ptr<CdImage> disc;

    // Number of scanlines until the disc is recognized
    u16 spinUp = 0;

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

    // Clock generating the sector rate, which equals the rate of subcode frames
    u32 frameClock = 0;

    // The most recent pickup position
    i32 head = 0;

    // Number of frames that pass by until a seek operation is finished
    u8 seekDelay = 0;

    // Indicates whether a seek command is being processed
    bool seeking = false;

    // Reading data: The next sector and the number of remaining sectors
    i32 readNext = 0;
    u16 readCount = 0;

    // The sector buffer
    u8 buffer[MAX_SECTOR] = {};
    u16 bufferLen = 0;
    u16 bufferPos = 0;

    // Playing audio: The first sector that is not played (0 = off)
    i32 playEnd = 0;
    bool paused = false;
    u8 audioStatus = AUDIO_NONE;

public:

    template <class T>
    void serialize(T& worker, class Amiga &amiga)
    {
        worker

        << spinUp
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
        << frameClock
        << head
        << seekDelay
        << seeking
        << readNext
        << readCount
        << buffer
        << bufferLen
        << bufferPos
        << playEnd
        << paused
        << audioStatus;

        CdImage::serialize(worker, disc, amiga);
    }

    // Resets the drive. The disc remains inserted.
    void reset();


    //
    // Handling discs
    //

    // Returns the inserted disc or nullptr
    const CdImage *getDisc() const { return disc.get(); }

    // Inserts a disc (nullptr = eject)
    void setDisc(std::shared_ptr<CdImage> disc);

    // Continues with a copy of the inserted disc. The drive doesn't notice.
    void switchDisc(std::shared_ptr<CdImage> copy) { disc = copy; }

    // Called after a snapshot has been restored
    void didLoad();


    //
    // Analyzing
    //

    // The activity display is lit while data is read
    bool getLED() const { return isReading(); }

    // Checks whether a read command is being processed
    bool isReading() const { return readCount || hasData(); }

    // Returns the current activity (reading data is reported by the DMAC)
    CdDriveState getState() const;

    // Returns the most recent pickup position
    isize getHead() const { return head; }

    u8 getStatus() const { return status; }
    isize getSectorSize() const { return sectorSize; }
    bool frontPanelEnabled() const { return frontPanel; }


    //
    // Processing media keys
    //

    // Called if a media key is pressed while the front panel is enabled
    void pressMediaKey(MediaKey key);

private:

    // Plays the previous or the next track
    void skipTrack(isize delta);


    //
    // Communicating with the driver
    //

public:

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

    // Checks whether the sector buffer contains data
    bool hasData() const { return bufferPos < bufferLen; }

    // Fetches the next byte from the sector buffer
    u8 readData() { assert(hasData()); return buffer[bufferPos++]; }

    /* Returns the audio sector the pickup is located at or -1 if no audio is
     * played. While playback is paused, the drive stays at the same position.
     */
    isize currentAudioSector() const { return status & PLAYING ? head : -1; }
    bool isPaused() const { return paused; }

    // Reads an audio sector
    bool readAudio(isize lba, u8 (&dst)[CdImage::SECTOR_SIZE]);

    // Returns the number of scanlines that have passed since the last sector
    double scanlinesSinceSector() const { return double(frameClock) / double(CdImage::SECTORS_PER_SEC); }

    /* Turns the disc. This function is called once per scanline. Returns true
     * if a new subcode frame starts.
     */
    bool spin(isize linesPerSecond);

private:

    // Checks whether a disc is ready to be used
    bool hasDisc() const { return disc && !spinUp; }

    // Reads the next sector into the buffer
    void loadSector();

    // Plays the sectors from 'start' to 'end' - 1
    void play(isize start, isize end);
    void playTrack(isize first, isize last);

    // Pauses or resumes playback
    void pause(bool value);

    // Proceeds to the next audio sector
    void advance();

    // Aborts the current operation
    void stop();

    // Determines the time to move the pickup
    void seek(isize lba);

    // Writes a disc position into a reply (as LBA or as minute, second, frame)
    static void putPosition(isize lba, bool msf, u8 *dst);

    // Returns the length of a command (1 = unknown command)
    static isize expectedLen(u8 cmd);

    // Executes the current command
    void execute();

    // Makes a reply available
    void send(std::initializer_list<u8> bytes);

    // Compose the replies to commands 87, 89, and 8A
    void sendPosition();
    void sendDiscInfo();
    void sendTocEntry();

    // Called if a command can't be executed
    void fail();
};

}
