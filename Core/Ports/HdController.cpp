// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "HdController.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

HdController::HdController(Amiga& ref, HardDrive& hdr) :
SubComponent(ref, hdr.objid), drive(hdr), board(ref, *this, hdr)
{
    subComponents = std::vector<CoreComponent *> {

        &board
    };

    info.bind([this] { return cacheInfo(); } );
    metrics.bind([this] { return cacheMetrics(); } );
}

void
HdController::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("Connection");
        os << HdcTypeEnum::help(isNative() ? config.type : HdcType::ZORRO) << std::endl;
        os << tab("Drive state");
        os << HdcStateEnum::key(hdcState) << std::endl;
    }

    // Everything else is about the Zorro board
    if (category != Category::Config) board.dump(category, os);
}

HdcInfo
HdController::cacheInfo() const
{
    HdcInfo info;

    info.nr        = objid;
    info.pluggedIn = board.pluggedIn();
    info.native    = isNative();
    info.state     = getHdcState();

    return info;
}

HdcMetrics
HdController::cacheMetrics() const
{
    return board.getStats();
}

void
HdController::_didReset(bool hard)
{
    if (hard) resetHdcState();
}

i64
HdController::getOption(Opt option) const
{
    switch (option) {

        case Opt::HDC_CONNECT:       return (i64)config.connected;
        case Opt::HDC_MB_LIMIT:      return (i64)config.mbLimit;
        case Opt::HDC_TYPE:          return (i64)config.type;
        case Opt::HDC_RDB_EMULATION: return (i64)config.rdbEmulation;

        default:
            fatalError;
    }
}

void
HdController::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::HDC_CONNECT:
            return;

        case Opt::HDC_MB_LIMIT:

            if (value < 1 || value > 16384) {
                throw CoreError(CoreError::OPT_INV_ARG, "1...16384");
            }
            return;

        case Opt::HDC_TYPE:

            if (!HdcTypeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, HdcTypeEnum::keyList());
            }
            if (HdcType(value) != config.type && !isPoweredOff()) {
                throw CoreError(CoreError::OPT_LOCKED);
            }
            return;

        case Opt::HDC_RDB_EMULATION:

            if (bool(value) != config.rdbEmulation && !isPoweredOff()) {
                throw CoreError(CoreError::OPT_LOCKED);
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
HdController::setOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::HDC_CONNECT:

            if (bool(value) != config.connected) {

                if (value) {

                    /* The drive is left as it is. Connecting a controller
                     * used to furnish an empty slot with a blank 10 MB disk
                     * and format it, which put a disk nobody asked for in
                     * front of whatever was about to be attached. An empty
                     * connected drive is a state the controller already
                     * handles (see isConnected() below, which asks for a disk
                     * as well).
                     */
                    config.connected = true;
                    msgQueue.put(Msg::HDC_CONNECT, DriveMsg { i16(objid), true, 0, 0 } );

                } else {

                    config.connected = false;
                    drive.disconnect();
                    msgQueue.put(Msg::HDC_CONNECT, DriveMsg { i16(objid), false, 0, 0 } );
                }
            }
            return;

        case Opt::HDC_MB_LIMIT:

            config.mbLimit = isize(value);
            return;

        case Opt::HDC_TYPE:

            config.type = HdcType(value);
            return;

        case Opt::HDC_RDB_EMULATION:

            config.rdbEmulation = bool(value);
            return;

        default:
            fatalError;
    }
}

bool
HdController::isNative() const
{
    switch (config.type) {

        // The IDE port connects two drives, the SCSI port of the A3000 four
        case HdcType::IDE:  return motherboard.hasAta() && objid < 2;
        case HdcType::SCSI: return motherboard.hasSdmac();

        default:
            return false;
    }
}

bool
HdController::isCompatible() const
{
    return isNative() || board.isCompatible();
}

void
HdController::resetHdcState()
{
    hdcState = HdcState::UNDETECTED;
    msgQueue.put(Msg::HDC_STATE, HdcMsg { i16(objid), hdcState });
}

void
HdController::changeHdcState(HdcState newState)
{
    if (hdcState != newState) {

        logmsg(LOG_HDR, "Changing state to %s\n", HdcStateEnum::key(newState));

        hdcState = newState;
        msgQueue.put(Msg::HDC_STATE, HdcMsg { i16(objid), hdcState });
    }
}

}
