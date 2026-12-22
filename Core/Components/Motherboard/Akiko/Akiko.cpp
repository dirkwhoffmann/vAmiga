// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Akiko.h"
#include "Emulator.h"
#include "utl/io.h"
#include <fstream>

namespace vamiga {

void
Akiko::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("I2C levels");
        os << hex(spypeek8(0x30)) << std::endl;
        os << tab("I2C direction");
        os << hex(i2cDir) << std::endl;
        os << tab("C2P longwords written");
        os << dec(c2pWrite) << std::endl;
        os << tab("C2P longwords read");
        os << dec(c2pRead) << std::endl;
    }

    if (category == Category::State) {

        os << tab("NVRAM file");
        os << (nvramPath.empty() ? "-" : nvramPath.string()) << std::endl;
    }
}

void
Akiko::_didReset(bool hard)
{
    eeprom.reset();
}

void
Akiko::_powerOn()
{
    // Another emulator instance may have changed the file in the meantime
    loadNvram();
}

bool
Akiko::isPresent() const
{
    return motherboard.hasAkiko();
}

u8
Akiko::peek8(u32 addr)
{
    auto result = spypeek8(addr);

    if ((addr & 0x803C) == 0x38) {

        // Reading restarts the write sequence
        c2pWrite = 0;
        if ((addr & 3) == 3) c2pRead = (c2pRead + 1) & 7;
    }

    return result;
}

u16
Akiko::peek16(u32 addr)
{
    auto hi = peek8(addr);
    auto lo = peek8(addr + 1);
    return HI_LO(hi, lo);
}

u32
Akiko::peek32(u32 addr)
{
    auto hi = peek16(addr);
    auto lo = peek16(addr + 2);
    return HI_W_LO_W(hi, lo);
}

u8
Akiko::spypeek8(u32 addr) const
{
    // Only the lower half of the bank is in use
    if (addr & 0x8000) return 0;

    switch (addr & 0x3F) {

        case 0x00:  return 0xC0;
        case 0x01:  return 0xCA;
        case 0x02:  return 0xCA;
        case 0x03:  return 0xFE;

        case 0x30:  return u8((eeprom.getSCL() ? 0x80 : 0) | (eeprom.getSDA() ? 0x40 : 0));
        case 0x32:  return i2cDir;

        case 0x38:
        case 0x39:
        case 0x3A:
        case 0x3B:  return u8(planar[c2pRead] >> (24 - 8 * (addr & 3)));

        default:
            return 0;
    }
}

u16
Akiko::spypeek16(u32 addr) const
{
    return HI_LO(spypeek8(addr), spypeek8(addr + 1));
}

void
Akiko::poke8(u32 addr, u8 value)
{
    if (addr & 0x8000) return;

    switch (addr & 0x3F) {

        case 0x30:  i2cData = value; updateI2C(); return;
        case 0x32:  i2cDir = value; updateI2C(); return;

        case 0x38:
        case 0x39:
        case 0x3A:
        case 0x3B:  pokeC2P(addr & 3, value); return;

        default:
            logmsg(LOG_AKI, "poke8(%x, %02x)\n", addr, value);
    }
}

void
Akiko::poke16(u32 addr, u16 value)
{
    poke8(addr, HI_BYTE(value));
    poke8(addr + 1, LO_BYTE(value));
}

void
Akiko::poke32(u32 addr, u32 value)
{
    poke16(addr, HI_WORD(value));
    poke16(addr + 2, LO_WORD(value));
}

void
Akiko::pokeC2P(isize byte, u8 value)
{
    auto pos = 24 - 8 * byte;
    chunky[c2pWrite] = (chunky[c2pWrite] & ~(0xFFU << pos)) | (u32(value) << pos);

    // Writing restarts the read sequence
    c2pRead = 0;

    if (byte == 3) {

        c2pWrite = (c2pWrite + 1) & 7;
        convert();
    }
}

void
Akiko::convert()
{
    for (auto &plane : planar) plane = 0;

    for (isize i = 0; i < 32; i++) {

        // Pixel 0 is stored in the upper byte of the first longword
        auto pixel = chunky[i / 4] >> (24 - 8 * (i % 4));

        for (isize p = 0; p < 8; p++) planar[p] |= ((pixel >> p) & 1) << (31 - i);
    }
}

void
Akiko::updateI2C()
{
    // Lines configured as input are pulled up
    auto lines = u8(i2cData | ~i2cDir);

    if (eeprom.setLines(lines & 0x80, lines & 0x40)) saveNvram();
}

void
Akiko::setNvramPath(const fs::path &path)
{
    nvramPath = path;
    loadNvram();
}

void
Akiko::loadNvram()
{
    if (isRunAheadInstance() || nvramPath.empty()) return;

    u8 buffer[Eeprom::SIZE] = {};

    // Files of other sizes are left alone. The next write replaces them.
    std::ifstream stream(nvramPath, std::ios::binary);
    if (!stream.read((char *)buffer, Eeprom::SIZE)) return;

    std::copy(std::begin(buffer), std::end(buffer), eeprom.mem);

    // Have the run-ahead instance recreated, so that it sees the change
    emulator.markAsDirty();
}

void
Akiko::saveNvram()
{
    // The run-ahead instance works on its own copy
    if (isRunAheadInstance() || nvramPath.empty()) return;

    std::ofstream stream(nvramPath, std::ios::binary | std::ios::trunc);
    stream.write((const char *)eeprom.mem, Eeprom::SIZE);
    stream.close();

    if (!stream) logmsg(LOG_WARN, "Cannot write to %s\n", nvramPath.string().c_str());
}

}
