// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Paula.h"
#include "Agnus.h"
#include "CIA.h"
#include "ControlPort.h"
#include "Motherboard.h"

namespace vamiga {

void
Paula::pokeDMACON(u16 value)
{
    logmsg(LOG_AUDREG, "pokeDMACON(%x)\n", value);

    u16 oldValue = dmacon;

    if (value & 0x8000) dmacon |= (value & 0x07FF); else dmacon &= ~value;

    // Inform the audio state machines about changed DMA enable bits
    auto oldDma = (oldValue & DMAEN) ? oldValue : 0;
    auto newDma = (dmacon & DMAEN) ? dmacon : 0;
    auto diff = oldDma ^ newDma;

    if (diff & AUD0EN) (newDma & AUD0EN) ? channel0.enableDMA() : channel0.disableDMA();
    if (diff & AUD1EN) (newDma & AUD1EN) ? channel1.enableDMA() : channel1.disableDMA();
    if (diff & AUD2EN) (newDma & AUD2EN) ? channel2.enableDMA() : channel2.disableDMA();
    if (diff & AUD3EN) (newDma & AUD3EN) ? channel3.enableDMA() : channel3.disableDMA();
}

u16
Paula::peekADKCONR() const
{
    logmsg(LOG_AUDREG, "peekADKCON() = %x\n", adkcon);
    
    return adkcon;
}

void
Paula::pokeADKCON(u16 value)
{
    logmsg(LOG_AUDREG, "pokeADKCON(%x)\n", value);

    bool set = value & 0x8000;
    bool clr = !set;
    
    // Report unusual values
    if (set && (GET_BIT(value, 13) || GET_BIT(value, 14))) {
        xfiles("ADKCON: PRECOMP set (%x)\n", value);
    }
    if (clr && GET_BIT(value, 12)) {
        xfiles("ADKCON: MFMPREC cleared (GCR) (%x)\n", value);
    }
    if (set && GET_BIT(value, 9)) {
        xfiles("ADKCON: MSBSYNC set (GCR) (%x)\n", value);
    }
    if (clr && GET_BIT(value, 8)) {
        xfiles("ADKCON: FAST cleared (GCR) (%x)\n", value);
    }

    if (set) adkcon |= (value & 0x7FFF); else adkcon &= ~value;

    // Take care of a possible change of the UARTBRK bit
    uart.updateTXD();

    if (adkcon & 0b1110111) {
        logmsg(LOG_AUDREG, "ADKCON MODULATION: %x\n", adkcon);
    }
}

u16
Paula::peekINTREQR() const
{
    logmsg(LOG_INTREG, "peekINTREQR(): %x (INTENA = %x)\n", intreq, intena);

    return intreq;
}

template <Accessor s> void
Paula::pokeINTREQ(u16 value)
{
    logmsg(LOG_INTREG, "pokeINTREQ(%x) (INTENA = %x INTREQ = %x)\n", value, intena, intreq);

    switch (cpu.getConfig().revision) {
            
        case CPURev::M68000:
        case CPURev::M68010:
            
            agnus.recordRegisterChange(DMA_CYCLES(1), Reg::INTREQ, value);
            break;
            
        default:
            
            setINTREQ(value);
            break;
    }
}

void
Paula::setINTREQ(bool setclr, u16 value)
{
    assert(!(value & 0x8000));

    logmsg(LOG_INTREG, "setINTREQ(%d,%x)\n", setclr, value);

    if (setclr) {
        intreq |= value;
    } else {
        intreq &= ~value;
    }

    if (ciaa.getIrq() == 0) SET_BIT(intreq, 3);
    if (ciab.getIrq() == 0) SET_BIT(intreq, 13);
    if (motherboard.int2Line()) SET_BIT(intreq, 3);

    checkInterrupt();
}

u16
Paula::peekINTENAR() const
{
    logmsg(LOG_INTREG, "peekINTENAR(): %x (INTREQ = %x)\n", intena, intreq);

    return intena;
}

template <Accessor s> void
Paula::pokeINTENA(u16 value)
{
    logmsg(LOG_INTREG, "pokeINTENA(%x)\n", value);

    agnus.recordRegisterChange(DMA_CYCLES(1), Reg::INTENA, value);
}

void
Paula::setINTENA(bool setclr, u16 value)
{
    assert(!(value & 0x8000));

    logmsg(LOG_INTREG, "setINTENA(%d,%x)\n", setclr, value);

    if (setclr) intena |= value; else intena &= ~value;
    checkInterrupt();
}

template <isize x> u16
Paula::peekPOTxDAT() const
{
    u16 result;
    
    if constexpr (x == 0) result = HI_LO(potCntY0, potCntX0);
    if constexpr (x == 1) result = HI_LO(potCntY1, potCntX1);

    logmsg(LOG_POTREG, "peekPOT%tdDAT() = %x\n", x, result);
    return result;
}

u16
Paula::peekPOTGOR() const
{
    u16 result = 0;

    REPLACE_BIT(result, 14, chargeY1 >= 1.0);
    REPLACE_BIT(result, 12, chargeX1 >= 1.0);
    REPLACE_BIT(result, 10, chargeY0 >= 1.0);
    REPLACE_BIT(result,  8, chargeX0 >= 1.0);

    logmsg(LOG_POT, "charges: %f %f %f %f\n", chargeY1, chargeX1, chargeY0, chargeX0);
    
    // A connected device may force the output level to a specific value
    controlPort1.changePotgo(result);
    controlPort2.changePotgo(result);

    logmsg(LOG_POTREG, "peekPOTGOR() = %x (potgo = %x)\n", result, potgo);
    return result;
}

void
Paula::pokePOTGO(u16 value)
{
    logmsg(LOG_POTREG, "pokePOTGO(%x)\n", value);

    potgo = value;

    controlPort1.updatePins();
    controlPort2.updatePins();

    // Take care of bits that are configured as outputs
    if (GET_BIT(value, 9))  chargeX0 = GET_BIT(value, 8)  ? 1.0 : 0.0;
    if (GET_BIT(value, 11)) chargeY0 = GET_BIT(value, 10) ? 1.0 : 0.0;
    if (GET_BIT(value, 13)) chargeX1 = GET_BIT(value, 12) ? 1.0 : 0.0;
    if (GET_BIT(value, 15)) chargeY1 = GET_BIT(value, 14) ? 1.0 : 0.0;

    // Check the START bit
    if (GET_BIT(value, 0)) {

        logmsg(LOG_POT, "Starting potentiometer scan procedure\n");

        // Clear potentiometer counters
        potCntX0 = 0;
        potCntY0 = 0;
        potCntX1 = 0;
        potCntY1 = 0;

        // Schedule the first DISCHARGE event
        agnus.schedulePos<SLOT_POT>(agnus.pos.v, PAL::HPOS_MAX, POT_DISCHARGE, 8);
    }
}

template void Paula::pokeINTREQ<Accessor::CPU>(u16 value);
template void Paula::pokeINTREQ<Accessor::AGNUS>(u16 value);
template void Paula::pokeINTENA<Accessor::CPU>(u16 value);
template void Paula::pokeINTENA<Accessor::AGNUS>(u16 value);
template u16 Paula::peekPOTxDAT<0>() const;
template u16 Paula::peekPOTxDAT<1>() const;

}
