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

namespace vamiga {

/* The SuperDMAC is the SCSI DMA controller of the A3000. It connects a
 * WD33C93 SCSI bus controller to the system and occupies the $DD0000 bank:
 *
 *     $DD0002 : DAWR    DACK width register
 *     $DD0004 : WTC     Word transfer count (long)
 *     $DD000A : CNTR    Control register
 *     $DD000C : ACR     Address count register (long)
 *     $DD0012 : ST_DMA  Start DMA (strobe)
 *     $DD0016 : FLUSH   Flush FIFO (strobe)
 *     $DD001A : CINT    Clear interrupts (strobe)
 *     $DD001E : ISTR    Interrupt status register
 *     $DD003E : SP_DMA  Stop DMA (strobe)
 *     $DD0041 : SASR    WD33C93 address register (write)
 *                       WD33C93 auxiliary status register (read)
 *     $DD0043 : SCMD    WD33C93 data register
 *
 * The emulation is a stub. No SCSI targets are connected, so every selection
 * times out, and DMA transfers are never carried out. The WD33C93 completes
 * each command immediately and signals the completion with an interrupt.
 *
 * The WD33C93 lives in a struct of its own. The SuperDMAC accesses it through
 * the wd... functions, only. Hence, the chip can be moved into a component of
 * its own once it is needed elsewhere (e.g., by an A2091 board).
 */
class SuperDMAC final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::SuperDMAC,
        .name           = "SuperDMAC",
        .description    = "SCSI Controller",
        .shell          = "sdmac"
    }};

    Options options = {

        Opt::SDMAC_REVISION
    };

    // Control register bits
    static constexpr u16 CNTR_TCEN   = 0x80;    // Terminal count enable
    static constexpr u16 CNTR_PREST  = 0x40;    // Peripheral reset
    static constexpr u16 CNTR_PDMD   = 0x20;    // Peripheral device mode
    static constexpr u16 CNTR_INTEN  = 0x10;    // Interrupt enable
    static constexpr u16 CNTR_DDIR   = 0x08;    // DMA direction

    // Interrupt status register bits
    static constexpr u16 ISTR_INT_F  = 0x80;    // Interrupt follow
    static constexpr u16 ISTR_INTS   = 0x40;    // SCSI peripheral interrupt
    static constexpr u16 ISTR_E_INT  = 0x20;    // End-of-process interrupt
    static constexpr u16 ISTR_INT_P  = 0x10;    // Interrupt pending
    static constexpr u16 ISTR_UE_INT = 0x08;    // Under-run interrupt
    static constexpr u16 ISTR_OE_INT = 0x04;    // Over-run interrupt
    static constexpr u16 ISTR_FF_FLG = 0x02;    // FIFO full
    static constexpr u16 ISTR_FE_FLG = 0x01;    // FIFO empty

    // WD33C93 registers
    static constexpr u8 WD_OWN_ID    = 0x00;
    static constexpr u8 WD_STATUS    = 0x17;
    static constexpr u8 WD_COMMAND   = 0x18;
    static constexpr u8 WD_DATA      = 0x19;
    static constexpr u8 WD_AUX       = 0x1F;

    // WD33C93 auxiliary status bits
    static constexpr u8 WD_AUX_INT   = 0x80;    // Interrupt pending

    // WD33C93 status codes
    static constexpr u8 WD_ST_RESET     = 0x00; // Reset completed
    static constexpr u8 WD_ST_RESET_EAF = 0x01; // Reset completed (advanced)
    static constexpr u8 WD_ST_INVALID   = 0x40; // Invalid command
    static constexpr u8 WD_ST_TIMEOUT   = 0x42; // Selection timeout

    // The current configuration
    SuperDMACConfig config = {};

    // SuperDMAC registers
    u16 dawr = 0;
    u32 wtc = 0;
    u16 cntr = 0;
    u32 acr = 0;
    u16 istr = 0;

    // Indicates if a DMA transfer has been started
    bool dmaActive = false;

    // WD33C93 state
    struct {

        // Register file
        u8 regs[32];

        // Selected register (SASR)
        u8 sasr;

        // Interrupt request line
        bool intrq;

    } wd = {};


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    SuperDMAC& operator= (const SuperDMAC& other) {

        CLONE(dawr)
        CLONE(wtc)
        CLONE(cntr)
        CLONE(acr)
        CLONE(istr)
        CLONE(dmaActive)
        CLONE_ARRAY(wd.regs)
        CLONE(wd.sasr)
        CLONE(wd.intrq)

        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        worker

        << dawr
        << wtc
        << cntr
        << acr
        << istr
        << dmaActive
        << wd.regs
        << wd.sasr
        << wd.intrq;

        if (isResetter(worker)) return;

        worker

        << config.revision;
    }

    void operator << (SerResetter &worker) override { serialize(worker); }
    void operator << (SerChecker &worker) override { serialize(worker); }
    void operator << (SerCounter &worker) override { serialize(worker); }
    void operator << (SerReader &worker) override { serialize(worker); }
    void operator << (SerWriter &worker) override { serialize(worker); }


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

    const SuperDMACConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt option, i64 value) override;
    void setOption(Opt option, i64 value) override;


    //
    // Analyzing
    //

public:

    // Checks whether a SuperDMAC is installed
    bool isPresent() const { return config.revision != SDMACRevision::NONE; }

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
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);

private:

    // Writes the control register
    void pokeCNTR(u16 value);

    // Executes a strobe register
    void strobe(u32 addr);


    //
    // Emulating the WD33C93
    //

private:

    // Resets the chip
    void wdReset();

    // Reads or writes the auxiliary status register or the data register
    u8 wdPeekAux() const;
    u8 wdPeekData();
    u8 wdSpypeekData() const;
    void wdPokeAddr(u8 value);
    void wdPokeData(u8 value);

    // Executes a command
    void wdExecute(u8 cmd);

    // Completes a command by setting the status and raising an interrupt
    void wdComplete(u8 status);

    // Advances the address register after a data register access
    void wdAdvance();
};

}
