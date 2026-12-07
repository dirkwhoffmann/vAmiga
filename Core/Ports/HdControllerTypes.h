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
// Constants
//

/// Constants from exec/errors.h
constexpr i8    IOERR_OPENFAIL      = -1;
constexpr i8    IOERR_ABORTED       = -2;  ///< IO error: The request was aborted
constexpr i8    IOERR_NOCMD         = -3;  ///< IO error: Unknown command
constexpr i8    IOERR_BADLENGTH     = -4;  ///< IO error: Invalid length
constexpr i8    IOERR_BADADDRESS    = -5;  ///< IO error: Invalid address
constexpr i8    IOERR_UNITBUSY      = -6;  ///< IO error: The unit is busy
constexpr i8    IOERR_SELFTEST      = -7;  ///< IO error: The self test failed
constexpr i8    TDERR_WRITEPROT     = 28;   ///< The disk is write protected (trackdisk.device)
constexpr i8    TDERR_DISKCHANGED   = 29;   ///< No disk in the drive (trackdisk.device)

/// Answer to TD_GETDRIVETYPE from a device that understands the NSD commands
constexpr u32   DRIVE_NEWSTYLE      = 0x4E535459;   // 'NSTY'

/// Device type reported by NSCMD_DEVICEQUERY
constexpr u16   NSDEVTYPE_TRACKDISK = 5;

/// Size of the NSDeviceQueryResult structure this device fills in
constexpr u32   NSD_QUERY_SIZE      = 16;

/// Size of the DriveGeometry structure this device fills in
constexpr u32   DG_SIZE             = 32;

/// Device type reported by TD_GETGEOMETRY
constexpr u8    DG_DIRECT_ACCESS    = 0;

/// Offsets into the IOStdReq struct
constexpr u32   IO_COMMAND          = 0x1C;
constexpr u32   IO_ERROR            = 0x1F;  ///< Offset of the IORequest error field
constexpr u32   IO_ACTUAL           = 0x20;  ///< Offset of the IORequest actual field
constexpr u32   IO_LENGTH           = 0x24;  ///< Offset of the IORequest length field
constexpr u32   IO_DATA             = 0x28;  ///< Offset of the IORequest data pointer
constexpr u32   IO_OFFSET           = 0x2C;  ///< Offset of the IORequest offset field


//
// Enumerations
//

/// Command of the hard drive controller.
enum class IoCommand
{
    // Standard commands
    INVALID,            // 0
    RESET,              // 1
    READ,               // 2
    WRITE,              // 3
    UPDATE,             // 4
    CLEAR,              // 5
    STOP,               // 6
    START,              // 7
    FLUSH,              // 8
    
    // Nonstandard commands
    TD_MOTOR,           // 9
    TD_SEEK,            // 10
    TD_FORMAT,          // 11
    TD_REMOVE,          // 12
    TD_CHANGENUM,       // 13
    TD_CHANGESTATE,     // 14
    TD_PROTSTATUS,      // 15
    TD_RAWREAD,         // 16
    TD_RAWWRITE,        // 17
    TD_GETDRIVETYPE,    // 18
    TD_GETNUMTRACKS,    // 19
    TD_ADDCHANGEINT,    // 20
    TD_REMCHANGEINT,    // 21
    TD_GETGEOMETRY,     // 22
    TD_EJECT,           // 23

    /* 64-bit commands (TD64)
     *
     * They begin where the trackdisk commands end, at what trackdisk.h calls
     * TD_LASTCOMM, and carry the high 32 bits of the offset in io_Actual.
     * That is how a drive beyond 4 GB is addressed at all: io_Offset is a
     * 32-bit field and always will be.
     */
    TD_READ64,          // 24
    TD_WRITE64,         // 25
    TD_SEEK64,          // 26
    TD_FORMAT64,        // 27
    HD_SCSICMD,         // 28 (not supported)

    /* New Style Device commands
     *
     * The same four 64-bit commands under different numbers, plus the query
     * that tells a caller which commands a device understands. They live
     * outside the trackdisk command space, which is why they lie beyond the
     * range this enum calls valid.
     */
    NSD_DEVICEQUERY     = 0x4000,
    NSD_TD_READ64       = 0xC000,
    NSD_TD_WRITE64      = 0xC001,
    NSD_TD_SEEK64       = 0xC002,
    NSD_TD_FORMAT64     = 0xC003
};

struct IoCommandEnum : utl::Reflectable<IoCommandEnum, IoCommand>
{
    static constexpr long minVal = 0;
    // The NSD commands are deliberately outside this range (see IoCommand)
    static constexpr long maxVal = long(IoCommand::HD_SCSICMD);
    
