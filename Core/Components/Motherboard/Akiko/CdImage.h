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
#include "utl/abilities/Serializable.h"
#include <fstream>
#include <memory>
#include <vector>

namespace vamiga {

/* A CD image. The following formats are supported:
 *
 *     ISO : A single data track. The file contains the user data only (2048
 *           bytes per sector).
 *     BIN : A single data track. The file contains raw sectors (2352 bytes).
 *     CUE : A text file describing the tracks. The data is stored in one or more
 *           binary files, located in the same folder.
 *
 * All formats look the same from the outside: The disc is a sequence of raw
 * sectors. Everything that is missing in the file is computed on the fly.
 *
 * Sectors are addressed by their logical block address (LBA). LBA 0 is the
 * first sector of track 1. On the disc, this sector is located at 00:02:00
 * (minute, second, frame).
 *
 * The image is read-only. It is opened once and shared by all emulator
 * instances. Sectors are read when they are needed.
 */
class CdImage {

public:

    // Size of a raw sector
    static constexpr isize SECTOR_SIZE = 2352;

    // Sectors per second at single speed
    static constexpr isize SECTORS_PER_SEC = 75;

    // Distance between LBA 0 and time stamp 00:00:00
    static constexpr isize LEAD_IN = 2 * SECTORS_PER_SEC;

    struct Track {

        isize number;
        bool audio;
        isize start;            // LBA of the first sector (index 1)
        isize pregap = 0;       // Number of preceding sectors with index 0
    };

private:

    // A range of consecutive sectors with a common origin
    struct Extent {

        isize start;            // LBA of the first sector
        isize count;            // Number of sectors
        isize file;             // Index into 'files' or -1 for an empty range
        i64 offset;             // Location of the first sector in the file
        isize sectorSize;       // Bytes per sector in the file
        u8 mode;                // Sector mode (0 = audio)
    };

    struct File {

        fs::path path;
        std::ifstream stream;
        i64 size;
    };

    // Location of the image file
    fs::path path;

    // Files containing the sector data
    std::vector<File> files;

    // Disc layout
    std::vector<Track> tracks;
    std::vector<Extent> extents;
    isize leadOut = 0;


    //
    // Initializing
    //

public:

    // Opens an image. Throws an exception if the image can't be used.
    explicit CdImage(const fs::path &path);

    /* Checks whether a file is a disc image. Cue sheets and ISO files are
     * identified by their name. The contents of a BIN file is checked, because
     * many other programs use this extension, too.
     */
    static bool isCompatible(const fs::path &path);

    /* Serializes the disc of a CD drive. A snapshot contains the path of the
     * image, but not the image itself (see Amiga::snapshotPath). If the image
     * can't be opened when the snapshot is restored, the drive is left without a
     * disc. The path is not stored as a serialized string, because those are limited to 255 characters.
     */
    static void serialize(SerCounter &worker, std::shared_ptr<CdImage> &disc, class Amiga &amiga);
    static void serialize(SerWriter &worker, std::shared_ptr<CdImage> &disc, class Amiga &amiga);
    static void serialize(SerReader &worker, std::shared_ptr<CdImage> &disc, class Amiga &amiga);
    static void serialize(SerChecker &worker, std::shared_ptr<CdImage> &disc, class Amiga &amiga) { }
    static void serialize(SerResetter &worker, std::shared_ptr<CdImage> &disc, class Amiga &amiga) { }

private:

    void openBinary();
    void openCue();

    // Opens a file containing sector data and returns the index
    isize addFile(const fs::path &path);

    // Finds a file that is referenced in a CUE sheet
    fs::path locate(const string &name) const;


    //
    // Querying properties
    //

public:

    const fs::path &getPath() const { return path; }

    // Returns the paths of all files the image consists of
    std::vector<fs::path> getFiles() const;

    const std::vector<Track> &getTracks() const { return tracks; }

    // Returns the LBA of the lead-out area, which follows the last sector
    isize getLeadOut() const { return leadOut; }

    // Returns the track a sector belongs to or nullptr if there is none. The
    // pregap is part of the track it precedes.
    const Track *trackAt(isize lba) const;

    // Checks whether a sector is part of a data track
    bool isData(isize lba) const;


    //
    // Reading data
    //

public:

    // Reads a raw sector. Returns false if the sector can't be read.
    bool readSector(isize lba, u8 (&dst)[SECTOR_SIZE]);

    /* Composes the subcode data of a sector. Each byte carries one bit of the
     * eight channels P to W (P = bit 7). Channel P marks the pregaps. Channel Q
     * provides the current position (see composeQ). The other channels are not
     * part of the supported image formats and always zero.
     */
    static constexpr isize SUBCODE_SIZE = 96;
    void readSubcode(isize lba, u8 (&dst)[SUBCODE_SIZE]) const;

    /* Composes the contents of the Q channel:
     *
     *     0     : Control bits and mode ($01 = audio, $41 = data)
     *     1     : Track number (BCD)
     *     2     : Index (BCD)
     *     3 - 5 : Position inside the track (MSF). Counts down in a pregap.
     *     6     : Zero
     *     7 - 9 : Position on the disc (MSF)
     *     10,11 : Checksum
     */
    void composeQ(isize lba, u8 (&dst)[12]) const;

    /* Completes a data sector. Mode 1: Expects the user data at offset 16 and
     * computes the sync pattern, the header, the checksum, and the error
     * correction codes. Mode 2: Computes the sync pattern and the header.
     */
    static void encode(isize lba, u8 mode, u8 (&dst)[SECTOR_SIZE]);


    //
    // Converting time stamps
    //

public:

    static u8 bcd(isize value) { return u8(value / 10 << 4 | value % 10); }
    static isize fromBcd(u8 value) { return 10 * (value >> 4) + (value & 0xF); }

    // Translates between a sector count and minutes, seconds, and frames (BCD)
    static void toMsf(isize sectors, u8 *msf);
    static isize fromMsf(const u8 *msf);
};

}
