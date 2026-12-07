// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "rvconfig.h"
#include "rvbase.h"
#include "Images/HDF/HDFLayout.h"
#include "Devices/DeviceError.h"
#include "Devices/LinearDevice.h"
#include "utl/support.h"
#include <cstring>
#include <algorithm>

namespace retro::vault {

HDFLayout::HDFLayout(const LinearDevice &device) : bytes(device.size())
{
    reader = [&device](isize nr, u8 *dst) {

        auto offset = nr * bsize;
        if (nr < 0 || offset + bsize > device.size()) return false;

        device.read(dst, offset, bsize);
        return true;
    };
}

u8 *
HDFLayout::seek(isize nr) const
{
    if (nr < 0 || bsize * (nr + 1) > bytes) return nullptr;

    if (auto it = blocks.find(nr); it != blocks.end()) return it->second.data();

    std::array<u8, bsize> block;
    if (!reader(nr, block.data())) return nullptr;

    return blocks.emplace(nr, block).first->second.data();
}

bool
HDFLayout::isRB(const u8 *ptr) const
{
    return ptr && R32BE(ptr) == 2 && R32BE(ptr + bsize - 4) == 1;
}

optional<isize>
HDFLayout::seekRB() const
{
    /* A file system keeps its root block at (numReserved + highKey) / 2
     * with highKey being the last used block. It cannot use more blocks than
     * the image has, so the root block cannot lie past the middle. If a HDF
     * contais a file systems that falls short of filling the  entire image,
     * the root block might be located below. We therefore seeks the root block
     * in a limited range around the expected position.
     */
    constexpr isize numReserved = 2;
    constexpr isize slack = 32;

    const isize middle = (numReserved + bytes / bsize - 1) / 2;

    for (isize nr = std::max(isize(0), middle - slack); nr <= middle; nr++) {
        if (isRB(seek(nr))) return nr;
    }

    return { };
}

u8 *
HDFLayout::seekRDB() const
{
    // The rigid disk block must be among the first 16 blocks
    for (isize i = 0; i < 16; i++) {
        if (auto p = seek(i); p) {
            if (strcmp((const char *)p, "RDSK") == 0) return p;
        }
    }
    return nullptr;
}

u8 *
HDFLayout::seekPB(isize nr) const
{
    u8 *result = nullptr;

    // Go to the rigid disk block
    if (auto rdb = seekRDB(); rdb) {

        // Go to the first partition block
        result = seek(R32BE(rdb + 28));

        // Traverse the linked list
        for (isize i = 0; i < nr && result; i++) {
            result = seek(R32BE(result + 16));
        }

        // Make sure the reached block is a partition block
        if (result && strcmp((const char *)result, "PART")) result = nullptr;
    }

    return result;
}

u8 *
HDFLayout::seekFSH(isize nr) const
{
    u8 *result = nullptr;

    // Go to the rigid disk block
    if (auto rdb = seekRDB(); rdb) {

        // Go to the first file system header block
        result = seek(R32BE(rdb + 32));

        // Traverse the linked list
        for (isize i = 0; i < nr && result; i++) {
            result = seek(R32BE(result + 16));
        }

        // Make sure the reached block is a file system header block
        if (result && strcmp((const char *)result, "FSHD")) result = nullptr;
    }

    return result;
}

isize
HDFLayout::predictNumBlocks() const
{
    isize numReserved = 2;
    isize highKey = 0;

    auto match = [&]() {
        return isRB(seek((numReserved + highKey) / 2));
    };

    if (auto root = seekRB(); root) {

        // Predict block count by analyzing the file size
        highKey = bytes / bsize - 1;
        if (match()) return highKey + 1;

        // Predict block count by assuming a 32 sector standard geometry
        highKey = 32 * (bytes / (32 * bsize)) - 1;
        if (match()) return highKey + 1;

        // Predict by faking the numbers to fit
        highKey = 2 * *root - numReserved;
        if (match()) return highKey + 1;

        fatalError;
    }

    // No root
    return bytes / bsize;
}

GeometryDescriptor
HDFLayout::getGeometryDescriptor() const
{
    GeometryDescriptor result;

    if (auto rdb = seekRDB(); rdb) {

        // Read the information from the rigid disk block
        result.cylinders    = R32BE(rdb + 64);
        result.sectors      = R32BE(rdb + 68);
        result.heads        = R32BE(rdb + 72);
        result.bsize        = R32BE(rdb + 16);

    } else {

        // Predict the number of blocks
        auto numBlocks = predictNumBlocks();

        // Predict the drive geometry
        auto geometries = GeometryDescriptor::driveGeometries(numBlocks, result.bsize);

        // Use the first match by default
        if (geometries.size()) result = geometries.front();
    }

    return result;
}

PartitionDescriptor
HDFLayout::getPartitionDescriptor(isize nr) const
{
    PartitionDescriptor result;

    if (auto pb = seekPB(nr); pb) {

        // Extract information from the partition block
        result.name           = utl::createStr(pb + 37, 31);
        result.flags          = R32BE(pb + 20);
        result.sizeBlock      = R32BE(pb + 132);
        result.heads          = R32BE(pb + 140);
        result.sectors        = R32BE(pb + 148);
        result.reserved       = R32BE(pb + 152);
        result.interleave     = R32BE(pb + 160);
        result.lowCyl         = R32BE(pb + 164);
        result.highCyl        = R32BE(pb + 168);
        result.numBuffers     = R32BE(pb + 172);
        result.bufMemType     = R32BE(pb + 176);
        result.maxTransfer    = R32BE(pb + 180);
        result.mask           = R32BE(pb + 184);
        result.bootPri        = R32BE(pb + 188);
        result.dosType        = R32BE(pb + 192);

    } else {

        assert(nr == 0);

        // Add a default partition spanning the entire disk
        auto geo = getGeometryDescriptor();
        result = PartitionDescriptor(geo);

        // Make the first partition bootable
        result.flags |= 1;
    }

    return result;
}

std::vector<PartitionDescriptor>
HDFLayout::getPartitionDescriptors() const
{
    std::vector<PartitionDescriptor> result;

    // Add the first partition (which always exists)
    result.push_back(getPartitionDescriptor(0));

    // Add other partitions (if any)
    for (isize i = 1; i < 16 && seekPB(i); i++) {
        result.push_back(getPartitionDescriptor(i));
    }

    return result;
}

DriverDescriptor
HDFLayout::getDriverDescriptor(isize nr) const
{
    DriverDescriptor result;

    if (auto fsh = seekFSH(nr); fsh) {

        // Extract information from the file system header block
        result.dosType      = R32BE(fsh + 32);
        result.dosVersion   = R32BE(fsh + 36);
        result.patchFlags   = R32BE(fsh + 40);

        // Traverse the seglist
        auto lsegRef = R32BE(fsh + 72);

        for (isize i = 0; lsegRef != u32(-1); i++) {

            auto lsegBlock = seek(lsegRef);

            if (!lsegBlock || strcmp((const char *)lsegBlock, "LSEG")) {
                throw DeviceError(DeviceError::HDR_CORRUPTED_LSEG);
            }
            if (i >= 1024) {
                throw DeviceError(DeviceError::HDR_CORRUPTED_LSEG);
            }

            result.blocks.push_back(lsegRef);
            lsegRef = R32BE(lsegBlock + 16);
        }
    }

    return result;
}

std::vector<DriverDescriptor>
HDFLayout::getDriverDescriptors() const
{
    std::vector<DriverDescriptor> result;

    for (isize i = 0; i < 16 && seekFSH(i); i++) {
        result.push_back(getDriverDescriptor(i));
    }

    return result;
}

optional<string>
HDFLayout::rdbString(isize offset, isize len) const
{
    if (auto rdb = seekRDB(); rdb) {
        return utl::createStr(rdb + offset, len);
    }

    return { };
}

std::vector<u8>
HDFLayout::makeRDB(const GeometryDescriptor &disk,
                   isize numBlocks,
                   const PartitionDescriptor &part,
                   const string &driveName,
                   const std::array<string, 3> &strings)
{
    assert(numBlocks >= 2);
    assert(disk.bsize == bsize);

    std::vector<u8> result(numBlocks * bsize, 0);

    auto rdb = result.data();
    auto pb = result.data() + bsize;

    auto put = [](u8 *block, isize nr, u32 value) { W32BE(block + 4 * nr, value); };

    auto putString = [](u8 *dst, const string &str, isize len) {
        for (isize i = 0; i < len; i++) dst[i] = i < isize(str.size()) ? u8(str[i]) : ' ';
    };

    // Makes the longwords of a block sum up to zero
    auto checksum = [&](u8 *block) {
        u32 sum = 0;
        for (isize i = 0; i < 64; i++) sum += R32BE(block + 4 * i);
        put(block, 2, u32(-i32(sum)));
    };

    auto cylBlocks = u32(disk.heads * disk.sectors);

    // Rigid Disk Block
    for (isize i = 3; i < 64; i++) put(rdb, i, u32(-1));
    put(rdb, 0, 0x5244534B);                        // rdb_ID ('RDSK')
    put(rdb, 1, 64);                                // rdb_SummedLongs
    put(rdb, 3, 7);                                 // rdb_HostID
    put(rdb, 4, u32(bsize));                        // rdb_BlockBytes
    put(rdb, 5, 0);                                 // rdb_Flags
    put(rdb, 6, u32(-1));                           // rdb_BadBlockList
    put(rdb, 7, 1);                                 // rdb_PartitionList
    put(rdb, 8, u32(-1));                           // rdb_FileSysHeaderList
    put(rdb, 9, u32(-1));                           // rdb_DriveInit
    put(rdb, 16, u32(disk.cylinders));              // rdb_Cylinders
    put(rdb, 17, u32(disk.sectors));                // rdb_Sectors
    put(rdb, 18, u32(disk.heads));                  // rdb_Heads
    put(rdb, 19, 1);                                // rdb_Interleave
    put(rdb, 20, u32(disk.cylinders));              // rdb_Park
    put(rdb, 24, u32(disk.cylinders));              // rdb_WritePreComp
    put(rdb, 25, u32(disk.cylinders));              // rdb_ReducedWrite
    put(rdb, 26, 3);                                // rdb_StepRate
    put(rdb, 32, 0);                                // rdb_RDBBlocksLo
    put(rdb, 33, u32(numBlocks - 1));               // rdb_RDBBlocksHi
    put(rdb, 34, u32(numBlocks / cylBlocks));       // rdb_LoCylinder
    put(rdb, 35, u32(disk.cylinders - 1));          // rdb_HiCylinder
    put(rdb, 36, cylBlocks);                        // rdb_CylBlocks
    put(rdb, 37, 0);                                // rdb_AutoParkSeconds
    put(rdb, 38, 1);                                // rdb_HighRDSKBlock
    for (isize i = 40; i < 56; i++) put(rdb, i, 0);
    putString(rdb + 160, strings[0], 8);            // rdb_DiskVendor
    putString(rdb + 168, strings[1], 16);           // rdb_DiskProduct
    putString(rdb + 184, strings[2], 4);            // rdb_DiskRevision
    checksum(rdb);

    // Partition block
    for (isize i = 3; i < 64; i++) put(pb, i, u32(-1));
    put(pb, 0, 0x50415254);                         // pb_ID ('PART')
    put(pb, 1, 64);                                 // pb_SummedLongs
    put(pb, 3, 7);                                  // pb_HostID
    put(pb, 4, u32(-1));                            // pb_Next
    put(pb, 5, part.flags);                         // pb_Flags
    put(pb, 8, 0);                                  // pb_DevFlags

    // pb_DriveName (BSTR)
    auto len = std::min(isize(driveName.size()), isize(30));
    for (isize i = 9; i < 17; i++) put(pb, i, 0);
    pb[36] = u8(len);
    for (isize i = 0; i < len; i++) pb[37 + i] = u8(driveName[i]);

    // pb_Environment (DosEnvec)
    put(pb, 32, 16);                                // de_TableSize
    put(pb, 33, part.sizeBlock);                    // de_SizeBlock
    put(pb, 34, 0);                                 // de_SecOrg
    put(pb, 35, part.heads);                        // de_Surfaces
    put(pb, 36, 1);                                 // de_SectorPerBlock
    put(pb, 37, part.sectors);                      // de_BlocksPerTrack
    put(pb, 38, part.reserved);                     // de_Reserved
    put(pb, 39, 0);                                 // de_PreAlloc
    put(pb, 40, part.interleave);                   // de_Interleave
    put(pb, 41, part.lowCyl);                       // de_LowCyl
    put(pb, 42, part.highCyl);                      // de_HighCyl
    put(pb, 43, part.numBuffers);                   // de_NumBuffers
    put(pb, 44, part.bufMemType);                   // de_BufMemType
    put(pb, 45, part.maxTransfer);                  // de_MaxTransfer
    put(pb, 46, part.mask);                         // de_Mask
    put(pb, 47, part.bootPri);                      // de_BootPri
    put(pb, 48, part.dosType);                      // de_DosType
    checksum(pb);

    return result;
}

}
