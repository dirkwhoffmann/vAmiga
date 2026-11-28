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

/// SuperDMAC chip revision.
enum class SDMACRevision : long
{
    NONE,
    REV02,
    REV04
};

struct SDMACRevisionEnum : utl::Reflectable<SDMACRevisionEnum, SDMACRevision>
{
    static constexpr auto minVal = (long)SDMACRevision::NONE;
    static constexpr auto maxVal = (long)SDMACRevision::REV04;

    static const char *_key(SDMACRevision value)
    {
        switch (value) {

            case SDMACRevision::NONE:   return "NONE";
            case SDMACRevision::REV02:  return "REV02";
            case SDMACRevision::REV04:  return "REV04";
        }
        return "???";
    }
    static const char *help(SDMACRevision value)
    {
        switch (value) {

            case SDMACRevision::NONE:   return "No SCSI controller";
            case SDMACRevision::REV02:  return "SDMAC-02";
            case SDMACRevision::REV04:  return "SDMAC-04";
        }
        return "???";
    }
};


//
// Structures
//

/// Configuration options of the SuperDMAC.
typedef struct
{
    SDMACRevision revision;                 ///< Chip revision
}
SuperDMACConfig;

}
