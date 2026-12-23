// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "CdtvDmac.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

void
CdtvDmac::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    ZorroBoard::_dump(category, os);

    if (category == Category::State) {

        os << std::endl;
        os << tab("ISTR");
        os << hex(istrValue()) << std::endl;
        os << tab("CNTR");
        os << hex(cntr) << std::endl;
        os << tab("WTC");
        os << hex(wtc) << std::endl;
        os << tab("ACR");
        os << hex(acr) << std::endl;
        os << tab("DAWR");
        os << hex(dawr) << std::endl;
        os << tab("DMA active");
        os << bol(dmaActive) << std::endl;
        os << tab("INT2");
        os << bol(irqLine()) << std::endl;

        static constexpr const char *names[8] = {
            "PRA", "PRB", "PRC", "DDRA", "DDRB", "DDRC", "CR", "AIR"
        };
        os << std::endl;
        for (isize i = 0; i < 8; i++) {
            os << tab(string("6525 ") + names[i]);
            os << hex(tpi.spypeek(i)) << std::endl;
        }

        os << std::endl;
        os << tab("CD drive status");
        os << hex(drive.getStatus()) << std::endl;
        os << tab("CD drive has reply");
        os << bol(drive.hasReply()) << std::endl;
        os << tab("CD sector size");
        os << dec(drive.getSectorSize()) << std::endl;
        os << tab("CD activity display");
        os << bol(drive.getLED(), "on", "off") << std::endl;
        os << tab("CD image");
        os << (drive.getDisc() ? drive.getDisc()->getPath().string() : "-") << std::endl;
        os << tab("CD audio position");
        if (auto lba = drive.currentAudioSector(); lba >= 0) {
            os << "LBA " << dec(lba) << (drive.isPaused() ? " (paused)" : "") << std::endl;
        } else {
            os << "-" << std::endl;
        }
        os << tab("CD audio volume");
        os << dec(volume) << std::endl;
        os << tab("Front panel keys");
        os << bol(drive.frontPanelEnabled(), "enabled", "disabled") << std::endl;
    }
}

void
CdtvDmac::_didReset(bool hard)
{
    tpi.reset();
    drive.reset();
    subcodePos = CdImage::SUBCODE_SIZE;

    // Return to autoconfig space
    baseAddr = 0;
    state = pluggedIn() ? BoardState::AUTOCONF : BoardState::SHUTUP;
    if (!hard && pluggedIn()) mem.updateMemSrcTables();
}

void
CdtvDmac::_didLoad()
{
    drive.didLoad();
}

bool
CdtvDmac::pluggedIn() const
{
    return motherboard.isCDTV();
}

void
CdtvDmac::updateMemSrcTables()
{
    // Only proceed if this board has been configured
    if (state != BoardState::ACTIVE) return;

    // Map in this device
    mem.cpuMemSrc[firstPage()] = MemSrc::ZOR2;
}

CdDriveState
CdtvDmac::pollDriveState()
{
    auto reading = std::exchange(dataRead, false);

    auto result = drive.getState();
    return result == CdDriveState::IDLE && reading ? CdDriveState::READING : result;
}

u8
CdtvDmac::istrValue() const
{
    // The FIFO is not emulated and therefore always empty
    return u8(istr | (dmacIrq() ? ISTR_INT_P : 0) | ISTR_FE_FLG);
}

u8
CdtvDmac::peek8(u32 addr)
{
    u8 result = spypeek8(addr);

    // Process side effects
    switch (isize offset = addr & 0xFFFF; offset) {

        case 0xA1:

            (void)drive.read();
            if (drive.fetchReplyDue()) pullLine(STEN);
            break;

        case 0xBF:

            (void)tpi.peek(7);
            break;

        case 0xE0: case 0xE2: case 0xE4:

            // Strobe registers react to all kinds of accesses
            poke8(addr, 0);
            break;

        default:
            break;
    }

    logmsg(LOG_DMC, "peek8(%06x) = %02x\n", addr, result);
    return result;
}

