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

/// State of the keyboard.
enum class KbState
{
    SELFTEST,
    SYNC,
    STRM_ON,
    STRM_OFF,
    SEND
};

struct KbStateEnum : utl::Reflectable<KbStateEnum, KbState>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(KbState::SEND);
    
    static const char *_key(KbState value)
    {
        switch (value) {
                
            case KbState::SELFTEST:  return "SELFTEST";
            case KbState::SYNC:      return "SYNC";
            case KbState::STRM_ON:   return "STRM_ON";
            case KbState::STRM_OFF:  return "STRM_OFF";
            case KbState::SEND:      return "SEND";
        }
        return "???";
    }
    static const char *help(KbState value)
    {
        return "";
    }
};

/// Media keys of the CDTV. The values are the key codes sent to the Amiga.
enum class MediaKey : long
{
    STOP    = 0x72,     ///< Stop
    PLAY    = 0x73,     ///< Play or pause
    PREV    = 0x74,     ///< Previous track
    NEXT    = 0x75,     ///< Next track
    REWIND  = 0x76,     ///< Rewind
    FORWARD = 0x77      ///< Fast forward
};

struct MediaKeyEnum : utl::Reflectable<MediaKeyEnum, MediaKey>
{
    static constexpr long minVal = long(MediaKey::STOP);
    static constexpr long maxVal = long(MediaKey::FORWARD);

    static const char *_key(MediaKey value)
    {
        switch (value) {

            case MediaKey::STOP:     return "STOP";
            case MediaKey::PLAY:     return "PLAY";
            case MediaKey::PREV:     return "PREV";
            case MediaKey::NEXT:     return "NEXT";
            case MediaKey::REWIND:   return "REWIND";
            case MediaKey::FORWARD:  return "FORWARD";
        }
        return "???";
    }
    static const char *help(MediaKey value)
    {
        switch (value) {

            case MediaKey::STOP:     return "Stop";
            case MediaKey::PLAY:     return "Play or pause";
            case MediaKey::PREV:     return "Previous track";
            case MediaKey::NEXT:     return "Next track";
            case MediaKey::REWIND:   return "Rewind";
            case MediaKey::FORWARD:  return "Fast forward";
        }
        return "???";
    }
};


//
// Structures
//

/// Configuration options of the keyboard.
typedef struct
{
    bool accurate;                          ///< Emulate the keyboard protocol accurately
}
KeyboardConfig;

/// State of the keyboard.
typedef struct
{
    KbState state;                          ///< State of the keyboard protocol
    u8 shiftReg;                            ///< Shift register
    
} KeyboardInfo;

}
