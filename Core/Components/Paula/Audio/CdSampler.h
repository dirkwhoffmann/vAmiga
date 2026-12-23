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

namespace vamiga {

/* This buffer temporarily stores the CD audio data of the CD32 or CDTV. The drive
 * delivers the data sector by sector. Each sector is tagged with the point in
 * time when it passes the pickup, which allows the audio port to resample it
 * in the same way as the output of Paula.
 *
 * The audio port reads the data once per frame. If it takes a shortcut and
 * doesn't read the data at all, old sectors are overwritten.
 */
class CdSampler {

public:

    // Number of stereo samples per sector
    static constexpr isize SAMPLES = 588;

private:

    struct Sector {

        // Time span in master cycles
        double start = 0;
        double duration = 0;

        // Interleaved samples
        i16 data[2 * SAMPLES];
    };

    // Number of sectors that fit into the buffer. A frame spans no more than
    // five sectors, even if the disc runs at double speed.
    static constexpr isize CAPACITY = 8;

    Sector sectors[CAPACITY];

    // Position of the oldest sector and the number of stored sectors
    isize first = 0;
    isize count = 0;

public:

    void reset() { first = count = 0; }

    /* Adds a sector in CD format (signed 16-bit samples, little endian). The
     * volume (0.0 - 1.0) changes gradually from the first to the last sample.
     */
    void append(double start, double duration, const u8 *data, float vol1 = 1.0f, float vol2 = 1.0f)
    {
        if (count == CAPACITY) removeFirst();

        auto &sector = at(count++);
        sector.start = start;
        sector.duration = duration;

        for (isize i = 0; i < 2 * SAMPLES; i++) {
            sector.data[i] = i16(data[2 * i] | data[2 * i + 1] << 8);
        }
        if (vol1 == 1.0f && vol2 == 1.0f) return;

        for (isize i = 0; i < 2 * SAMPLES; i++) {

            auto vol = vol1 + (vol2 - vol1) * float(i / 2 + 1) / float(SAMPLES);
            sector.data[i] = i16(float(sector.data[i]) * vol);
        }
    }

    // Checks whether there is something to play at or after the given cycle
    bool isActive(double cycle) const
    {
        return count && at(count - 1).start + at(count - 1).duration > cycle;
    }

    // Computes the sample for a cycle. Must be called with increasing cycles.
    void interpolate(double cycle, float &l, float &r)
    {
        // Remove outdated sectors
        while (count && cycle >= at(0).start + at(0).duration) removeFirst();

        l = r = 0;
        if (count == 0 || cycle < at(0).start) return;

        auto &sector = at(0);
        auto position = (cycle - sector.start) * SAMPLES / sector.duration;
        auto index = std::min(isize(position), SAMPLES - 1);
        auto weight = float(position - double(index));

        // The last sample is followed by the first sample of the next sector
        auto *s1 = sector.data + 2 * index;
        auto *s2 = index < SAMPLES - 1 ? s1 + 2 : count > 1 ? at(1).data : s1;

        l = float(s1[0]) + weight * float(s2[0] - s1[0]);
        r = float(s1[1]) + weight * float(s2[1] - s1[1]);
    }

private:

    Sector &at(isize i) { return sectors[(first + i) % CAPACITY]; }
    const Sector &at(isize i) const { return sectors[(first + i) % CAPACITY]; }

    void removeFirst() { first = (first + 1) % CAPACITY; count--; }
};

}
