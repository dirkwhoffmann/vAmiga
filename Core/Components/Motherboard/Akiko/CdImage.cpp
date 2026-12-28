// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "CdImage.h"
#include "Amiga.h"
#include "utl/io.h"
#include <algorithm>
#include <cstring>
#include <sstream>

namespace vamiga {

using utl::IOError;

// All data sectors start with this pattern
static constexpr u8 syncPattern[12] = { 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0 };

static string
lowercased(string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return s;
}

CdImage::CdImage(const fs::path &path) : path(path)
{
    if (!fs::exists(path)) throw IOError(IOError::FILE_NOT_FOUND, path);
    if (fs::is_directory(path)) throw IOError(IOError::FILE_IS_DIRECTORY, path);

    if (lowercased(path.extension().string()) == ".cue") openCue(); else openBinary();
}

bool
CdImage::isCompatible(const fs::path &path)
{
    auto suffix = lowercased(path.extension().string());

    if (suffix == ".cue" || suffix == ".iso") return !fs::is_directory(path);
    if (suffix != ".bin") return false;

    try { CdImage image(path); return true; } catch (std::exception &) { return false; }
}

void
CdImage::serialize(SerCounter &worker, std::shared_ptr<CdImage> &disc, Amiga &amiga)
{
    worker.count += 8 + (disc ? isize(amiga.snapshotPath(disc->getPath()).size()) : 0);
}

void
CdImage::serialize(SerWriter &worker, std::shared_ptr<CdImage> &disc, Amiga &amiga)
{
    auto path = disc ? amiga.snapshotPath(disc->getPath()) : "";

    i64 len = i64(path.size());
    worker << len;
    std::memcpy(worker.ptr, path.data(), path.size());
    worker.ptr += len;
}

void
CdImage::serialize(SerReader &worker, std::shared_ptr<CdImage> &disc, Amiga &amiga)
{
    i64 len;
    worker << len;
    auto path = amiga.resolveSnapshotPath(string((const char *)worker.ptr, size_t(len)));
    worker.ptr += len;

    // Keep the disc if it is the same
    if (disc && disc->getPath() == path) return;

    disc = nullptr;
    if (path.empty()) return;

    // If the image can't be opened, the drive is left without a disc
    try { disc = std::make_shared<CdImage>(path); } catch (std::exception &) { }
}

std::vector<fs::path>
CdImage::getFiles() const
{
    std::vector<fs::path> result = { path };
    for (auto &file : files) result.push_back(file.path);
    return result;
}

void
CdImage::openBinary()
{
    addFile(path);
    auto &file = files[0];

    u8 header[16] = {};
    file.stream.read((char *)header, sizeof(header));
    file.stream.clear();

    // The primary volume descriptor of an ISO 9660 file system is in sector 16
    char id[5] = {};
    file.stream.seekg(16 * 2048 + 1);
    file.stream.read(id, sizeof(id));
    file.stream.clear();

    isize sectorSize;
    u8 mode = 1;

    if (std::memcmp(header, syncPattern, sizeof(syncPattern)) == 0) {

        sectorSize = SECTOR_SIZE;
        mode = header[15];

    } else if (std::memcmp(id, "CD001", sizeof(id)) == 0) {

        sectorSize = 2048;

    } else {

        throw IOError(IOError::FILE_TYPE_UNSUPPORTED, path);
    }

    leadOut = isize(file.size / sectorSize);
    tracks.push_back({ .number = 1, .audio = false, .start = 0 });
    extents.push_back({ 0, leadOut, 0, 0, sectorSize, mode });
}

void
CdImage::openCue()
{
    // Track description as given in the CUE sheet (all times in sectors)
    struct Entry {

        isize number;
        isize file;
        isize sectorSize;
        u8 mode;
        isize pregap = 0;       // Sectors that are not part of the file
        isize postgap = 0;
        isize index0 = -1;      // Positions in the file
        isize index1 = -1;
    };

    std::vector<Entry> entries;
    isize lineNr = 0;

    auto fail = [&]() {

        throw IOError(IOError::FILE_INVALID_DATA,
                      path.string() + " (line " + std::to_string(lineNr) + ")");
    };
    auto parseTime = [&](const string &s) {

        int m, sec, f;
        if (std::sscanf(s.c_str(), "%d:%d:%d", &m, &sec, &f) != 3) fail();
        if (m < 0 || m > 99 || sec < 0 || sec > 59 || f < 0 || f > 74) fail();
        return isize((m * 60 + sec) * SECTORS_PER_SEC + f);
    };

    std::ifstream sheet(path);
    if (!sheet) throw IOError(IOError::FILE_CANT_READ, path);

    for (string line; std::getline(sheet, line);) {

        lineNr++;

        // Skip the byte order mark which some programs write
        if (lineNr == 1 && line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);

        std::istringstream ss(line);
        string cmd, arg;
        ss >> cmd;
        cmd = lowercased(cmd);

        if (cmd == "file") {

            // The name is enclosed in quotes if it contains spaces
            string type;
            ss >> std::ws;
            if (ss.peek() == '"') {
                ss.get();
                std::getline(ss, arg, '"');
            } else {
                ss >> arg;
            }
            ss >> type;

            // Other types refer to compressed audio or sound files
            if (lowercased(type) != "binary") {
                throw IOError(IOError::FILE_TYPE_UNSUPPORTED, arg);
            }
            addFile(locate(arg));

        } else if (cmd == "track") {

            isize number = 0;
            ss >> number >> arg;
            arg = lowercased(arg);

            Entry entry { .number = number, .file = isize(files.size()) - 1 };

            if (arg == "audio")             { entry.mode = 0; entry.sectorSize = 2352; }
            else if (arg == "mode1/2048")   { entry.mode = 1; entry.sectorSize = 2048; }
            else if (arg == "mode1/2352")   { entry.mode = 1; entry.sectorSize = 2352; }
            else if (arg == "mode2/2336")   { entry.mode = 2; entry.sectorSize = 2336; }
            else if (arg == "mode2/2352")   { entry.mode = 2; entry.sectorSize = 2352; }
            else fail();

            // Tracks are numbered consecutively
            if (files.empty() || number > 99 || number != isize(entries.size()) + 1) fail();
            entries.push_back(entry);

        } else if (cmd == "index") {

            isize number = -1;
            ss >> number >> arg;
            if (entries.empty() || number < 0) fail();

            if (number == 0) entries.back().index0 = parseTime(arg);
            if (number == 1) entries.back().index1 = parseTime(arg);

        } else if (cmd == "pregap" || cmd == "postgap") {

            ss >> arg;
            if (entries.empty()) fail();

            auto &gap = cmd == "pregap" ? entries.back().pregap : entries.back().postgap;
            gap = parseTime(arg);
        }
    }

    if (entries.empty()) fail();

    // Compute the disc layout
    isize lba = 0;
    i64 offset = 0;

    for (usize i = 0; i < entries.size(); i++) {

        auto &entry = entries[i];
        bool firstInFile = i == 0 || entries[i - 1].file != entry.file;
        bool lastInFile = i + 1 == entries.size() || entries[i + 1].file != entry.file;

        // Determine the first sector in the file
        if (firstInFile) offset = 0;
        auto begin = firstInFile ? 0 : entry.index0 >= 0 ? entry.index0 : entry.index1;

        // Determine the number of sectors in the file
        isize count;
        if (lastInFile) {
            count = isize((files[entry.file].size - offset) / entry.sectorSize);
        } else {
            auto &next = entries[i + 1];
            count = (next.index0 >= 0 ? next.index0 : next.index1) - begin;
        }

        if (entry.index1 < begin || count <= entry.index1 - begin ||
            offset + count * entry.sectorSize > files[entry.file].size) {

            throw IOError(IOError::FILE_INVALID_DATA, path);
        }

        // LBA 0 is the first sector following the pregap of the first track
        auto gap = entry.pregap + entry.index1 - begin;
        if (i == 0) lba = -gap;

        tracks.push_back({ entry.number, entry.mode == 0, lba + gap, gap });

        if (entry.pregap) {
            extents.push_back({ lba, entry.pregap, -1, 0, entry.sectorSize, entry.mode });
            lba += entry.pregap;
        }
        extents.push_back({ lba, count, entry.file, offset, entry.sectorSize, entry.mode });
        lba += count;
        offset += count * entry.sectorSize;

        if (entry.postgap) {
            extents.push_back({ lba, entry.postgap, -1, 0, entry.sectorSize, entry.mode });
            lba += entry.postgap;
        }
    }

    leadOut = lba;
}

isize
CdImage::addFile(const fs::path &path)
{
    if (!fs::is_regular_file(path)) throw IOError(IOError::FILE_NOT_FOUND, path);

    File file { path, std::ifstream(path, std::ios::binary), i64(fs::file_size(path)) };
    if (!file.stream) throw IOError(IOError::FILE_CANT_READ, path);

    files.push_back(std::move(file));
    return isize(files.size()) - 1;
}

fs::path
CdImage::locate(const string &name) const
{
    auto folder = path.parent_path();

    if (fs::is_regular_file(folder / name)) return folder / name;

    // Ignore the folder, because it refers to the computer that created the image
    auto pos = name.find_last_of("/\\");
    auto file = lowercased(pos == string::npos ? name : name.substr(pos + 1));

    // Ignore upper and lower case
    std::error_code ec;
    for (const auto &it : fs::directory_iterator(folder.empty() ? "." : folder, ec)) {
        if (lowercased(it.path().filename().string()) == file) return it.path();
    }

    throw IOError(IOError::FILE_NOT_FOUND, folder / name);
}

const CdImage::Track *
CdImage::trackAt(isize lba) const
{
    if (lba < 0 || lba >= leadOut) return nullptr;

    const Track *result = nullptr;
    for (auto &track : tracks) if (track.start - track.pregap <= lba) result = &track;
    return result;
}

bool
CdImage::isData(isize lba) const
{
    auto *track = trackAt(lba);
    return track && !track->audio;
}

bool
CdImage::readSector(isize lba, u8 (&dst)[SECTOR_SIZE])
{
    for (auto &extent : extents) {

        if (lba < extent.start || lba >= extent.start + extent.count) continue;

        std::memset(dst, 0, sizeof(dst));

        // Raw sectors are stored as is. In all others, the first bytes are missing.
        auto size = extent.sectorSize;
        auto raw = size == SECTOR_SIZE;

        if (extent.file >= 0) {

            auto &stream = files[extent.file].stream;
            stream.clear();
            stream.seekg(extent.offset + (lba - extent.start) * size);
            if (!stream.read((char *)dst + (raw ? 0 : 16), size)) return false;
        }

        // Add the missing parts
        if (extent.mode && (!raw || extent.file < 0)) encode(lba, extent.mode, dst);
        return true;
    }

    return false;
}

void
CdImage::composeQ(isize lba, u8 (&dst)[12]) const
{
    std::memset(dst, 0, sizeof(dst));

    if (auto *track = trackAt(lba)) {

        auto pos = lba - track->start;

        dst[0] = track->audio ? 0x01 : 0x41;
        dst[1] = bcd(track->number);
        dst[2] = bcd(pos >= 0 ? 1 : 0);
        toMsf(pos >= 0 ? pos : -1 - pos, dst + 3);
        toMsf(lba + LEAD_IN, dst + 7);
    }

    // Checksum (CRC-16 with generator polynomial 0x1021, inverted)
    u16 crc = 0;
    for (isize i = 0; i < 10; i++) {

        crc ^= u16(dst[i] << 8);
        for (isize j = 0; j < 8; j++) crc = u16(crc << 1 ^ (crc & 0x8000 ? 0x1021 : 0));
    }
    dst[10] = u8(~crc >> 8);
    dst[11] = u8(~crc);
}

void
CdImage::readSubcode(isize lba, u8 (&dst)[SUBCODE_SIZE]) const
{
    u8 q[12];
    composeQ(lba, q);

    // Index 0 indicates a pregap
    u8 p = q[1] && !q[2] ? 0x80 : 0;

    for (isize i = 0; i < SUBCODE_SIZE; i++) {
        dst[i] = u8(p | (q[i / 8] << (i % 8) & 0x80) >> 1);
    }
}

void
CdImage::encode(isize lba, u8 mode, u8 (&dst)[SECTOR_SIZE])
{
    std::copy(std::begin(syncPattern), std::end(syncPattern), dst);
    toMsf(lba + LEAD_IN, dst + 12);
    dst[15] = mode;

    if (mode != 1) return;

    // Checksum (32-bit CRC with generator polynomial 0x8001801B, LSB first)
    u32 crc = 0;
    for (isize i = 0; i < 2064; i++) {

        crc ^= dst[i];
        for (isize j = 0; j < 8; j++) crc = (crc >> 1) ^ (crc & 1 ? 0xD8018001 : 0);
    }
    for (isize i = 0; i < 4; i++) dst[2064 + i] = u8(crc >> (8 * i));

    // Reserved area
    std::memset(dst + 2068, 0, 8);

    /* Error correction codes. A code word consists of 'len' data bytes and two
     * parity bytes. The parity bytes are chosen such that the sum of all bytes
     * is 0, as well as the sum of all bytes weighted by descending powers of 2.
     * All computations are carried out in GF(256).
     */
    auto times2 = [](u8 x) { return u8(x << 1 ^ (x & 0x80 ? 0x1D : 0)); };

    auto parity = [&](auto &&position, isize len, u8 *p1, u8 *p0) {

        u8 sum = 0, weighted = 0;
        for (isize i = 0; i < len; i++) {

            auto value = dst[12 + position(i)];
            sum ^= value;
            weighted = times2(weighted) ^ value;
        }
        weighted = times2(times2(weighted));

        // Divide by 3 (multiply by the inverse element)
        u8 dividend = sum ^ weighted, quotient = 0;
        for (isize mask = 0x80; mask; mask >>= 1) {
            quotient = times2(quotient) ^ (0xF4 & mask ? dividend : 0);
        }

        *p1 = quotient;
        *p0 = quotient ^ sum;
    };

    // P parity (columns)
    for (isize n = 0; n < 86; n++) {
        parity([n](isize i) { return n + 86 * i; }, 24, dst + 2076 + n, dst + 2162 + n);
    }

    // Q parity (diagonals, covering the P parity as well)
    for (isize n = 0; n < 52; n++) {
        parity([n](isize i) { return (44 * i + 43 * (n / 2)) % 1118 * 2 + (n & 1); },
               43, dst + 2248 + n, dst + 2300 + n);
    }
}

void
CdImage::toMsf(isize sectors, u8 *msf)
{
    msf[0] = bcd(sectors / SECTORS_PER_SEC / 60);
    msf[1] = bcd(sectors / SECTORS_PER_SEC % 60);
    msf[2] = bcd(sectors % SECTORS_PER_SEC);
}

isize
CdImage::fromMsf(const u8 *msf)
{
    return (fromBcd(msf[0]) * 60 + fromBcd(msf[1])) * SECTORS_PER_SEC + fromBcd(msf[2]);
}

}
