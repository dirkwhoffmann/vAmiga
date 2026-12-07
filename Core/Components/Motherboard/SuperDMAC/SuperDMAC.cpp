// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "SuperDMAC.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

SuperDMAC::SuperDMAC(Amiga& ref) : SubComponent(ref)
{
    subComponents = std::vector<CoreComponent *> {

        &wd
    };
}

void
SuperDMAC::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("Revision");
        os << SDMACRevisionEnum::help(getRevision()) << std::endl;
        os << tab("WTC");
        os << hex(wtc) << std::endl;
        os << tab("CNTR");
        os << hex(cntr) << std::endl;
        os << tab("ACR");
        os << hex(acr) << std::endl;
        os << tab("ISTR");
        os << hex(istrValue()) << std::endl;
        os << tab("DMA active");
        os << bol(dmaActive) << std::endl;
        os << tab("INT2");
        os << bol(irqLine()) << std::endl;
        os << std::endl;

        wd.dump(category, os);

        if (category == Category::State) {

            for (auto *d : wd.disks) {

                os << std::endl;
                d->dump(category, os);
            }
        }
    }
}

bool
SuperDMAC::isPresent() const
{
    return motherboard.hasSdmac();
}

SDMACRevision
SuperDMAC::getRevision() const
{
    return motherboard.sdmacRevision();
}

u16
SuperDMAC::istrValue() const
{
    u16 result = istr;

    // The SCSI interrupt follows the INTRQ output of the WD33C93A
    if (wd.irq()) result |= ISTR_INTS;

    if (result & (ISTR_INTX | ISTR_INTS | ISTR_E_INT | ISTR_UE_INT | ISTR_OE_INT)) {

        result |= ISTR_INT_F;
        if (cntr & CNTR_INTEN) result |= ISTR_INT_P;
    }
    if (latchCount == 0) result |= ISTR_FE_FLG;

    return result;
}

u8
SuperDMAC::peek8(u32 addr)
{
    auto lane = 3 - (addr & 3);
    return u8(read(addr) >> (8 * lane));
}

u16
SuperDMAC::peek16(u32 addr)
{
    auto value = read(addr);
    return addr & 2 ? LO_WORD(value) : HI_WORD(value);
}

u32
SuperDMAC::peek32(u32 addr)
{
    return read(addr);
}

u8
SuperDMAC::spypeek8(u32 addr) const
{
    auto lane = 3 - (addr & 3);
    return u8(spyread(addr) >> (8 * lane));
}

u16
SuperDMAC::spypeek16(u32 addr) const
{
    auto value = spyread(addr);
    return addr & 2 ? LO_WORD(value) : HI_WORD(value);
}

void
SuperDMAC::poke8(u32 addr, u8 value)
{
    write(addr, u32(value) * 0x01010101);
}

void
SuperDMAC::poke16(u32 addr, u16 value)
{
    write(addr, u32(value) << 16 | value);
}

void
SuperDMAC::poke32(u32 addr, u32 value)
{
    write(addr, value);
}

u32
SuperDMAC::read(u32 addr)
{
    auto reg = addr & 0x7C;
    u32 result;

    switch (reg) {

        case 0x10: case 0x14: case 0x18: case 0x3C:

            strobe(reg);
            result = 0;
            break;

        case 0x40: case 0x44: case 0x48: case 0x4C:
        {
            auto value = addr & 2 ? wd.peekReg() : wd.peekAux();
            result = u32(value) << 16 | value;
            break;
        }
        default:

            result = spyread(addr);
    }

    logmsg(LOG_SDM, "read(%x) = %x\n", addr & 0xFFFF, result);
    return result;
}

u32
SuperDMAC::spyread(u32 addr) const
{
    switch (addr & 0x7C) {

        case 0x04:

            // In revision 04, bit 2 always reads as 0
            return getRevision() == SDMACRevision::REV04 ? wtc & ~4 : wtc;

        case 0x08: return cntr;
        case 0x0C: return acr;
        case 0x1C: return istrValue();

        case 0x40: case 0x44: case 0x48: case 0x4C:
        {
            auto value = addr & 2 ? wd.spypeekReg() : wd.peekAux();
            return u32(value) << 16 | value;
        }
        default:
            return 0;
    }
}

void
SuperDMAC::write(u32 addr, u32 value)
{
    auto reg = addr & 0x7C;

    logmsg(LOG_SDM, "write(%x, %x)\n", addr & 0xFFFF, value);

    switch (reg) {

        case 0x00:

            // The DACK width register is not present in revision 04
            if (getRevision() != SDMACRevision::REV04) dawr = value & 3;
            break;

        case 0x04:

            wtc = value & 0xFFFFFF;
            break;

        case 0x08:

            pokeCNTR(u8(value));
            break;

        case 0x0C:

            // Ramsey-04 accepts longword boundaries only, Ramsey-07 word boundaries
            acr = value & (motherboard.ramseyRevision() == RamseyRevision::REV04 ? ~3u : ~1u);
            break;

        case 0x10: case 0x14: case 0x18: case 0x3C:

            strobe(reg);
            break;

        case 0x40: case 0x44: case 0x48: case 0x4C:

            if (addr & 2) wd.pokeReg(u8(value)); else wd.pokeAddr(u8(value));
            break;

        default:
            break;
    }
}

