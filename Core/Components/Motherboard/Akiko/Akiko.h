// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SubComponent.h"
#include "Eeprom.h"
#include "CdDrive.h"

namespace vamiga {

/* Akiko is the gate array of the CD32. The CPU sees the following registers:
 *
 *     $B80000 - $B80003 : Chip ID ($C0CACAFE)
 *     $B80004 - $B8002F : CD-ROM controller (see below)
 *     $B80030           : I2C bus, line levels    (bit 7 = SCL, bit 6 = SDA)
 *     $B80032           : I2C bus, data direction (1 = output)
 *     $B80038 - $B8003B : Chunky-to-planar converter
 *
 * The registers are mirrored every 64 bytes in the lower half of the bank. The
 * upper half reads as zero.
 *
 * Chunky-to-planar converter: The CPU writes eight longwords (32 pixels, one
 * byte each) and reads back eight longwords (one per bitplane, starting with
 * bitplane 0). Writing restarts the read sequence and vice versa. A sequence
 * advances when the least significant byte of the register is accessed. Hence,
 * a longword can be transferred in one, two, or four steps.
 *
 * I2C bus: The bus connects to a serial EEPROM (see Eeprom). The contents of
 * the EEPROM is kept in a file, if a path has been set. Like the contents of a
 * hard drive, it is no part of a snapshot. Otherwise, going back to an old
 * snapshot would delete all games saved in the meantime.
 *
 * CD-ROM controller: Akiko exchanges commands and replies with the drive (see
 * CdDrive), transfers sectors into memory, and collects the subcode data.
 *
 *     $04.L : INTREQ    Interrupt requests (read only)
 *     $08.L : INTENA    Interrupt enable bits
 *     $10.L : ADRDATA   Sector buffer (16 slots, 4 KB each)
 *     $14.L : ADRMISC   Base address of the following buffers:
 *                       $000 : Replies  (ring buffer, 256 bytes)
 *                       $100 : Subcode  (two buffers, 128 bytes each)
 *                       $200 : Commands (ring buffer, 256 bytes)
 *     $18.B : SUBCOFS   R: Subcode position    W: Clears the subcode interrupt
 *     $19.B : TXINX     R: Position in the command buffer
 *     $1A.B : RXINX     R: Position in the reply buffer
 *     $1D.B : TXCMP     W: Stop position in the command buffer
 *     $1F.B : RXCMP     W: Stop position in the reply buffer
 *     $20.W : PBX       Marks the slots to be filled with sectors
 *     $24.L : CONFIG    Configuration bits
 *     $28.B : PIO       Direct access to the drive if DMA is off
 *
 * If the TXD bit is set in CONFIG, commands are sent by DMA until TXINX reaches
 * TXCMP. If the RXD bit is set, replies are received by DMA until RXINX reaches
 * RXCMP. Both directions transfer one byte per scanline.
 *
 * If the ENABLE bit is set in CONFIG, data sectors are written into the slots
 * marked in PBX, starting with the highest slot number. The bit of a slot is
 * cleared when the slot has been filled. If no slot is available, the drive
 * waits. A slot has the following layout:
 *
 *     $000 : Three zero bytes, followed by the lower 5 bits of a sector counter
 *     $004 : Raw sector data, starting with byte 4
 *     $C00 : Error flags (146 bytes, always zero)
 *
 * If the SUBCODE bit is set in CONFIG, the subcode of each sector is written into
 * one of the two subcode buffers in turn. The 96 subcode bytes are followed by
 * the longword $FFFF0000. SUBCOFS points behind the most recent data. The
 * operating system ignores the contents and uses the interrupt as a clock.
 *
 * CD audio bypasses the audio filters of the Amiga. It is muted if port pin PA0
 * of CIA A is low. The hardware doesn't provide any other volume control.
 *
 * Akiko also provides the clock for the TOD counter of CIA A. It is derived
 * from HSYNC and emulates a VSYNC signal with a rate of 50 Hz or 60 Hz.
 */
class Akiko final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Akiko,
        .name           = "Akiko",
        .description    = "CD32 Gate Array",
        .shell          = "akiko"
    }};

    Options options = {

    };

    // Chunky-to-planar converter: Input, output, and the current positions
    u32 chunky[8] = {};
    u32 planar[8] = {};
    u8 c2pWrite = 0;
    u8 c2pRead = 0;

    // I2C bus: Values written into the level and the direction register
    u8 i2cData = 0;
    u8 i2cDir = 0;

    // The EEPROM storing high scores and saved games
    Eeprom eeprom;

    // The CD-ROM drive
    CdDrive drive;

    // The state of the drive as reported to the GUI
    utl::Backed<CdDriveInfo> info;

    // Indicates whether data has been read since the state was reported
    bool dataRead = false;

    /* Interrupt requests. The DRIVERECV bit is not stored here, because it
     * follows from the state of the drive (see getINTREQ).
     */
    u32 intreq = 0;

    // Controller registers
    u32 intena = 0;
    u32 addrData = 0;
    u32 addrMisc = 0;
    u32 config = 0;
    u16 pbx = 0;
    u8 subcodeOffset = 0;
    u8 txInx = 0;
    u8 rxInx = 0;
    u8 txCmp = 0;
    u8 rxCmp = 0;

    // Number of sectors transferred since the ENABLE bit has been set
    u32 sectorCounter = 0;

    // Number of scanlines until DMA starts after writing to TXCMP or RXCMP
    u8 txDelay = 0;
    u8 rxDelay = 0;

    // The last byte that has been received from the drive
    u8 lastRx = 0;

    // Number of scanlines since the last tick of the emulated VSYNC signal
    u16 vsyncCounter = 0;

    // The file storing the contents of the EEPROM (optional)
    fs::path nvramPath;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    Akiko& operator= (const Akiko& other) {

        CLONE_ARRAY(chunky)
        CLONE_ARRAY(planar)
        CLONE(c2pWrite)
        CLONE(c2pRead)
        CLONE(i2cData)
        CLONE(i2cDir)
        CLONE(eeprom)
        CLONE(drive)
        CLONE(intreq)
        CLONE(intena)
        CLONE(addrData)
        CLONE(addrMisc)
        CLONE(config)
        CLONE(pbx)
        CLONE(subcodeOffset)
        CLONE(txInx)
        CLONE(rxInx)
        CLONE(txCmp)
        CLONE(rxCmp)
        CLONE(sectorCounter)
        CLONE(txDelay)
        CLONE(rxDelay)
        CLONE(lastRx)
        CLONE(vsyncCounter)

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

        << chunky
        << planar
        << c2pWrite
        << c2pRead
        << i2cData
        << i2cDir
        << intreq
        << intena
        << addrData
        << addrMisc
        << config
        << pbx
        << subcodeOffset
        << txInx
        << rxInx
        << txCmp
        << rxCmp
        << sectorCounter
        << txDelay
        << rxDelay
        << lastRx
        << vsyncCounter;

        eeprom.serialize(worker);
        drive.serialize(worker);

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
    void _powerOn() override;
    void _powerOff() override;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Analyzing
    //

public:

    // Checks whether Akiko is installed (decided by the motherboard)
    bool isPresent() const;

    // Returns the most recently reported state of the drive
    CdDriveInfo getDriveInfo() const;

private:

    // Determines the state of the drive and informs the GUI about a change
    void updateDriveInfo();

public:

    // Returns the level of the interrupt line (connected to INT2)
    bool irqLine() const { return getINTREQ() & intena; }


    //
    // Accessing the $B80000 bank
    //

public:

    u8 peek8(u32 addr);
    u16 peek16(u32 addr);
    u32 peek32(u32 addr);
    u8 spypeek8(u32 addr) const;
    u16 spypeek16(u32 addr) const;
    void poke8(u32 addr, u8 value);
    void poke16(u32 addr, u16 value);
    void poke32(u32 addr, u32 value);


    //
    // Converting chunky pixels to planar data
    //

private:

    void pokeC2P(isize byte, u8 value);
    void convert();


    //
    // Handling discs
    //

public:

    // Returns the inserted disc or nullptr
    const CdImage *getDisc() const { return drive.getDisc(); }

    // Inserts a disc. Throws an exception if the image can't be used.
    void insertDisc(const fs::path &path);

    // Removes the disc
    void ejectDisc();


    //
    // Running the CD-ROM controller
    //

public:

    // Called by Agnus once per scanline
    void hsyncHandler();

private:

    u32 getINTREQ() const;
    u8 peekPIO();
    void pokePIO(u8 value);
    void pokeCONFIG(u32 value);

    // Transfers the next command or reply byte by DMA
    void transmitByte();
    void receiveByte();

    // Called when the pickup has reached the next sector
    void processSector();

    // Transfers a data sector into the next available slot
    bool transferSector();

    // Transfers the subcode of a sector into the next subcode buffer
    void transferSubcode(isize lba);

    // Passes a sector to the audio port
    void playSector(isize lba);

    // Fetches a byte from the drive
    u8 readDrive();

    // Accesses memory via DMA
    u8 readMem(u32 addr) const;
    void writeMem(u32 addr, u8 value);

    // Requests an interrupt if the interrupt line is active
    void updateIrq();


    //
    // Managing the EEPROM
    //

public:

    // Assigns a file to the EEPROM and reads in the contents, if it exists
    void setNvramPath(const fs::path &path);

private:

    // Transfers the values of the I2C registers to the bus
    void updateI2C();

    // Reads or writes the assigned file
    void loadNvram();
    void saveNvram();
};

}
