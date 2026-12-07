// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "BasicTypes.h"

namespace vamiga {

//
// Constants
//

// Status register
constexpr u8 ATA_STATUS_ERR     = 0x01;     // Error
constexpr u8 ATA_STATUS_DRQ     = 0x08;     // Data request
constexpr u8 ATA_STATUS_DSC     = 0x10;     // Device seek complete
constexpr u8 ATA_STATUS_DF      = 0x20;     // Device fault
constexpr u8 ATA_STATUS_DRDY    = 0x40;     // Device ready
constexpr u8 ATA_STATUS_BSY     = 0x80;     // Busy

// Error register
constexpr u8 ATA_ERROR_AMNF     = 0x01;     // Address mark not found
constexpr u8 ATA_ERROR_ABRT     = 0x04;     // Command aborted
constexpr u8 ATA_ERROR_IDNF     = 0x10;     // ID not found
constexpr u8 ATA_ERROR_UNC      = 0x40;     // Uncorrectable data error

// Device/Head register
constexpr u8 ATA_DEVHEAD_DEV    = 0x10;     // Device select
constexpr u8 ATA_DEVHEAD_LBA    = 0x40;     // LBA addressing

// Device control register
constexpr u8 ATA_DEVCTRL_NIEN   = 0x02;     // Interrupts disabled
constexpr u8 ATA_DEVCTRL_SRST   = 0x04;     // Software reset

// Commands
constexpr u8 ATA_CMD_RECALIBRATE    = 0x10;     // $10 - $1F
constexpr u8 ATA_CMD_READ           = 0x20;
constexpr u8 ATA_CMD_READ_NR        = 0x21;
constexpr u8 ATA_CMD_WRITE          = 0x30;
constexpr u8 ATA_CMD_WRITE_NR       = 0x31;
constexpr u8 ATA_CMD_VERIFY         = 0x40;
constexpr u8 ATA_CMD_VERIFY_NR      = 0x41;
constexpr u8 ATA_CMD_SEEK           = 0x70;     // $70 - $7F
constexpr u8 ATA_CMD_DIAGNOSTIC     = 0x90;
constexpr u8 ATA_CMD_INIT_PARAMS    = 0x91;
constexpr u8 ATA_CMD_READ_MULTIPLE  = 0xC4;
constexpr u8 ATA_CMD_WRITE_MULTIPLE = 0xC5;
constexpr u8 ATA_CMD_SET_MULTIPLE   = 0xC6;
constexpr u8 ATA_CMD_CHECK_POWER    = 0xE5;
constexpr u8 ATA_CMD_FLUSH_CACHE    = 0xE7;
constexpr u8 ATA_CMD_IDENTIFY       = 0xEC;
constexpr u8 ATA_CMD_SET_FEATURES   = 0xEF;


//
// Enumerations
//

/// Protocol phase of an ATA device.
enum class AtaPhase : long
{
    IDLE,           ///< Waiting for a command
    COMMAND,        ///< Executing a command (BSY)
    DATA_IN,        ///< Data is ready to be read by the host (DRQ)
    DATA_OUT,       ///< Data is expected from the host (DRQ)
    READING,        ///< Fetching the next block (BSY)
    WRITING,        ///< Storing the received block (BSY)
    RESET           ///< Executing a reset (BSY)
};

struct AtaPhaseEnum : utl::Reflectable<AtaPhaseEnum, AtaPhase>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(AtaPhase::RESET);

    static const char *_key(AtaPhase value)
    {
        switch (value) {

            case AtaPhase::IDLE:        return "IDLE";
            case AtaPhase::COMMAND:     return "COMMAND";
            case AtaPhase::DATA_IN:     return "DATA_IN";
            case AtaPhase::DATA_OUT:    return "DATA_OUT";
            case AtaPhase::READING:     return "READING";
            case AtaPhase::WRITING:     return "WRITING";
            case AtaPhase::RESET:       return "RESET";
        }
        return "???";
    }
    static const char *help(AtaPhase value)
    {
        return "";
    }
};

}