void
SuperDMAC::pokeCNTR(u8 value)
{
    cntr = value & 0x3F;

    // PREST asserts the reset input of the WD33C93A
    if (cntr & CNTR_PREST) wd.hardReset();

    updateIrq();
}

void
SuperDMAC::strobe(u32 reg)
{
    switch (reg) {

        case 0x10: // ST_DMA

            logmsg(LOG_SDM, "ST_DMA (ACR = %x, WTC = %x, %s)\n",
                   acr, wtc, cntr & CNTR_DDIR ? "write" : "read");

            dmaActive = true;
            latch = 0;
            latchCount = 0;
            transferred = 0;
            wdChanged();
            break;

        case 0x14: // FLUSH

            logmsg(LOG_SDM, "FLUSH (%ld bytes)\n", long(latchCount));
            flush();
            istr |= ISTR_E_INT;
            updateIrq();
            break;

        case 0x18: // CINT

            istr &= ~(ISTR_E_INT | ISTR_UE_INT | ISTR_OE_INT);
            updateIrq();
            break;

        case 0x3C: // SP_DMA

            logmsg(LOG_SDM, "SP_DMA (%lld bytes transferred)\n", (long long)transferred);
            dmaActive = false;
            agnus.cancel<SLOT_SDMA>();
            break;

        default:
            break;
    }
}

void
SuperDMAC::wdChanged()
{
    updateIrq();

    // Start a burst if the WD33C93A requests data
    if (dmaActive && wd.drq() && !agnus.hasEvent<SLOT_SDMA>()) {
        agnus.scheduleRel<SLOT_SDMA>(burstTime, SDMA_BURST);
    }
}

void
SuperDMAC::serviceEvent()
{
    agnus.cancel<SLOT_SDMA>();

    for (isize i = 0; i < burstSize && dmaActive && wd.drq(); i++) transferByte();

    if (dmaActive && wd.drq()) {
        agnus.scheduleRel<SLOT_SDMA>(burstTime, SDMA_BURST);
    }
}

void
SuperDMAC::transferByte()
{
    if (cntr & CNTR_DDIR) {

        // Memory to peripheral
        if (latchCount == 0) {

            for (isize i = 0; i < 4; i++) latch = latch << 8 | readMem(acr + u32(i));
            latchCount = 4;
            acr += 4;
        }
        latchCount--;
        wd.dmaWrite(u8(latch >> (8 * latchCount)));

    } else {

        // Peripheral to memory
        latch = latch << 8 | wd.dmaRead();
        if (++latchCount == 4) {

            for (isize i = 0; i < 4; i++) writeMem(acr + u32(i), u8(latch >> (24 - 8 * i)));
            latch = 0;
            latchCount = 0;
            acr += 4;
        }
    }

    // The word transfer count expires with every other byte
    if (++transferred % 2 == 0) {

        wtc = (wtc - 1) & 0xFFFFFF;
        if (wtc == 0 && (cntr & CNTR_TCEN)) terminalCount();
    }
}

void
SuperDMAC::flush()
{
    // Only peripheral-to-memory transfers leave bytes behind
    if (latchCount == 0 || (cntr & CNTR_DDIR)) { latchCount = 0; return; }

    // One or two bytes are written as a word, three or four as a longword
    isize size = latchCount <= 2 ? 2 : 4;
    auto value = latch << (8 * (size - latchCount));

    for (isize i = 0; i < size; i++) writeMem(acr + u32(i), u8(value >> (8 * (size - 1 - i))));

    acr += u32(size);
    latch = 0;
    latchCount = 0;
}

void
SuperDMAC::terminalCount()
{
    logmsg(LOG_SDM, "Terminal count\n");

    flush();
    dmaActive = false;
    istr |= ISTR_E_INT;
    updateIrq();
}

void
SuperDMAC::writeMem(u32 addr, u8 value)
{
    // DMA reaches RAM only
    if (mem.inChipRam(addr) || mem.inSlowRam(addr) || mem.inFastRam(addr) ||
        mem.inMoboRam(addr) || mem.inZ3Ram(addr)) {

        mem.patch(addr, value);
    }
}

u8
SuperDMAC::readMem(u32 addr) const
{
    auto word = mem.spypeek16 <Accessor::CPU> (addr & ~1);
    return addr & 1 ? LO_BYTE(word) : HI_BYTE(word);
}

void
SuperDMAC::updateIrq()
{
    // INT2 is a level signal (see Motherboard::int2Line)
    if (irqLine()) paula.raiseIrq(IrqSource::PORTS);
}

}
