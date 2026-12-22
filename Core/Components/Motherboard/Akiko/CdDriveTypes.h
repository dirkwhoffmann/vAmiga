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

/// State of the CD-ROM drive.
enum class CdDriveState : long
{
    NO_DISC,
    IDLE,
    READING,
    PLAYING,
    PAUSED
};

struct CdDriveStateEnum : utl::Reflectable<CdDriveStateEnum, CdDriveState>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(CdDriveState::PAUSED);

    static const char *_key(CdDriveState value)
    {
        switch (value) {

            case CdDriveState::NO_DISC:     return "NO_DISC";
            case CdDriveState::IDLE:        return "IDLE";
            case CdDriveState::READING:     return "READING";
            case CdDriveState::PLAYING:     return "PLAYING";
            case CdDriveState::PAUSED:      return "PAUSED";
        }
        return "???";
    }
    static const char *help(CdDriveState value)
    {
        switch (value) {

            case CdDriveState::NO_DISC:     return "No disc inserted";
            case CdDriveState::IDLE:        return "Drive is idle";
            case CdDriveState::READING:     return "Reading data";
            case CdDriveState::PLAYING:     return "Playing audio";
            case CdDriveState::PAUSED:      return "Audio playback is paused";
        }
        return "???";
    }
};


//
// Structures
//

/// State of the CD-ROM drive.
typedef struct
{
    bool isConnected;                       ///< The selected model has a CD-ROM drive
    bool hasDisc;                           ///< A disc is inserted
    bool led;                               ///< The drive LED is on
    CdDriveState state;                     ///< Current activity
    isize track;                            ///< The track being read or played (0 = none)
}
CdDriveInfo;

}
