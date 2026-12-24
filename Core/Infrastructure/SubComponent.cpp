// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "SubComponent.h"
#include "Emulator.h"

namespace vamiga {

References::References(Amiga& ref) :

agnus(ref.agnus),
amiga(ref),
audioPort(ref.audioPort),
blitter(ref.agnus.blitter),
ciaa(ref.ciaA),
ciab(ref.ciaB),
controlPort1(ref.controlPort1),
controlPort2(ref.controlPort2),
copper(ref.agnus.copper),
cpu(ref.cpu),
denise(ref.denise),
diagBoard(ref.diagBoard),
diskController(ref.paula.diskController),
xray(ref.agnus.xray),
df0(ref.df0),
df1(ref.df1),
df2(ref.df2),
df3(ref.df3),
hd0(ref.hd0),
hd1(ref.hd1),
hd2(ref.hd2),
hd3(ref.hd3),
hd0con(ref.hd0con),
hd1con(ref.hd1con),
hd2con(ref.hd2con),
hd3con(ref.hd3con),
host(ref.host),
keyboard(ref.keyboard),
logicAnalyzer(ref.logicAnalyzer),
mem(ref.mem),
monitor(ref.monitor),
motherboard(ref.motherboard),
msgQueue(ref.msgQueue),
osDebugger(ref.osDebugger),
paula(ref.paula),
pixelEngine(ref.denise.pixelEngine),
ramExpansion(ref.ramExpansion),
ramsey(ref.motherboard.ramsey),
remoteManager(ref.remoteManager),
retroShell(ref.retroShell),
rshShell(ref.rshShell),
rpcShell(ref.rpcShell),
rtc(ref.rtc),
serialPort(ref.serialPort),
akiko(ref.motherboard.akiko),
dmac(ref.motherboard.dmac),
fatGary(ref.motherboard.fatGary),
gayle(ref.motherboard.gayle),
sdmac(ref.motherboard.sdmac),
ide(ref.motherboard.ide),
uart(ref.paula.uart),
videoPort(ref.videoPort),
z3RamExpansion(ref.z3RamExpansion),
zorro(ref.zorro)
{
};

SubComponent::SubComponent(Amiga& ref, isize id) : ConfigurableComponent(ref.emulator, id), References(ref) { };

bool
SubComponent::isRunAheadInstance() const
{
    return amiga.isRunAheadInstance();
}

string
SubComponent::prefix(long level, const std::source_location &loc) const
{
    return amiga.prefix(level, loc);
}

}
