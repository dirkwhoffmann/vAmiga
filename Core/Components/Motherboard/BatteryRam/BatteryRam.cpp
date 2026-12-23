// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "BatteryRam.h"
#include "Emulator.h"
#include "utl/io.h"
#include <fstream>

namespace vamiga {

void
BatteryRam::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        os << tab("Present");
        os << bol(isPresent()) << std::endl;
        os << tab("Capacity");
        os << dec(SIZE) << " bytes" << std::endl;
        os << tab("Bytes in use");
        os << dec(SIZE - std::count(std::begin(ram), std::end(ram), 0)) << std::endl;
        os << tab("File");
        os << (path.empty() ? "-" : path.string()) << std::endl;
    }
}

void
BatteryRam::_powerOn()
{
    // Another emulator instance may have changed the file in the meantime
    load();
}

void
BatteryRam::_powerOff()
{
    if (dirty) save();
}

void
BatteryRam::_pause()
{
    if (dirty) save();
}

bool
BatteryRam::isPresent() const
{
    return motherboard.isCDTV();
}

void
BatteryRam::poke8(u32 addr, u8 value)
{
    auto &cell = ram[addr % SIZE];

    if (cell != value) {

        cell = value;
        dirty = true;
    }
}

void
BatteryRam::setPath(const fs::path &path)
{
    this->path = path;
    load();
}

void
BatteryRam::load()
{
    if (isRunAheadInstance() || path.empty()) return;

    u8 buffer[SIZE] = {};

    // Files that are too small are left alone. The next change replaces them.
    std::ifstream stream(path, std::ios::binary);
    if (!stream.read((char *)buffer, SIZE)) return;

    std::copy(std::begin(buffer), std::end(buffer), ram);
    dirty = false;

    // Have the run-ahead instance recreated, so that it sees the change
    emulator.markAsDirty();
}

void
BatteryRam::save()
{
    dirty = false;

    // The run-ahead instance works on its own copy
    if (isRunAheadInstance() || path.empty()) return;

    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream.write((const char *)ram, SIZE);
    stream.close();

    if (!stream) logmsg(LOG_WARN, "Cannot write to %s\n", path.string().c_str());
}

}
