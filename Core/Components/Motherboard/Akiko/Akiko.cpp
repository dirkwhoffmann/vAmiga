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
#include <bit>
#include <fstream>

namespace vamiga {

// Bits in the INTREQ and the INTENA register
static constexpr u32 INT_SUBCODE    = 1U << 31;  // Subcode buffer filled
static constexpr u32 INT_DRIVEXMIT  = 1U << 30;  // Drive awaits the next byte
static constexpr u32 INT_DRIVERECV  = 1U << 29;  // Drive has reply bytes
static constexpr u32 INT_RXDMADONE  = 1U << 28;  // RXINX has reached RXCMP
static constexpr u32 INT_TXDMADONE  = 1U << 27;  // TXINX has reached TXCMP
static constexpr u32 INT_PBX        = 1U << 26;  // Sector transferred
static constexpr u32 INT_OVERFLOW   = 1U << 25;  // Sector lost

// Bits in the CONFIG register
static constexpr u32 CFG_SUBCODE    = 1U << 31;  // Enables subcode DMA
static constexpr u32 CFG_TXD        = 1U << 30;  // Enables command DMA
static constexpr u32 CFG_RXD        = 1U << 29;  // Enables reply DMA
static constexpr u32 CFG_PBX        = 1U << 27;  // Enables sector DMA
static constexpr u32 CFG_ENABLE     = 1U << 26;  // Enables the data path
static constexpr u32 CFG_NTSC       = 1U << 23;  // Emulated VSYNC rate

// Number of scanlines between writing TXCMP or RXCMP and the first DMA cycle
static constexpr u8 DMA_DELAY       = 3;

// Replaces a single byte in a longword register (0 = most significant byte)
static void replaceByte(u32 &reg, isize byte, u8 value)
{
    auto pos = 24 - 8 * byte;
    reg = (reg & ~(0xFFU << pos)) | (u32(value) << pos);
}

// Extracts a single byte from a longword register (0 = most significant byte)
static u8 extractByte(u32 reg, isize byte)
{
    return u8(reg >> (24 - 8 * byte));
}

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
        os << std::endl;
        os << tab("CD INTREQ");
        os << hex(getINTREQ()) << std::endl;
        os << tab("CD INTENA");
        os << hex(intena) << std::endl;
        os << tab("CD CONFIG");
        os << hex(config) << std::endl;
        os << tab("CD PBX");
        os << hex(pbx) << std::endl;
        os << tab("CD data address");
        os << hex(addrData) << std::endl;
        os << tab("CD misc address");
        os << hex(addrMisc) << std::endl;
        os << tab("CD TXINX / TXCMP");
        os << hex(txInx) << " / " << hex(txCmp) << std::endl;
        os << tab("CD RXINX / RXCMP");
        os << hex(rxInx) << " / " << hex(rxCmp) << std::endl;
    }

    if (category == Category::State) {

        os << std::endl;
        os << tab("CD drive accepts data");
        os << bol(drive.acceptsByte()) << std::endl;
        os << tab("CD drive has reply");
        os << bol(drive.hasReply()) << std::endl;
        os << tab("CD LED");
        os << bol(drive.getLED(), "on", "off") << std::endl;
        os << tab("CD audio position");
        if (auto lba = drive.currentAudioSector(); lba >= 0) {
            os << "LBA " << dec(lba) << (drive.isPaused() ? " (paused)" : "") << std::endl;
        } else {
            os << "-" << std::endl;
        }
        os << tab("CD audio muted");
        os << bol(!(ciaa.getPA() & 1)) << std::endl;
        os << tab("CD image");
        os << (getDisc() ? getDisc()->getPath().string() : "-") << std::endl;

        if (auto *disc = getDisc()) {

            for (auto &track : disc->getTracks()) {

                os << tab("Track " + std::to_string(track.number));
                os << (track.audio ? "Audio" : "Data") << ", LBA " << dec(track.start) << std::endl;
            }
            os << tab("Lead-out");
            os << "LBA " << dec(disc->getLeadOut()) << std::endl;
        }
        os << std::endl;
        os << tab("NVRAM file");
        os << (nvramPath.empty() ? "-" : nvramPath.string()) << std::endl;
    }
}

void
Akiko::_didReset(bool hard)
{
    eeprom.reset();
    drive.reset();

    intreq = INT_SUBCODE;
    intena = 0;
    addrData = 0;
    addrMisc = 0;
    config = 0;
    pbx = 0;
    subcodeOffset = 0xC2;
    txInx = 0;
    rxInx = 0;
    txCmp = 0;
    rxCmp = 0;
    sectorCounter = 0;
    txDelay = 0;
    rxDelay = 0;
    lastRx = 0;
    vsyncCounter = 0;

    updateDriveInfo();
}

void
Akiko::_didLoad()
{
    updateDriveInfo();
}