u16
CdtvDmac::peek16(u32 addr)
{
    u8 hi = peek8(addr);
    u8 lo = peek8(addr + 1);

    return u16(HI_LO(hi, lo));
}

u8
CdtvDmac::spypeek8(u32 addr) const
{
    isize offset = addr & 0xFFFF;

    if (offset < 0x40) return spypeekACF8(addr);
    if (offset >= 0xB0 && offset <= 0xBF) return offset & 1 ? tpi.spypeek((offset >> 1) & 7) : 0xFF;

    switch (offset) {

        case 0x41: return istrValue();
        case 0x43: return cntr;
        case 0x80: return BYTE3(wtc);
        case 0x81: return BYTE2(wtc);
        case 0x82: return BYTE1(wtc);
        case 0x83: return BYTE0(wtc);
        case 0x84: return BYTE3(acr);
        case 0x85: return BYTE2(acr);
        case 0x86: return BYTE1(acr);
        case 0x87: return BYTE0(acr);
        case 0xA1: return drive.spyread();

        case 0x91: case 0x93:
        case 0xA3: case 0xA5: case 0xA7:

            // There is no device connected
            return 0xFF;

        default:
            return 0;
    }
}

u16
CdtvDmac::spypeek16(u32 addr) const
{
    return u16(HI_LO(spypeek8(addr), spypeek8(addr + 1)));
}

void
CdtvDmac::poke8(u32 addr, u8 value)
{
    logmsg(LOG_DMC, "poke8(%06x,%02x)\n", addr, value);

    isize offset = addr & 0xFFFF;

    if (offset >= 0xB0 && offset <= 0xBF) {

        if (offset & 1) pokeTriPort((offset >> 1) & 7, value);
        return;
    }

    switch (offset) {

        case 0x43: pokeCNTR(value); break;
        case 0x80: wtc = (wtc & 0x00FFFFFF) | u32(value) << 24; break;
        case 0x81: wtc = (wtc & 0xFF00FFFF) | u32(value) << 16; break;
        case 0x82: wtc = (wtc & 0xFFFF00FF) | u32(value) << 8; break;
        case 0x83: wtc = (wtc & 0xFFFFFF00) | u32(value); break;
        case 0x84: acr = (acr & 0x00FFFFFF) | u32(value) << 24; break;
        case 0x85: acr = (acr & 0xFF00FFFF) | u32(value) << 16; break;
        case 0x86: acr = (acr & 0xFFFF00FF) | u32(value) << 8; break;
        case 0x87: acr = (acr & 0xFFFFFF00) | u32(value & 0xFE); break;
        case 0x8E: dawr = u16(REPLACE_HI(dawr, value)); break;
        case 0x8F: dawr = u16(REPLACE_LO(dawr, value)); break;
        case 0xA1: drive.write(value); break;
        case 0xE0: dmaActive = true; break;
        case 0xE2: dmaActive = false; break;
        case 0xE4: istr = 0; break;

        default:
            break;
    }
}

void
CdtvDmac::poke16(u32 addr, u16 value)
{
    poke8(addr, HI_BYTE(value));
    poke8(addr + 1, LO_BYTE(value));
}

void
CdtvDmac::pokeCNTR(u8 value)
{
    cntr = value;
    if (cntr & CNTR_PREST) drive.reset();

    updateIrq();
}

void
CdtvDmac::pokeTriPort(isize reg, u8 value)
{
    u8 oldPB = tpi.getPB();
    tpi.poke(reg, value);
    u8 newPB = tpi.getPB();

    // The volume is transmitted bit by bit, starting with the lowest bit
    u8 rising = newPB & ~oldPB;
    if (rising & 0x40) volumeShifter = u16(volumeShifter >> 1 | (newPB & 0x20 ? 0x800 : 0));
    if (rising & 0x80) volume = volumeShifter & 0x3FF;

    updateIrq();
}

