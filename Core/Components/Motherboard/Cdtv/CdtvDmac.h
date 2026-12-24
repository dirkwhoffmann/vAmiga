// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "ZorroBoard.h"
#include "CdDriveTypes.h"
#include "CdtvDrive.h"
#include "TriPort.h"

namespace vamiga {

/* The DMA controller of the CDTV (DMAC, 390537). It connects the CD drive to the
 * system and also provides the interface to the 6525 (TriPort). Although it is
 * soldered to the motherboard, the operating system sees it as a Zorro II board,
 * which is usually mapped to $E90000:
 *
 *     $00 - $3F : Autoconfig data
 *     $41       : ISTR    Interrupt status register (read only)
 *     $43       : CNTR    Control register
 *     $80 - $83 : WTC     Word transfer count
 *     $84 - $87 : ACR     Address counter
 *     $8E - $8F : DAWR    DACK width
 *     $91, $93  : WD33C93 SCSI controller (optional, not present)
 *     $A1       : CD drive (writes a command byte, reads a reply byte)
 *     $A3 - $A7 : XT interface (not connected)
 *     $B1 - $BF : 6525 (odd addresses)
 *     $E0       : ST_DMA  Start DMA (strobe)
 *     $E2       : SP_DMA  Stop DMA (strobe)
 *     $E4       : CINT    Clear interrupts (strobe)
 *     $E8       : FLUSH   Flush FIFO (strobe)
 *
 * DMA moves data from the sector buffer of the drive into memory. If the TCEN bit
 * is set in the control register, the transfer ends when the word transfer count
 * has reached zero. The driver usually splits a read operation into several
 * transfers, because the requested data doesn't have to start or end at a sector
 * boundary.
 *
 * The chip is the predecessor of the SuperDMAC. It works in a similar way, but
 * the registers and the bits in the control register are arranged differently.
 *
 * The 6525 is wired up as follows. All lines of the drive are active low:
 *
 *     PA0 - PA7 : Subcode data
 *     PB0       : CMD     Data on the bus is a command
 *     PB1       : ENABLE  Enables the drive
 *     PB5       : Volume data
 *     PB6       : Volume shift clock
 *     PB7       : Volume latch
 *     PC0       : SBCP    Subcode byte available
 *     PC1       : SCOR    Start of a subcode frame
 *     PC2       : STCH    Drive status has changed
 *     PC3       : STEN    Reply byte available
 *
 * Both chips share the INT2 line.
 */
class CdtvDmac final : public ZorroBoard {

    Descriptions descriptions = {{

        .type           = Class::CdtvDmac,
        .name           = "CdtvDmac",
        .description    = "CDTV DMA Controller",
        .shell          = "dmac"
    }};

    Options options = {

    };

    // Control register bits
    static constexpr u8 CNTR_TCEN    = 0x80;    // Terminal count enable
    static constexpr u8 CNTR_PREST   = 0x40;    // Peripheral reset
    static constexpr u8 CNTR_PDMD    = 0x20;    // Peripheral device mode (1 = SCSI)
    static constexpr u8 CNTR_INTEN   = 0x10;    // Interrupt enable
    static constexpr u8 CNTR_DDIR    = 0x08;    // DMA direction (1 = to the peripheral)

    // Interrupt status register bits
    static constexpr u8 ISTR_E_INT   = 0x20;    // End-of-process interrupt
    static constexpr u8 ISTR_INT_P   = 0x10;    // Interrupt pending
    static constexpr u8 ISTR_FE_FLG  = 0x01;    // FIFO empty

    // Interrupt inputs of the 6525
    static constexpr isize SBCP = 0;
    static constexpr isize SCOR = 1;
    static constexpr isize STCH = 2;
    static constexpr isize STEN = 3;

    /* Number of words transferred per scanline. The number is an estimate. It is
     * large enough to empty the sector buffer before the next sector arrives.
     */
    static constexpr isize WORDS_PER_LINE = 16;

    /* Number of subcode symbols per sector. The first two form a sync pattern,
     * which is signaled on the SCOR line. All others are signaled on the SBCP line.
     */
    static constexpr isize SYMBOLS = CdImage::SUBCODE_SIZE + 2;

    // Number of scanlines a status line is pulled low
    static constexpr u8 PULSE_LEN = 2;

    // Registers
    u8 istr = 0;
    u8 cntr = 0;
    u32 wtc = 0;
    u32 acr = 0;
    u16 dawr = 0;

    // Indicates if a DMA transfer has been started
    bool dmaActive = false;

    // Remaining scanlines until the status lines are released
    u8 pulse[5] = {};

