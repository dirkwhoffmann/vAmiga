// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "CommandQueue.h"
#include "CmdQueueTypes.h"

namespace vamiga {

// The framework's command queue, set up for the commands of this emulator
class CmdQueue final : public corelib::CommandQueue<Command, CmdEnum> { };

}
