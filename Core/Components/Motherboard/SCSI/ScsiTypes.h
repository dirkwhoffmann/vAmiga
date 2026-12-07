// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------
/// @file

#pragma once

#include "BasicTypes.h"

namespace vamiga {

//
// Enumerations
//

/** SCSI bus phase
 *
 *  The values of the information transfer phases match the encoding of the
 *  MSG, C/D, and I/O signals (MCI), which is how the WD33C93A reports them.
 */
enum class ScsiPhase : long
{
    DATA_OUT    = 0,    ///< Initiator sends data
    DATA_IN     = 1,    ///< Target sends data
    COMMAND     = 2,    ///< Initiator sends the command descriptor block
    STATUS      = 3,    ///< Target sends the status byte
    MSG_OUT     = 6,    ///< Initiator sends a message
    MSG_IN      = 7,    ///< Target sends a message
    BUS_FREE    = 8     ///< No target is connected
};

struct ScsiPhaseEnum : utl::Reflectable<ScsiPhaseEnum, ScsiPhase>
{
    static constexpr auto minVal = (long)ScsiPhase::DATA_OUT;
    static constexpr auto maxVal = (long)ScsiPhase::BUS_FREE;

    static const char *_key(ScsiPhase value)
    {
        switch (value) {

            case ScsiPhase::DATA_OUT:   return "DATA_OUT";
            case ScsiPhase::DATA_IN:    return "DATA_IN";
            case ScsiPhase::COMMAND:    return "COMMAND";
            case ScsiPhase::STATUS:     return "STATUS";
            case ScsiPhase::MSG_OUT:    return "MSG_OUT";
            case ScsiPhase::MSG_IN:     return "MSG_IN";
            case ScsiPhase::BUS_FREE:   return "BUS_FREE";
        }
        return "???";
    }
    static const char *help(ScsiPhase value)
    {
        return "";
    }
};

// Returns true if the target drives the data bus in this phase
inline bool isInputPhase(ScsiPhase p) { return long(p) & 1; }

// Returns true for the two data phases
inline bool isDataPhase(ScsiPhase p) { return p == ScsiPhase::DATA_OUT || p == ScsiPhase::DATA_IN; }


//
// Constants (ANSI X3.131-1994, SCSI-2)
//

// Status bytes
static constexpr u8 SCSI_STATUS_GOOD            = 0x00;
static constexpr u8 SCSI_STATUS_CHECK_CONDITION = 0x02;

// Messages
static constexpr u8 SCSI_MSG_COMMAND_COMPLETE   = 0x00;
static constexpr u8 SCSI_MSG_EXTENDED           = 0x01;
static constexpr u8 SCSI_MSG_ABORT              = 0x06;
static constexpr u8 SCSI_MSG_MESSAGE_REJECT     = 0x07;
static constexpr u8 SCSI_MSG_NOP                = 0x08;
static constexpr u8 SCSI_MSG_BUS_DEVICE_RESET   = 0x0C;
static constexpr u8 SCSI_MSG_IDENTIFY           = 0x80;
static constexpr u8 SCSI_EXT_SDTR               = 0x01;

// Sense keys
static constexpr u8 SCSI_SENSE_NO_SENSE         = 0x00;
static constexpr u8 SCSI_SENSE_MEDIUM_ERROR     = 0x03;
static constexpr u8 SCSI_SENSE_ILLEGAL_REQUEST  = 0x05;
static constexpr u8 SCSI_SENSE_UNIT_ATTENTION   = 0x06;
static constexpr u8 SCSI_SENSE_DATA_PROTECT     = 0x07;

// Additional sense codes
static constexpr u8 SCSI_ASC_WRITE_ERROR        = 0x0C;
static constexpr u8 SCSI_ASC_READ_ERROR         = 0x11;
static constexpr u8 SCSI_ASC_INVALID_OPCODE     = 0x20;
static constexpr u8 SCSI_ASC_LBA_OUT_OF_RANGE   = 0x21;
static constexpr u8 SCSI_ASC_INVALID_FIELD      = 0x24;
static constexpr u8 SCSI_ASC_LUN_NOT_SUPPORTED  = 0x25;
static constexpr u8 SCSI_ASC_WRITE_PROTECTED    = 0x27;
static constexpr u8 SCSI_ASC_POWER_ON_RESET     = 0x29;

}