    // Shift register and latch of the volume control
    u16 volumeShifter = 0;
    u16 volume = 0;

    // Volume at the end of the most recently played sector
    u16 playedVolume = 0;

    // The subcode data being transmitted and the clock generating the byte rate
    u8 subcode[CdImage::SUBCODE_SIZE] = {};
    u8 subcodePos = CdImage::SUBCODE_SIZE;
    u32 subcodeClock = 0;

    // The port chip and the CD drive
    TriPort tpi;
    CdtvDrive drive;

    // Number of subcode frames (used to update the drive info regularly)
    u8 frameCounter = 0;

    // Indicates whether data has been transferred since the state was polled
    bool dataRead = false;


    //
    // Methods
    //

public:

    using ZorroBoard::ZorroBoard;

    CdtvDmac& operator= (const CdtvDmac& other) {

        CLONE(baseAddr)
        CLONE(state)
        CLONE(istr)
        CLONE(cntr)
        CLONE(wtc)
        CLONE(acr)
        CLONE(dawr)
        CLONE(dmaActive)
        CLONE_ARRAY(pulse)
        CLONE(volumeShifter)
        CLONE(volume)
        CLONE(playedVolume)
        CLONE_ARRAY(subcode)
        CLONE(subcodePos)
        CLONE(subcodeClock)
        CLONE(tpi)
        CLONE(drive)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        worker

        << baseAddr
        << state
        << istr
        << cntr
        << wtc
        << acr
        << dawr
        << dmaActive
        << pulse
        << volumeShifter
        << volume
        << playedVolume
        << subcode
        << subcodePos
        << subcodeClock;

        tpi.serialize(worker);
        drive.serialize(worker, amiga);

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;
    void _didLoad() override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Methods from ZorroBoard
    //

public:

    virtual bool pluggedIn() const override;
    virtual isize pages() const override         { return 1; }
    virtual u8 type() const override             { return ERT_ZORROII; }
    virtual u8 product() const override          { return 0x03; }
    virtual u8 flags() const override            { return ERFF_NOSHUTUP; }
    virtual u16 manufacturer() const override    { return 0x0202; }
    virtual u32 serialNumber() const override    { return 0; }
    virtual u16 initDiagVec() const override     { return 0; }
    virtual string vendorName() const override   { return "Commodore"; }
    virtual string productName() const override  { return "CDTV DMA controller"; }
    virtual string revisionName() const override { return "-"; }

private:

    void updateMemSrcTables() override;


    //
    // Analyzing
    //

public:

    // Returns the CD drive
    const CdtvDrive &getDrive() const { return drive; }

    // Returns the activity of the drive since the last call
    CdDriveState pollDriveState();

    // Returns the volume of the CD audio (0 - 1023)
    isize getVolume() const { return volume; }

    // Returns true if one of the chips requests a level 2 interrupt
    bool irqLine() const { return dmacIrq() || tpi.irqLine(); }

private:

    // Returns true if the DMA controller requests an interrupt
    bool dmacIrq() const { return (cntr & CNTR_INTEN) && (istr & ISTR_E_INT); }

    // Computes the value of the interrupt status register
    u8 istrValue() const;


    //
    // Accessing the board
    //

public:

    u8 peek8(u32 addr) override;
    u16 peek16(u32 addr) override;
    u8 spypeek8(u32 addr) const override;
    u16 spypeek16(u32 addr) const override;
    void poke8(u32 addr, u8 value) override;
    void poke16(u32 addr, u16 value) override;

private:

    void pokeCNTR(u8 value);
    void pokeTriPort(isize reg, u8 value);


    //
    // Running the device
    //

public:

    // Called once per scanline
    void hsyncHandler();

    // Inserts a disc (nullptr = eject). Called by the motherboard.
    void setDisc(std::shared_ptr<CdImage> disc) { drive.setDisc(disc); }
    void switchDisc(std::shared_ptr<CdImage> copy) { drive.switchDisc(copy); }

    // Processes a media key. Called by the keyboard.
    void pressMediaKey(MediaKey key) { drive.pressMediaKey(key); }

private:

    // Moves data from the drive into memory
    void transferData();
    void writeMem(u32 addr, u8 value);

    // Plays a sector and starts transmitting its subcode data
    void processAudio(isize lba);

    // Transmits the next subcode byte if it is due
    void transmitSubcode(isize linesPerSecond);

    // Pulls one of the status lines low for a short period of time
    void pullLine(isize nr);

    // Raises an interrupt if necessary
    void updateIrq();
};

}