    static const char *_key(IoCommand value)
    {
        switch (value) {
                
            case IoCommand::INVALID:           return "INVALID";
            case IoCommand::RESET:             return "RESET";
            case IoCommand::READ:              return "READ";
            case IoCommand::WRITE:             return "WRITE";
            case IoCommand::UPDATE:            return "UPDATE";
            case IoCommand::CLEAR:             return "CLEAR";
            case IoCommand::STOP:              return "STOP";
            case IoCommand::START:             return "START";
            case IoCommand::FLUSH:             return "FLUSH";
                
            case IoCommand::TD_MOTOR:          return "TD_MOTOR";
            case IoCommand::TD_SEEK:           return "TD_SEEK";
            case IoCommand::TD_FORMAT:         return "TD_FORMAT";
            case IoCommand::TD_REMOVE:         return "TD_REMOVE";
            case IoCommand::TD_CHANGENUM:      return "TD_CHANGENUM";
            case IoCommand::TD_CHANGESTATE:    return "TD_CHANGESTATE";
            case IoCommand::TD_PROTSTATUS:     return "TD_PROTSTATUS";
            case IoCommand::TD_RAWREAD:        return "TD_RAWREAD";
            case IoCommand::TD_RAWWRITE:       return "TD_RAWWRITE";
            case IoCommand::TD_GETDRIVETYPE:   return "TD_GETDRIVETYPE";
            case IoCommand::TD_GETNUMTRACKS:   return "TD_GETNUMTRACKS";
            case IoCommand::TD_ADDCHANGEINT:   return "TD_ADDCHANGEINT";
            case IoCommand::TD_REMCHANGEINT:   return "TD_REMCHANGEINT";
            case IoCommand::TD_GETGEOMETRY:    return "TD_GETGEOMETRY";
            case IoCommand::TD_EJECT:          return "TD_EJECT";
            case IoCommand::TD_READ64:         return "TD_READ64";
            case IoCommand::TD_WRITE64:        return "TD_WRITE64";
            case IoCommand::TD_SEEK64:         return "TD_SEEK64";
            case IoCommand::TD_FORMAT64:       return "TD_FORMAT64";
            case IoCommand::HD_SCSICMD:        return "HD_SCSICMD";

            case IoCommand::NSD_DEVICEQUERY:   return "NSD_DEVICEQUERY";
            case IoCommand::NSD_TD_READ64:     return "NSD_TD_READ64";
            case IoCommand::NSD_TD_WRITE64:    return "NSD_TD_WRITE64";
            case IoCommand::NSD_TD_SEEK64:     return "NSD_TD_SEEK64";
            case IoCommand::NSD_TD_FORMAT64:   return "NSD_TD_FORMAT64";
        }
        return "???";
    }
    static const char *help(IoCommand value)
    {
        return "";
    }
};

/// State of a hard drive controller.
/// Hard drive controller type.
enum class HdcType : long
{
    ZORRO,          ///< Zorro II expansion board (all models)
    IDE,            ///< Built-in IDE port (A600, A1200, A4000; hd0 and hd1 only)
    SCSI            ///< Built-in SCSI port (A3000)
};

struct HdcTypeEnum : utl::Reflectable<HdcTypeEnum, HdcType>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(HdcType::SCSI);

    static const char *_key(HdcType value)
    {
        switch (value) {

            case HdcType::ZORRO:    return "ZORRO";
            case HdcType::IDE:      return "IDE";
            case HdcType::SCSI:     return "SCSI";
        }
        return "???";
    }
    static const char *help(HdcType value)
    {
        switch (value) {

            case HdcType::ZORRO:    return "Zorro II expansion board";
            case HdcType::IDE:      return "Built-in IDE port";
            case HdcType::SCSI:     return "Built-in SCSI port";
        }
        return "???";
    }
};

enum class HdcState
{
    UNDETECTED,     // The controller waits to be detected by the OS
    INITIALIZING,   // The controller has been detected
    READY           // The controller is fully operational
};

struct HdcStateEnum : utl::Reflectable<HdcStateEnum, HdcState>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(HdcState::READY);
    
    static const char *_key(HdcState value)
    {
        switch (value) {
                
            case HdcState::UNDETECTED:    return "UNDETECTED";
            case HdcState::INITIALIZING:  return "INITIALIZING";
            case HdcState::READY:         return "READY";
        }
        return "???";
    }
    static const char *help(HdcState value)
    {
        return "";
    }
};


//
// Structures
//

/// Configuration options of a hard drive controller.
typedef struct
{
    bool connected;                         ///< The controller is connected

    /** Largest drive this controller accepts, in MB (1...16384)
     *
     * Controllers of the era could only address so much, and an image beyond
     * their reach would not have worked on the hardware being emulated. 504
     * reproduces the classic IDE ceiling; 16384 is the largest value the
     * option accepts.
     */
    isize mbLimit;

    /** Controller type
     *
     * A drive connected to a built-in port (the IDE port of the A600, A1200,
     * and A4000, or the SCSI port of the A3000) is operated by the
     * Kickstart's own driver (scsi.device). If the selected port does not
     * exist on the current model (or does not serve the drive), the drive
     * falls back to the Zorro board. The setting is kept as it is.
     */
    HdcType type;

    /** Adds a virtual Rigid Disk Block to images without one
     *
     * Kickstart only mounts drives with an RDB. If this option is set, the
     * built-in controller places a read-only RDB in front of an image that
     * has none.
     * The option has no effect on the Zorro board.
     */
    bool rdbEmulation;
}
HdcConfig;

/// State of a hard drive controller.
typedef struct
{
    isize nr;                               ///< Number of the controller
    bool pluggedIn;                         ///< The controller is plugged in
    bool native;                            ///< The drive is connected to the built-in controller
    HdcState state;                         ///< State of the controller
}
HdcInfo;

/// Counters of the commands executed by a hard drive controller.
typedef struct
{
    /// Tracks the number of executed commands
    isize cmdCount[29];
}
HdcMetrics;

}