void
Akiko::_powerOff()
{
    updateDriveInfo();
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

CdDriveInfo
Akiko::getDriveInfo() const
{
    auto result = info.backed();
    result.isConnected = isPresent();
    return result;
}

void
Akiko::updateDriveInfo()
{
    if (isRunAheadInstance()) return;

    auto old = info.value;
    auto &now = info.value;

    now.hasDisc = getDisc();
    now.led = drive.getLED() && isPoweredOn();
    now.state = drive.getState();
    if (now.hasDisc) {

        if (now.state == CdDriveState::IDLE && dataRead) now.state = CdDriveState::READING;
        if (isPoweredOff()) now.state = CdDriveState::IDLE;
    }
    dataRead = false;

    auto active = now.hasDisc && now.state != CdDriveState::IDLE;
    auto *track = active ? getDisc()->trackAt(drive.getPosition()) : nullptr;
    now.track = track ? track->number : 0;

    info.record();

    if (now.led != old.led || now.state != old.state || now.track != old.track) {
        msgQueue.put(Msg::CD_STATE, i64(now.state));
    }
}

u8
Akiko::peek8(u32 addr)
{
    if ((addr & 0x803F) == 0x28) return peekPIO();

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

        case 0x04:
        case 0x05:
        case 0x06:
        case 0x07:  return extractByte(getINTREQ(), addr & 3);

        case 0x08:
        case 0x09:
        case 0x0A:
        case 0x0B:
        case 0x0C:
        case 0x0D:
        case 0x0E:
        case 0x0F:  return extractByte(intena, addr & 3);

        case 0x10:
        case 0x14:
        case 0x18:
        case 0x1C:  return subcodeOffset;

        case 0x11:
        case 0x15:
        case 0x19:
        case 0x1D:  return txInx;

        case 0x12:
        case 0x16:
        case 0x1A:
        case 0x1E:  return rxInx;

        case 0x20:  return HI_BYTE(pbx);
        case 0x21:  return LO_BYTE(pbx);

        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:  return extractByte(config, addr & 3);

        case 0x28:  return lastRx;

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

        case 0x08:
        case 0x09:
        case 0x0A:
        case 0x0B:

            replaceByte(intena, addr & 3, value);
            intena &= 0xFF000000;
            updateIrq();
            return;

        case 0x10:
        case 0x11:
        case 0x12:
        case 0x13:

            replaceByte(addrData, addr & 3, value);
            addrData &= 0x00FFF000;
            return;

        case 0x14:
        case 0x15:
        case 0x16:
        case 0x17:

            replaceByte(addrMisc, addr & 3, value);
            addrMisc &= 0x00FFFC00;
            return;

        case 0x18:

            intreq &= ~INT_SUBCODE;
            return;

        case 0x1D:

            intreq &= ~INT_TXDMADONE;
            txCmp = value;
            txDelay = DMA_DELAY;
            return;

        case 0x1F:

            intreq &= ~INT_RXDMADONE;
            rxCmp = value;
            rxDelay = DMA_DELAY;
            return;

        case 0x20:
        case 0x21:

            // Bits can be set, but not cleared. All bits are zero if PBX is off.
            pbx |= addr & 1 ? value : u16(value << 8);
            if (!(config & CFG_PBX)) pbx = 0;
            intreq &= ~INT_PBX;
            return;

        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
        {
            auto newValue = config;
            replaceByte(newValue, addr & 3, value);
            pokeCONFIG(newValue & 0xFF800000);
            return;
        }

        case 0x28:  pokePIO(value); return;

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
Akiko::insertDisc(const fs::path &path)
{
    drive.setDisc(std::make_shared<CdImage>(path));

    // Have the run-ahead instance recreated, so that it sees the change
    emulator.markAsDirty();

    updateDriveInfo();
    msgQueue.put(Msg::CD_INSERT);
}

void
Akiko::ejectDisc()
{
    if (!getDisc()) return;

    drive.setDisc(nullptr);
    emulator.markAsDirty();

    updateDriveInfo();
    msgQueue.put(Msg::CD_EJECT);
}

void
Akiko::hsyncHandler()
{
    // Clock the TOD counter of CIA A
    if (++vsyncCounter >= (config & CFG_NTSC ? 262 : 313)) {

        vsyncCounter = 0;
        ciaa.tod.increment();
        updateDriveInfo();
    }

    // Exchange data with the drive
    if (txDelay) txDelay--; else transmitByte();
    if (rxDelay) rxDelay--; else receiveByte();

    // Run the drive
    if (drive.spin(agnus.isPAL() ? 15625 : 15734)) processSector();
    if (drive.execute()) intreq |= INT_DRIVEXMIT;

    updateIrq();
}

u32
Akiko::getINTREQ() const
{
    return intreq | (drive.hasReply() ? INT_DRIVERECV : 0);
}

u8
Akiko::peekPIO()
{
    if (!(config & CFG_RXD) && drive.hasReply()) readDrive();
    return lastRx;
}

void
Akiko::pokePIO(u8 value)
{
    if (config & CFG_TXD) return;

    intreq &= ~INT_DRIVEXMIT;

    if (drive.acceptsByte()) {

        drive.write(value);

        // Request the next byte if the command is still incomplete
        if (drive.acceptsByte()) intreq |= INT_DRIVEXMIT;
        updateIrq();
    }
}

void
Akiko::pokeCONFIG(u32 value)
{
    logmsg(LOG_AKI, "CONFIG: %08x -> %08x\n", config, value);

    if ((value & CFG_ENABLE) && !(config & CFG_ENABLE)) {

        sectorCounter = 0;
        intreq &= ~INT_OVERFLOW;
    }

    if (!(value & CFG_PBX)) pbx = 0;

    config = value;
}

void
Akiko::transmitByte()
{
    // Commands can't be sent while the data path is enabled
    if (!(config & CFG_TXD) || (config & CFG_ENABLE)) return;
    if (txInx == txCmp || !drive.acceptsByte()) return;

    auto value = readMem(addrMisc + 0x200 + txInx++);
    logmsg(LOG_AKI, "Command byte: %02x\n", value);
    drive.write(value);

    if (txInx == txCmp) intreq |= INT_TXDMADONE;
}

void
Akiko::receiveByte()
{
    if (!(config & CFG_RXD)) return;
    if (rxInx == rxCmp || !drive.hasReply()) return;

    auto value = readDrive();
    logmsg(LOG_AKI, "Reply byte: %02x\n", value);
    writeMem(addrMisc + rxInx++, value);

    if (rxInx == rxCmp) intreq |= INT_RXDMADONE;
}

void
Akiko::processSector()
{
    if (transferSector()) {

        transferSubcode(drive.getHead());

    } else if (auto lba = drive.currentAudioSector(); lba >= 0) {

        transferSubcode(lba);
        if (!drive.isPaused()) playSector(lba);
    }
}

void
Akiko::transferSubcode(isize lba)
{
    if (!(config & CFG_SUBCODE)) return;

    u8 subcode[CdImage::SUBCODE_SIZE];
    getDisc()->readSubcode(lba, subcode);

    // Switch to the other buffer
    subcodeOffset = subcodeOffset & 0x80 ? 0 : 0x80;

    auto write = [&](u8 value) { writeMem(addrMisc + 0x100 + subcodeOffset++, value); };

    for (auto value : subcode) write(value);
    for (auto value : { 0xFF, 0xFF, 0x00, 0x00 }) write(u8(value));

    intreq |= INT_SUBCODE;
}

void
Akiko::playSector(isize lba)
{
    // The run-ahead instance produces no sound
    if (isRunAheadInstance()) return;

    // Audio is muted by pulling down PA0
    if (!(ciaa.getPA() & 1)) return;

    u8 sector[CdImage::SECTOR_SIZE];
    if (!drive.readAudio(lba, sector)) return;

    // Determine when the sector has reached the pickup and how long it takes
    auto pal = agnus.isPAL();
    auto cyclesPerLine = (pal ? 227.0 : 227.5) * double(DMA_CYCLES(1));
    auto start = double(agnus.clock) - drive.scanlinesSinceSector() * cyclesPerLine;
    auto duration = double(pal ? 15625 : 15734) / double(drive.sectorsPerSecond()) * cyclesPerLine;

    audioPort.cdSampler.append(start, duration, sector);
}

bool
Akiko::transferSector()
{
    // PBX is always zero if sector DMA is disabled
    if (!(config & CFG_ENABLE) || !pbx) return false;

    u8 sector[CdImage::SECTOR_SIZE];
    if (!drive.readSector(sectorCounter, sector)) return false;

    // The first bytes are replaced by the sector counter
    sector[0] = sector[1] = sector[2] = 0;
    sector[3] = sectorCounter & 0x1F;

    // Pick the slot with the highest number
    auto slot = 15 - std::countl_zero(pbx);
    auto addr = addrData + 0x1000 * slot;
    logmsg(LOG_AKI, "Sector %u -> %06x\n", sectorCounter, addr);

    for (isize i = 0; i < CdImage::SECTOR_SIZE; i++) writeMem(u32(addr + i), sector[i]);
    for (isize i = 0; i < 146; i++) writeMem(u32(addr + 0xC00 + i), 0);

    sectorCounter++;
    pbx &= ~(1 << slot);
    intreq |= INT_PBX;
    dataRead = true;
    return true;
}

u8
Akiko::readDrive()
{
    lastRx = drive.read();

    // The drive is ready for the next command after sending the last byte
    if (!drive.hasReply()) { intreq |= INT_DRIVEXMIT; updateIrq(); }

    return lastRx;
}

u8
Akiko::readMem(u32 addr) const
{
    auto word = mem.spypeek16 <Accessor::CPU> (addr & ~1);
    return addr & 1 ? LO_BYTE(word) : HI_BYTE(word);
}

void
Akiko::writeMem(u32 addr, u8 value)
{
    // DMA reaches RAM only
    if (mem.inChipRam(addr) || mem.inSlowRam(addr) || mem.inFastRam(addr)) {

        mem.patch(addr, value);
    }
}

void
Akiko::updateIrq()
{
    // INT2 is a level signal (see Motherboard::int2Line)
    if (irqLine()) paula.raiseIrq(IrqSource::PORTS);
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