void
CdtvDmac::hsyncHandler()
{
    // Release the status lines
    for (isize i = 0; i < 5; i++) {
        if (pulse[i] && --pulse[i] == 0) tpi.pinsC |= u8(1 << i);
    }

    // Report the events of the drive. A status change is held back until the
    // 6525 has been set up to record it.
    if (drive.fetchReplyDue()) pullLine(STEN);
    if (tpi.interruptMode() && drive.fetchStatusChange()) pullLine(STCH);
    isize linesPerSecond = agnus.isPAL() ? 15625 : 15734;

    if (drive.spin(linesPerSecond)) {

        pullLine(SCOR);
        subcodePos = CdImage::SUBCODE_SIZE;
        if (auto lba = drive.currentAudioSector(); lba >= 0) processAudio(lba);
        if (++frameCounter % 4 == 0) motherboard.updateDriveInfo();
    }

    transmitSubcode(linesPerSecond);

    if (dmaActive) transferData();

    updateIrq();
}

void
CdtvDmac::processAudio(isize lba)
{
    drive.getDisc()->readSubcode(lba, subcode);
    subcodePos = 0;
    subcodeClock = 0;

    if (drive.isPaused()) return;

    // Let the volume change gradually to avoid clicks
    auto vol1 = float(std::exchange(playedVolume, volume)) / 1023.0f;
    auto vol2 = float(volume) / 1023.0f;

    // The run-ahead instance produces no sound
    if (isRunAheadInstance()) return;

    u8 sector[CdImage::SECTOR_SIZE];
    if (!drive.readAudio(lba, sector)) return;

    motherboard.playSector(sector, drive.scanlinesSinceSector(), CdImage::SECTORS_PER_SEC, vol1, vol2);
}

void
CdtvDmac::transmitSubcode(isize linesPerSecond)
{
    if (subcodePos == CdImage::SUBCODE_SIZE) return;

    subcodeClock += u32(SYMBOLS * CdImage::SECTORS_PER_SEC);
    if (subcodeClock < u32(linesPerSecond)) return;
    subcodeClock -= u32(linesPerSecond);

    // Channel P is connected to the lowest bit of port A, channel W to the highest
    u8 value = subcode[subcodePos++], reversed = 0;
    for (isize i = 0; i < 8; i++) if (value & (0x80 >> i)) reversed |= u8(1 << i);

    tpi.pinsA = reversed;
    pullLine(SBCP);
}

void
CdtvDmac::transferData()
{
    // There is no SCSI controller and the drive only delivers data
    if (cntr & (CNTR_PDMD | CNTR_DDIR)) return;

    for (isize i = 0; i < WORDS_PER_LINE && dmaActive && drive.hasData(); i++) {

        writeMem(acr, drive.readData());
        writeMem(acr + 1, drive.readData());
        acr += 2;
        wtc--;
        dataRead = true;

        if (wtc == 0 && (cntr & CNTR_TCEN)) {

            dmaActive = false;
            istr |= ISTR_E_INT;
        }
    }
}

void
CdtvDmac::writeMem(u32 addr, u8 value)
{
    // The chip drives 24 address lines
    addr &= 0xFFFFFF;

    // DMA reaches RAM only
    if (mem.inChipRam(addr) || mem.inSlowRam(addr) || mem.inFastRam(addr)) {
        mem.patch(addr, value);
    }
}

void
CdtvDmac::pullLine(isize nr)
{
    tpi.pinsC &= ~u8(1 << nr);
    tpi.trigger(nr);
    pulse[nr] = nr == SBCP ? 1 : PULSE_LEN;

    updateIrq();
}

void
CdtvDmac::updateIrq()
{
    // INT2 is a level signal (see Motherboard::int2Line)
    if (irqLine()) paula.raiseIrq(IrqSource::PORTS);
}

}
