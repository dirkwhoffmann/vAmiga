// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "HdControllerTypes.h"
#include "SubComponent.h"
#include "ZorroHdBoard.h"
#include "utl/wrappers.h"

namespace vamiga {

/* The connection of a hard drive to the Amiga
 *
 * Each hard drive has a controller that holds the connection settings and
 * decides which hardware operates the drive. There are three options:
 *
 *     Zorro board : The controller's own Zorro II board (ZorroHdBoard). It
 *                   works on all models and brings its own device driver.
 *
 *     IDE         : The IDE port (AtaPort) of the A600, A1200, and A4000.
 *                   Available for hd0 and hd1 only.
 *
 *     SCSI        : The SCSI port (SuperDMAC) of the A3000. Drive hdn
 *                   becomes SCSI ID n.
 *
 * Drives on a built-in port are operated by Kickstart's scsi.device. If the
 * selected port is not available, the drive is connected to the Zorro board.
 *
 * The controller also tracks how far the operating system has come with the
 * drive (HdcState), no matter which path is used.
 */
class HdController final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::HdController,
            .name           = "HdCon0",
            .description    = "Hard Drive 0 Controller",
            .shell          = "hdcon0"
        },
        {
            .type           = Class::HdController,
            .name           = "HdCon1",
            .description    = "Hard Drive 1 Controller",
            .shell          = "hdcon1"
        },
        {
            .type           = Class::HdController,
            .name           = "HdCon2",
            .description    = "Hard Drive 2 Controller",
            .shell          = "hdcon2"
        },
        {
            .type           = Class::HdController,
            .name           = "HdCon3",
            .description    = "Hard Drive 3 Controller",
            .shell          = "hdcon3"
        }
    };

    Options options = {

        Opt::HDC_CONNECT,
        Opt::HDC_MB_LIMIT,
        Opt::HDC_TYPE,
        Opt::HDC_RDB_EMULATION
    };

public:

    utl::Backed<HdcInfo> info;
    utl::Backed<HdcMetrics> metrics;

private:

    // The connected hard drive
    class HardDrive &drive;

    // Current configuration
    HdcConfig config = {};

    // How far the operating system has come with the drive
    HdcState hdcState = HdcState::UNDETECTED;

public:

    // The Zorro board
    ZorroHdBoard board;


    //
    // Initializing
    //

public:

    HdController(Amiga& ref, HardDrive& hdr);

    HdController& operator= (const HdController& other) {

        CLONE(config)
        CLONE(hdcState)
        CLONE(board)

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

        << hdcState;

        if (isResetter(worker)) return;

        worker

        << config.connected
        << config.mbLimit
        << config.type
        << config.rdbEmulation;

    } SERIALIZERS(serialize);

    void _didReset(bool hard) override;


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

    const HdcConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt option, i64 value) override;


    //
    // Analyzing
    //

public:

    HdcInfo cacheInfo() const;
    HdcMetrics cacheMetrics() const;

    // Returns the current controller state
    HdcState getHdcState() const { return hdcState; }

    /* Checks whether the drive is connected to a built-in port
     *
     * This is the case if the selected port exists on the current model and
     * serves the drive. Otherwise (e.g., IDE on an A3000, or IDE for hd2),
     * the drive is connected to the Zorro board.
     */
    bool isNative() const;

    /* Informs whether the controller works with the installed Kickstart
     *
     * The Zorro board's driver depends on the Kickstart version. The built-in
     * controllers are operated by the Kickstart itself.
     */
    bool isCompatible() const;


    //
    // Tracking the drive state
    //

public:

    // Reports progress of the operating system (called by both paths)
    void changeHdcState(HdcState newState);

private:

    void resetHdcState();
};

}
