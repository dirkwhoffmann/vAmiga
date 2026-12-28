// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Devices/DeviceDescriptors.h"

namespace vamiga {

class HardDrive;

/* What a hard drive looks like on a built-in controller
 *
 * Kickstart's own drivers (the IDE port of the A600, the A1200, and the
 * A4000, and the SCSI port of the A3000) mount drives with a Rigid Disk Block
 * only. If an image has no RDB and RDB emulation is enabled, the layout places
 * a virtual RDB in front of it. The drive then reports a larger capacity,
 * serves the first blocks from the generated RDB, and refuses all writes into
 * this area. The image itself is not modified.
 *
 * The layout is derived from the image in the drive. It is rebuilt whenever
 * the image or the RDB emulation setting changes, and it is neither cloned nor
 * serialized.
 */
class NativeLayout {

public:

    // Result of a block access
    enum class Result { OK, PROTECTED, IO_ERROR };

    // The settings this layout was built for
    const void *image = nullptr;
    bool emulation = false;
    retro::vault::GeometryDescriptor geometry;

    // Default CHS geometry and capacity in blocks (virtual RDB included)
    isize cylinders = 0;
    isize heads = 0;
    isize sectors = 0;
    i64 blocks = 0;

    // The virtual Rigid Disk Block area (empty if not needed)
    std::vector<u8> rdb;

    // Returns the size of the virtual RDB area in blocks
    i64 rdbBlocks() const { return i64(rdb.size() / 512); }

    // Checks whether the layout still matches the drive
    bool matches(const HardDrive &drive, bool emulation) const;

    /* Builds the layout of a drive
     *
     * The CHS geometry is limited to 16 heads and 63 sectors per track, which
     * suits both ATA and SCSI. The name is given to the partition of the
     * virtual RDB.
     */
    void build(HardDrive &drive, bool emulation, const string &name);

    // Accesses blocks, taking the virtual RDB into account
    Result read(HardDrive &drive, i64 block, isize count, u8 *dst) const;
    Result write(HardDrive &drive, i64 block, isize count, const u8 *src) const;
};

}
