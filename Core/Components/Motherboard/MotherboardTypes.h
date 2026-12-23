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

/// Motherboard model.
enum class MotherboardModel : long
{
    A500,       ///< Amiga 500
    A500P,      ///< Amiga 500+
    A600,       ///< Amiga 600
    A1000,      ///< Amiga 1000
    A2000A,     ///< Amiga 2000 (A1000-style address map)
    A2000B,     ///< Amiga 2000 (A500-style address map)
    A1200,      ///< Amiga 1200
    A3000,      ///< Amiga 3000
    A4000,      ///< Amiga 4000
    CD32,       ///< Amiga CD32
    CDTV        ///< Commodore CDTV
};

struct MotherboardModelEnum : utl::Reflectable<MotherboardModelEnum, MotherboardModel>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(MotherboardModel::CDTV);

    static const char *_key(MotherboardModel value)
    {
        switch (value) {

            case MotherboardModel::A500:    return "A500";
            case MotherboardModel::A500P:   return "A500P";
            case MotherboardModel::A600:    return "A600";
            case MotherboardModel::A1000:   return "A1000";
            case MotherboardModel::A2000A:  return "A2000A";
            case MotherboardModel::A2000B:  return "A2000B";
            case MotherboardModel::A1200:   return "A1200";
            case MotherboardModel::A3000:   return "A3000";
            case MotherboardModel::A4000:   return "A4000";
            case MotherboardModel::CD32:    return "CD32";
            case MotherboardModel::CDTV:    return "CDTV";
        }
        return "???";
    }
    static const char *help(MotherboardModel value)
    {
        switch (value) {

            case MotherboardModel::A500:    return "Amiga 500";
            case MotherboardModel::A500P:   return "Amiga 500+";
            case MotherboardModel::A600:    return "Amiga 600";
            case MotherboardModel::A1000:   return "Amiga 1000";
            case MotherboardModel::A2000A:  return "Amiga 2000 (revision A)";
            case MotherboardModel::A2000B:  return "Amiga 2000 (revision B)";
            case MotherboardModel::A1200:   return "Amiga 1200";
            case MotherboardModel::A3000:   return "Amiga 3000";
            case MotherboardModel::A4000:   return "Amiga 4000";
            case MotherboardModel::CD32:    return "Amiga CD32";
            case MotherboardModel::CDTV:    return "Commodore CDTV";
        }
        return "???";
    }
};


//
// Structures
//

/// Configuration options of the motherboard.
typedef struct
{
    MotherboardModel model;                 ///< Motherboard model
}
MotherboardConfig;

}
