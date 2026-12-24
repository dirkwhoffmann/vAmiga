// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MessageQueue.h"
#include "MsgQueueTypes.h"

namespace vamiga {

// The framework's message queue, set up for the messages of this emulator
class MsgQueue final : public corelib::MessageQueue<Message, MsgEnum> { };

}
