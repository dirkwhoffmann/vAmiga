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

i64
SuperDMAC::getOption(Opt option) const
{
    switch (option) {

        case Opt::SDMAC_REVISION:  return (long)config.revision;

        default:
            fatalError;
    }
}

void
SuperDMAC::checkOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::SDMAC_REVISION:

            if (!isPoweredOff()) {
                throw CoreError(CoreError::OPT_LOCKED);
            }
            if (!SDMACRevisionEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, SDMACRevisionEnum::keyList());
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
SuperDMAC::setOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::SDMAC_REVISION:

            config.revision = (SDMACRevision)value;
            mem.updateMemSrcTables();
            return;

        default:
            fatalError;
    }
}

void
SuperDMAC::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State || category == Category::Registers) {

        os << tab("DAWR");
        os << hex(dawr) << std::endl;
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
        os << std::endl;
        os << tab("WD33C93 SASR");
        os << hex(wd.sasr) << std::endl;
        os << tab("WD33C93 AUX");
        os << hex(wdPeekAux()) << std::endl;
        os << tab("WD33C93 INTRQ");
        os << bol(wd.intrq) << std::endl;
        os << std::endl;

        for (isize i = 0; i < 32; i += 8) {

            os << "    " << hex(u8(i)) << " : ";
            for (isize j = 0; j < 8; j++) os << hex(wd.regs[i + j]) << " ";
            os << std::endl;
        }
    }
}

bool
SuperDMAC::isPresent() const
{
    if (config.revision == SDMACRevision::NONE) return false;

    return amiga.getConfig().motherboard == Motherboard::A3000;
}

u16
SuperDMAC::istrValue() const
{
    u16 result = istr;

    if (wd.intrq) result |= ISTR_INTS | ISTR_INT_F | ISTR_INT_P;
    if (!dmaActive) result |= ISTR_FE_FLG;

    return result;
}

u8
SuperDMAC::peek8(u32 addr)
{
    switch (addr & 0xFFFF) {

        case 0x41: case 0x49: return wdPeekAux();
        case 0x43: case 0x47: return wdPeekData();

        default:
        {
            auto word = peek16(addr & 0xFFFE);
            return IS_EVEN(addr) ? HI_BYTE(word) : LO_BYTE(word);
        }
    }
}

u16
SuperDMAC::peek16(u32 addr)
{
    switch (addr & 0xFFFE) {

        case 0x12: case 0x16: case 0x1A: case 0x3E:

            strobe(addr);
            return 0;

        case 0x42: case 0x46:

            return wdPeekData();

        default:

            return spypeek16(addr);
    }
}

u8
SuperDMAC::spypeek8(u32 addr) const
{
    switch (addr & 0xFFFF) {

        case 0x41: case 0x49: return wdPeekAux();
        case 0x43: case 0x47: return wdSpypeekData();

        default:
        {
            auto word = spypeek16(addr & 0xFFFE);
            return IS_EVEN(addr) ? HI_BYTE(word) : LO_BYTE(word);
        }
    }
}

u16
SuperDMAC::spypeek16(u32 addr) const
{
    switch (addr & 0xFFFE) {

        case 0x02: return dawr;
        case 0x04: return HI_WORD(wtc);
        case 0x06: return LO_WORD(wtc);
        case 0x0A: return cntr;
        case 0x0C: return HI_WORD(acr);
        case 0x0E: return LO_WORD(acr);
        case 0x1E: return istrValue();
        case 0x40: case 0x48: return wdPeekAux();
        case 0x42: case 0x46: return wdSpypeekData();

        default:
            return 0;
    }
}

void
SuperDMAC::poke8(u32 addr, u8 value)
{
    logmsg(LOG_SDM, "poke8(%x, %02x)\n", addr, value);

    switch (addr & 0xFFFF) {

        case 0x41: case 0x49: wdPokeAddr(value); return;
        case 0x43: case 0x47: wdPokeData(value); return;

        default:
        {
            // Merge the byte into the addressed word register
            auto word = spypeek16(addr & 0xFFFE);
            word = u16(IS_EVEN(addr) ? REPLACE_HI(word, value) : REPLACE_LO(word, value));
            poke16(addr & 0xFFFE, word);
        }
    }
}

