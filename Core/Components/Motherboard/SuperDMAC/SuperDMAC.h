// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SuperDMACTypes.h"
#include "SubComponent.h"
#include "Wd33c93.h"

namespace vamiga {

/* The SuperDMAC is the SCSI DMA controller of the A3000. It connects a
 * WD33C93A SCSI bus interface controller to the system. Its registers are
 * longwords that repeat every $80 bytes inside the $DD0000 bank:
 *
 *     $00 : DAWR    DACK width (write only, not present in revision 04)
 *     $04 : WTC     Word transfer count (24 bit)
 *     $08 : CNTR    Control register
 *     $0C : ACR     Address counter (located in Ramsey)
 *     $10 : ST_DMA  Start DMA (strobe)
 *     $14 : FLUSH   Flush FIFO (strobe)
 *     $18 : CINT    Clear interrupts (strobe)
 *     $1C : ISTR    Interrupt status register (read only)
 *     $3C : SP_DMA  Stop DMA (strobe)
 *     $40 : WD33C93A port. A1 = 0 selects the address register (write) and
 *           the auxiliary status register (read), A1 = 1 selects the
 *           register the address register points to.
 *
 * The chip is a 32-bit port. Registers smaller than 32 bits sit in the low
 * order bits of the longword. The WD33C93A appears on D23-D16 and D7-D0.
 * Since the 68030 replicates the data of byte and word writes on all byte
 * lanes, every write to an 8-bit register takes the low byte.
 *
 * Strobe registers trigger with every read or write access. The FIFO is not
 * modeled as such. Bytes from the WD33C93A are packed into longwords, which
 * are written to the address counter as soon as they are complete. FLUSH
 * writes out an incomplete longword (one or two bytes as a word, three or
 * four as a longword). Data moves in bursts at a fixed rate.
 *
 * Sources: the ReSDMAC documentation (SDMAC.md) and the A3000 schematics.
 */
class SuperDMAC final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::SuperDMAC,
        .name           = "SuperDMAC",
        .description    = "SCSI Controller",
        .shell          = "sdmac"
    }};

    Options options = {

    };

    // Control register bits
    static constexpr u8 CNTR_TCEN    = 0x20;    // Terminal count enable
    static constexpr u8 CNTR_PREST   = 0x10;    // Peripheral reset
    static constexpr u8 CNTR_PDMD    = 0x08;    // Peripheral device mode (1 = SCSI)
    static constexpr u8 CNTR_INTEN   = 0x04;    // Interrupt enable
    static constexpr u8 CNTR_DDIR    = 0x02;    // DMA direction (1 = to the peripheral)
    static constexpr u8 CNTR_IO_DX   = 0x01;    // XT/AT interface polarity

    // Interrupt status register bits
    static constexpr u16 ISTR_INTX   = 0x100;   // XT/AT interrupt
    static constexpr u16 ISTR_INT_F  = 0x80;    // Interrupt follow
    static constexpr u16 ISTR_INTS   = 0x40;    // SCSI peripheral interrupt
    static constexpr u16 ISTR_E_INT  = 0x20;    // End-of-process interrupt
    static constexpr u16 ISTR_INT_P  = 0x10;    // Interrupt pending
    static constexpr u16 ISTR_UE_INT = 0x08;    // Under-run interrupt
    static constexpr u16 ISTR_OE_INT = 0x04;    // Over-run interrupt
    static constexpr u16 ISTR_FF_FLG = 0x02;    // FIFO full
    static constexpr u16 ISTR_FE_FLG = 0x01;    // FIFO empty

    // Bytes per DMA burst and the time a burst takes (about 3.5 MB/s)
    static constexpr isize burstSize = 64;
    static constexpr Cycle burstTime = USEC(18);

    // Registers
    u8 dawr = 0;
    u32 wtc = 0;
    u8 cntr = 0;
    u32 acr = 0;

    // Latched interrupt bits of the interrupt status register
    u16 istr = 0;

    // Indicates if a DMA transfer has been started
    bool dmaActive = false;

    // Bytes collected for the next longword and their number
    u32 latch = 0;
    isize latchCount = 0;

    // Bytes transferred since the start (the WTC counts words)
    i64 transferred = 0;

public:

    // The SCSI bus interface controller
    Wd33c93 wd = Wd33c93(amiga);


    //
    // Initializing
    //

public:

    SuperDMAC(Amiga& ref);

    SuperDMAC& operator= (const SuperDMAC& other) {

        CLONE(dawr)
        CLONE(wtc)
        CLONE(cntr)
        CLONE(acr)
        CLONE(istr)
        CLONE(dmaActive)
        CLONE(latch)
        CLONE(latchCount)
        CLONE(transferred)
        CLONE(wd)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        // The system reset line clears the chip (hard and soft resets)
        worker

        << dawr
        << wtc
        << cntr
        << acr
        << istr
        << dmaActive
        << latch
        << latchCount
        << transferred;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Analyzing
    //

public:

    // Checks whether a SuperDMAC is installed (decided by the motherboard)
    bool isPresent() const;

    // Returns the chip revision (decided by the motherboard)
    SDMACRevision getRevision() const;

    // Returns the state of the INT2 output
    bool irqLine() const { return istrValue() & ISTR_INT_P; }

private:

    // Returns the value of the interrupt status register
    u16 istrValue() const;


    //
    // Accessing registers
    //

public:

    // Accesses a register (addr is an address inside the $DD0000 bank)
    u8 peek8(u32 addr);
    u16 peek16(u32 addr);
    u32 peek32(u32 addr);
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);
    void poke32(u32 addr, u32 value);

private:

    // Reads or writes the longword at the given address
    u32 read(u32 addr);
    u32 spyread(u32 addr) const;
    void write(u32 addr, u32 value);

    // Writes the control register
    void pokeCNTR(u8 value);

    // Executes a strobe register
    void strobe(u32 reg);


    //
    // Performing DMA
    //

public:

    // Called by the WD33C93A when INTRQ or DRQ may have changed
    void wdChanged();

    // Moves a burst of data
    void serviceEvent();

private:

    // Moves a single byte between the WD33C93A and memory
    void transferByte();

    // Writes the collected bytes to memory
    void flush();

    // Ends a transfer at terminal count
    void terminalCount();

    // Accesses memory
    void writeMem(u32 addr, u8 value);
    u8 readMem(u32 addr) const;

    // Updates the interrupt line
    void updateIrq();
};

}
