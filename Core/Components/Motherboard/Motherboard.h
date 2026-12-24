// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MotherboardTypes.h"
#include "SubComponent.h"
#include "Akiko.h"
#include "BatteryRam.h"
#include "CdtvDmac.h"
#include "FatGary.h"
#include "Gayle.h"
#include "Ramsey.h"
#include "SuperDMAC.h"
#include "IDEController.h"
#include "AtaPort.h"

namespace vamiga {

/* The motherboard owns the chips that are specific to a certain Amiga model.
 * The selected model decides which of these chips are present and which
 * revision they have:
 *
 *     Model   Fat Gary   Ramsey      SuperDMAC   IDE controller   Gayle   Zorro III
 *     ----------------------------------------------------------------------------
 *     A600    -          -           -           -                $D0     -
 *     A1200   -          -           -           -                $D1     -
 *     A3000   yes        Ramsey-04   SDMAC-04    -                -       yes
 *     A4000   yes (1)    Ramsey-07   -           yes              -       yes
 *     CD32    -          -           -           -                ID $F1  -
 *
 *     (1) Following UAE, the A4000 provides the registers of Fat Gary.
 *
 * The CD32 is the only model with an Akiko chip. The CDTV is the only model with
 * battery-backed memory and the DMA controller for the CD drive, which is seen
 * as a Zorro II board. All other models carry none of these chips.
 * Furthermore, the model decides about model specific details of the memory map
 * and the width of the data bus.
 *
 * On the A600 and the A1200, the $DE0000 bank belongs to Gayle (ID register).
 * Fat Gary and Ramsey share the $DE0000 bank. The motherboard decodes the bank
 * like UAE: The registers are mirrored every four bytes. Bytes 0 to 2 belong
 * to Fat Gary, byte 3 belongs to Ramsey. Writes beyond $DE8000 are ignored.
 */
class Motherboard final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Motherboard,
        .name           = "Motherboard",
        .description    = "Motherboard",
        .shell          = "motherboard"
    }};

    Options options = {

        Opt::MOBO_MODEL
    };

    // The current configuration
    MotherboardConfig config = {};

    /* Rom overlay latch of the CD32. A reset sets the latch, the first write
     * to CIA-A clears it. All other models control the overlay with the OVL
     * line of CIA-A (see romOverlay).
     */
    bool ovlLatch = true;

    // The state of the CD-ROM drive as reported to the GUI
    utl::Backed<CdDriveInfo> driveInfo;

public:

    // Model specific chips
    Akiko akiko = Akiko(amiga);
    BatteryRam batteryRam = BatteryRam(amiga);
    CdtvDmac dmac = CdtvDmac(amiga);
    FatGary fatGary = FatGary(amiga);
    Gayle gayle = Gayle(amiga);
    Ramsey ramsey = Ramsey(amiga);
    SuperDMAC sdmac = SuperDMAC(amiga);
    IDEController ide = IDEController(amiga);

    // The IDE channel (A600, A1200, A4000)
    AtaPort ata = AtaPort(amiga);


    //
    // Methods
    //

public:

    Motherboard(Amiga& ref);

    Motherboard& operator= (const Motherboard& other) {

        CLONE(akiko)
        CLONE(batteryRam)
        CLONE(dmac)
        CLONE(fatGary)
        CLONE(gayle)
        CLONE(ramsey)
        CLONE(sdmac)
        CLONE(ide)
        CLONE(ata)
        CLONE(config)
        CLONE(ovlLatch)

        return *this;
    }


    //
    // Methods from Serializable
    //

private:

    template <class T>
    void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << config.model
        << ovlLatch;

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
    void _powerOff() override;


    //
    // Methods from Configurable
    //

public:

    const MotherboardConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt option, i64 value) override;
    void setOption(Opt option, i64 value) override;


    //
    // Analyzing
    //

public:

    // Returns the motherboard model
    MotherboardModel getModel() const { return config.model; }

    // Checks which model specific chips and buses are present
    bool hasAkiko() const { return isCD32(); }
    bool hasFatGary() const;
    bool hasRamsey() const;
    bool hasSdmac() const;
    bool hasIde() const;
    bool hasGayle() const;
    bool hasZorro3() const;

    // Checks whether the machine is a CD32
    bool isCD32() const { return config.model == MotherboardModel::CD32; }

    // Checks whether the machine is a CDTV
    bool isCDTV() const { return config.model == MotherboardModel::CDTV; }

    // Checks whether the machine has a CD-ROM drive
    bool hasCdDrive() const { return isCD32() || isCDTV(); }

    // Checks whether the machine has an internal floppy drive
    bool hasInternalDrive() const { return !isCD32() && !isCDTV(); }

    // Checks whether the Gayle ID can be read at $DE1000 (A600, A1200, CD32)
    bool hasGayleId() const { return hasGayle() || isCD32(); }

    // Checks whether the motherboard has an IDE channel (A600, A1200, A4000)
    bool hasAta() const { return hasIde() || hasGayle(); }

    // Returns the revisions of the installed chips
    RamseyRevision ramseyRevision() const;
    SDMACRevision sdmacRevision() const;


    //
    // Managing the Rom overlay
    //

public:

    // Checks whether the Kickstart Rom is blended in at address 0
    bool romOverlay() const;

    // Called before the CPU writes into a CIA-A register
    void willPokeCIAA();


    //
    // Managing the CD-ROM drive
    //

public:

    /* Returns the inserted disc or nullptr. The disc is kept in all models. It is
     * shared by the drives of the CD32 and the CDTV, but only one of them is
     * connected.
     */
    const CdImage *getDisc() const { return akiko.getDisc(); }

    // Inserts a disc. Throws an exception if the image can't be used.
    void insertDisc(const fs::path &path);

    // Removes the disc
    void ejectDisc();

    // Continues with a copy of the inserted disc. The emulated machine doesn't notice.
    void switchDisc(const fs::path &copy);

    // Returns the most recently reported state of the drive
    CdDriveInfo getDriveInfo() const;

    // Determines the state of the drive and informs the GUI about a change
    void updateDriveInfo();

    /* Hands an audio sector over to the audio port. 'age' is the number of
     * scanlines that have passed since the sector has reached the pickup. The
     * volume changes gradually from 'vol1' to 'vol2'.
     */
    void playSector(const u8 *sector, double age, isize sectorsPerSecond,
                    float vol1 = 1.0f, float vol2 = 1.0f);


    //
    // Managing interrupts
    //

public:

    // Returns true if one of the model specific chips requests a level 2 interrupt
    bool int2Line() const;

    // Informs the IDE front end that the interrupt line of the ATA port has changed
    void updateAtaIrq();


    //
    // Accessing registers
    //

public:

    // Accesses the registers in the $DE0000 bank (Fat Gary and Ramsey, or the Gayle ID)
    u8 peek8(u32 addr);
    u8 spypeek8(u32 addr) const;
    void poke8(u32 addr, u8 value);
};

}
