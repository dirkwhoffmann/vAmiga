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
#include "Macros.h"

namespace vamiga {

//
// Enumerations
//

/// Class of an emulator component.
enum class Class : long
{
    Generic,
    
    // Internal components
    Agnus,
    AgnusDebugger,
    Akiko,
    Amiga,
    AtaPort,
    AudioFilter,
    BatteryRam,
    Blitter,
    CdtvDmac,
    Copper,
    CopperDebugger,
    CIA,
    Console,
    CPU,
    Denise,
    DeniseDebugger,
    DiskController,
    Emulator,
    FatGary,
    Gayle,
    XRay,
    Host,
    IDEController,
    LogicAnalyzer,
    Memory,
    MemoryDebugger,
    Motherboard,
    OSDebugger,
    Paula,
    PixelEngine,
    Ramsey,
    Recorder,
    RegressionTester,
    RemoteManager,
    RetroShell,
    Sequencer,
    StateMachine,
    ScsiDisk,
    SuperDMAC,
    RTC,
    TOD,
    UART,
    Wd33c93,
    ZorroBoard,
    ZorroHdBoard,
    ZorroManager,
    
    // Ports
    AudioPort,
    ControlPort,
    HdController,
    MidiManager,
    SerialPort,
    VideoPort,
    SampleRateDetector,
    
    // Peripherals
    FloppyDrive,
    HardDrive,
    Joystick,
    Keyboard,
    Monitor,
    Mouse,
    Paddl,
};

}
