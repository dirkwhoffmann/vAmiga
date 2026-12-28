// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "NativeLayout.h"
#include "HardDrive.h"
#include "HdControllerTypes.h"
#include "Images/HDF/HDFLayout.h"
#include <numeric>

namespace vamiga {

bool
NativeLayout::matches(const HardDrive &drive, bool emulation) const
{
    return
    image == drive.image.get() &&
    this->emulation == emulation &&
    geometry == drive.geometry;
}

void
NativeLayout::build(HardDrive &d, bool emulation, const string &name)
{
    *this = NativeLayout();
    image = d.image.get();
    this->emulation = emulation;
    geometry = d.geometry;

    // Built-in controllers transfer blocks of 512 bytes
    if (!d.image || d.geometry.bsize != 512 || d.ptable.empty()) return;

    auto &g = d.geometry;

    // Choose a CHS geometry within the limits of the ATA interface
    heads = g.heads;
    sectors = g.sectors;
    if (heads < 1 || heads > 16 || sectors < 1 || sectors > 63) {

        heads = 16;
        sectors = 63;
    }

    i64 numRdbBlocks = 0;
    auto part = d.ptable[0];

    if (emulation && !d.image->hasRDB()) {

        /* The virtual RDB area spans whole cylinders, both in the geometry of
         * the drive and in the geometry of the partition. Hence, the
         * partition starts at a cylinder boundary on either side.
         */
        i64 driveCyl = heads * sectors;
        i64 partCyl = i64(part.heads) * i64(part.sectors);
        if (partCyl <= 0) partCyl = driveCyl;

        auto unit = std::lcm(driveCyl, partCyl);
        numRdbBlocks = unit * ((2 + unit - 1) / unit);

        // Move the partition behind the RDB area
        part.lowCyl += u32(numRdbBlocks / partCyl);
        part.highCyl += u32(numRdbBlocks / partCyl);

        // Use the same settings as the Zorro controller (see processInit)
        part.numBuffers = std::max(part.numBuffers, u32(30));
        part.maxTransfer = 0x1FE00;
        part.mask = 0xFFFFFFFE;
        part.bootPri = 0;
        part.flags = (d.isBootable() && (part.flags & 1)) ? 1 : 0;

        // Take the DOS type from the boot block, as long as there is one
        auto bootBlock = d.image->byteView(0, 4);
        if (bootBlock[0]) part.dosType = R32BE(bootBlock.data());

        blocks = numRdbBlocks + g.numBlocks();
        cylinders = std::clamp(isize(blocks / driveCyl), isize(1), isize(65535));

        retro::vault::GeometryDescriptor disk(cylinders, heads, sectors, 512);
        rdb = retro::vault::HDFLayout::makeRDB(disk, numRdbBlocks, part, name,
                                               { d.diskVendor, d.diskProduct, d.diskRevision });

    } else {

        blocks = g.numBlocks();
        cylinders = std::clamp(isize(blocks / (heads * sectors)), isize(1), isize(65535));
    }
}

NativeLayout::Result
NativeLayout::read(HardDrive &drive, i64 block, isize count, u8 *dst) const
{
    // Serve the blocks of the virtual RDB
    while (count && block < rdbBlocks()) {

        std::memcpy(dst, rdb.data() + block * 512, 512);
        block++; count--; dst += 512;
    }

    // Read the remaining blocks from the image
    if (count && drive.loadBlocks(block - rdbBlocks(), count, dst)) {

        return Result::IO_ERROR;
    }

    return Result::OK;
}

NativeLayout::Result
NativeLayout::write(HardDrive &drive, i64 block, isize count, const u8 *src) const
{
    // The virtual RDB is read-only
    if (block < rdbBlocks()) return Result::PROTECTED;

    // Write the blocks into the image
    if (auto error = drive.storeBlocks(block - rdbBlocks(), count, src); error) {

        return error == TDERR_WRITEPROT ? Result::PROTECTED : Result::IO_ERROR;
    }

    return Result::OK;
}

}