void
SuperDMAC::poke16(u32 addr, u16 value)
{
    logmsg(LOG_SDM, "poke16(%x, %04x)\n", addr, value);

    switch (addr & 0xFFFE) {

        case 0x02: dawr = value; return;
        case 0x04: wtc = REPLACE_HI_WORD(wtc, u32(value)); return;
        case 0x06: wtc = REPLACE_LO_WORD(wtc, u32(value)); return;
        case 0x0A: pokeCNTR(value); return;
        case 0x0C: acr = REPLACE_HI_WORD(acr, u32(value)); return;
        case 0x0E: acr = REPLACE_LO_WORD(acr, u32(value)); return;

        case 0x12: case 0x16: case 0x1A: case 0x3E: strobe(addr); return;

        case 0x40: case 0x48: wdPokeAddr(LO_BYTE(value)); return;
        case 0x42: case 0x46: wdPokeData(LO_BYTE(value)); return;

        default:
            return;
    }
}

void
SuperDMAC::pokeCNTR(u16 value)
{
    auto enabled = !(cntr & CNTR_INTEN) && (value & CNTR_INTEN);

    cntr = value;

    // Reset the SCSI peripheral if requested
    if (cntr & CNTR_PREST) wdReset();

    // Forward a pending interrupt if interrupts have just been enabled
    if (enabled && wd.intrq) paula.raiseIrq(IrqSource::PORTS);
}

void
SuperDMAC::strobe(u32 addr)
{
    switch (addr & 0xFFFE) {

        case 0x12: // ST_DMA

            logmsg(LOG_SDM, "ST_DMA (ACR = %x, WTC = %x)\n", acr, wtc);
            dmaActive = true;
            break;

        case 0x16: // FLUSH

            break;

        case 0x1A: // CINT

            istr = 0;
            break;

        case 0x3E: // SP_DMA

            dmaActive = false;
            break;

        default:
            break;
    }
}

void
SuperDMAC::wdReset()
{
    auto ownId = wd.regs[WD_OWN_ID];

    std::memset(wd.regs, 0, sizeof(wd.regs));
    wd.regs[WD_OWN_ID] = ownId;
    wd.sasr = 0;
    wd.intrq = false;
}

u8
SuperDMAC::wdPeekAux() const
{
    return wd.intrq ? WD_AUX_INT : 0;
}

u8
SuperDMAC::wdPeekData()
{
    auto result = wdSpypeekData();

    // Reading the status register clears the interrupt
    if (wd.sasr == WD_STATUS) wd.intrq = false;

    wdAdvance();
    return result;
}

u8
SuperDMAC::wdSpypeekData() const
{
    return wd.regs[wd.sasr & 0x1F];
}

void
SuperDMAC::wdPokeAddr(u8 value)
{
    wd.sasr = value & 0x1F;
}

void
SuperDMAC::wdPokeData(u8 value)
{
    logmsg(LOG_SDM, "WD33C93[%02x] = %02x\n", wd.sasr, value);

    switch (wd.sasr) {

        case WD_STATUS:
        case WD_AUX:

            // Read-only
            break;

        case WD_COMMAND:

            wd.regs[WD_COMMAND] = value;
            wdExecute(value);
            break;

        default:

            wd.regs[wd.sasr & 0x1F] = value;
    }

    wdAdvance();
}

void
SuperDMAC::wdExecute(u8 cmd)
{
    logmsg(LOG_SDM, "WD33C93 command %02x\n", cmd);

    switch (cmd & 0x7F) {

        case 0x00: // Reset
        {
            auto eaf = wd.regs[WD_OWN_ID] & 0x08;
            wdReset();
            wdComplete(eaf ? WD_ST_RESET_EAF : WD_ST_RESET);
            break;
        }
        case 0x06: // Select with ATN
        case 0x07: // Select without ATN
        case 0x08: // Select with ATN and transfer
        case 0x09: // Select without ATN and transfer

            // No target is connected
            wdComplete(WD_ST_TIMEOUT);
            break;

        default:

            wdComplete(WD_ST_INVALID);
            break;
    }
}

void
SuperDMAC::wdComplete(u8 status)
{
    wd.regs[WD_STATUS] = status;
    wd.intrq = true;

    // Forward the interrupt to Paula (INT2)
    if (cntr & CNTR_INTEN) paula.raiseIrq(IrqSource::PORTS);
}

void
SuperDMAC::wdAdvance()
{
    // The address register does not advance on these registers
    if (wd.sasr == WD_COMMAND || wd.sasr == WD_DATA || wd.sasr == WD_AUX) return;

    wd.sasr = (wd.sasr + 1) & 0x1F;
}

}
