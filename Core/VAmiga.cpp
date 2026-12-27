// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "VAmiga.h"
#include "Emulator.h"
#include "RVMFile.h"
#include "Codecs.h"
#include "GuardList.h"
#include "utl/concurrency.h"

namespace vamiga {

/* All main API functions are annotated with one of the following keywords:
 *
 *   VAMIGA_PUBLIC:
 *
 *     This macro performs a sanity check in debug builds by assuring
 *     that the function is called from outside the emulator thread.
 *
 *   VAMIGA_PUBLIC_SUSPEND:
 *
 *     The macro additionally ensures that the emulator is in suspended
 *     state before the function body is executed. The emulator can suspend
 *     only after the current frame has been completed. Thus, calling
 *     an API function with this annotation may cause a noticable lag.
 */

#define VAMIGA_PUBLIC assert(!emu || emu->isUserThread());

DefaultsAPI VAmiga::defaults(&Emulator::defaults);
struct SuspendResume {
    const API *api;
    SuspendResume(const API *api) : api(api) {
        assert(!api->emu || api->emu->isUserThread());
        api->suspend();
    }
    ~SuspendResume() { api->resume(); }
};

#define VAMIGA_PUBLIC_SUSPEND VAMIGA_PUBLIC SuspendResume _sr(this);
// #define VAMIGA_SUSPENDED printf("%d: SUSPEND\n", __LINE__); SuspendResume _sr(this);


//
// API
//

void
API::suspend() const
{
    VAMIGA_PUBLIC
    emu->suspend();
}

void
API::resume() const
{
    VAMIGA_PUBLIC
    emu->resume();
}


//
// Components (Amiga)
//

const AmigaConfig &
AmigaAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return amiga->getConfig();
}

const AmigaInfo &
AmigaAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return amiga->info.current();
}

const AmigaInfo &
AmigaAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return amiga->info.backed();
}

void
AmigaAPI::dump(Category category, std::ostream &os) const
{
    VAMIGA_PUBLIC_SUSPEND
    amiga->dump(category, os);
}


//
// Components (Agnus)
//

const LogicAnalyzerConfig &
LogicAnalyzerAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return logicAnalyzer->getConfig();
}

const LogicAnalyzerInfo &
LogicAnalyzerAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return logicAnalyzer->info.current();
}

const LogicAnalyzerInfo &
LogicAnalyzerAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return logicAnalyzer->info.backed();
}

isize
LogicAnalyzerAPI::getTraceCount() const
{
    VAMIGA_PUBLIC
    return logicAnalyzer->traceCount();
}

LogicAnalyzerSample
LogicAnalyzerAPI::getTraceSample(isize nr) const
{
    VAMIGA_PUBLIC
    return logicAnalyzer->traceSample(nr);
}

const XRayConfig &
XRayAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return xray->getConfig();
}

const XRayInfo &
XRayAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return xray->info.current();
}

const XRayInfo &
XRayAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return xray->info.backed();
}

const AgnusConfig &
AgnusAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return agnus->getConfig();
}

const AgnusInfo &
AgnusAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return agnus->info.current();
}

const AgnusInfo &
AgnusAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return agnus->info.backed();
}

const AgnusMetrics &
AgnusAPI::getMetrics() const
{
    VAMIGA_PUBLIC
    return agnus->metrics.current();
}

const AgnusMetrics &
AgnusAPI::getCachedMetrics() const
{
    VAMIGA_PUBLIC
    return agnus->metrics.backed();
}

const AgnusTraits
AgnusAPI::getTraits() const
{
    VAMIGA_PUBLIC
    return agnus->getTraits();
}


//
// Components (Blitter)
//

const BlitterConfig &
BlitterAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return blitter->getConfig();
}

const BlitterInfo &
BlitterAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return blitter->info.current();
}

const BlitterInfo &
BlitterAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return blitter->info.backed();
}


//
// Components (CIA)
//

const CIAConfig &
CIAAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return cia->getConfig();
}

const CIAInfo &
CIAAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return cia->info.current();
}

const CIAInfo &
CIAAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return cia->info.backed();
}

const CIAMetrics &
CIAAPI::getMetrics() const
{
    VAMIGA_PUBLIC
    return cia->metrics.current();
}

const CIAMetrics &
CIAAPI::getCachedMetrics() const
{
    VAMIGA_PUBLIC
    return cia->metrics.backed();
}


//
// Components (Copper)
//

const CopperInfo &
CopperAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return copper->info.current();
}

const CopperInfo &
CopperAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return copper->info.backed();
}

string
CopperAPI::disassemble(isize list, isize offset, bool symbolic, DasmNumbers numbers) const
{
    VAMIGA_PUBLIC_SUSPEND
    return copper->debugger.disassemble(list, offset, symbolic, numbers);
}

string
CopperAPI::disassemble(u32 addr, bool symbolic, DasmNumbers numbers) const
{
    VAMIGA_PUBLIC_SUSPEND
    return copper->debugger.disassemble(addr, symbolic, numbers);
}

bool
CopperAPI::isIllegalInstr(u32 addr) const
{
    VAMIGA_PUBLIC_SUSPEND
    return copper->isIllegalInstr(addr);
}


//
// Components (CPU)
//

isize
GuardsAPI::elements() const
{
    VAMIGA_PUBLIC
    return guards->elements();
}

std::optional<GuardInfo>
GuardsAPI::guardNr(isize nr) const
{
    VAMIGA_PUBLIC
    return guards->guardNr(nr);
}

std::optional<GuardInfo>
GuardsAPI::guardAt(u32 target) const
{
    VAMIGA_PUBLIC
    return guards->guardAt(target);
}

void
GuardsAPI::setAt(u32 target, isize ignores)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_SET_AT, GuardCmd { .list = type, .addr = target, .ignores = ignores }));
}

void
GuardsAPI::setAtAsync(u32 target, isize ignores)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_SET_AT, GuardCmd { .list = type, .addr = target, .ignores = ignores }));
}

void
GuardsAPI::moveTo(isize nr, u32 target)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_MOVE_NR, GuardCmd { .list = type, .nr = nr, .addr = target }));
}

void
GuardsAPI::moveToAsync(isize nr, u32 target)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_MOVE_NR, GuardCmd { .list = type, .nr = nr, .addr = target }));
}

void
GuardsAPI::remove(isize nr)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_REMOVE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::removeAsync(isize nr)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_REMOVE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::removeAt(u32 target)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_REMOVE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::removeAtAsync(u32 target)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_REMOVE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::removeAll()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_REMOVE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::removeAllAsync()
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_REMOVE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::enable(isize nr)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_ENABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::enableAsync(isize nr)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_ENABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::enableAt(u32 target)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_ENABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::enableAtAsync(u32 target)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_ENABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::enableAll()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_ENABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::enableAllAsync()
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_ENABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::disable(isize nr)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_DISABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::disableAsync(isize nr)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_DISABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::disableAt(u32 target)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_DISABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::disableAtAsync(u32 target)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_DISABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::disableAll()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_DISABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::disableAllAsync()
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_DISABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::toggle(isize nr)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_TOGGLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::toggleAsync(isize nr)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::GUARD_TOGGLE_NR, GuardCmd { .list = type, .nr = nr }));
}

isize
CPUDebuggerAPI::loggedInstructions() const
{
    VAMIGA_PUBLIC
    return cpu->debugger.loggedInstructions();
}

void
CPUDebuggerAPI::clearLog()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        cpu->debugger.clearLog();
    });
}

string
CPUDebuggerAPI::disassemble(u32 addr, const string &fmt, isize *len) const
{
    VAMIGA_PUBLIC_SUSPEND
    return cpu->disass(fmt, addr, len);
}

string
CPUDebuggerAPI::disassemble(u32 addr, const string &fmt, isize *len, DasmNumbers numbers) const
{
    VAMIGA_PUBLIC_SUSPEND
    return cpu->disass(numbers, fmt, addr, len);
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, isize *len) const
{
    VAMIGA_PUBLIC_SUSPEND
    return cpu->disassRecorded(fmt, nr, len);
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, isize *len, DasmNumbers numbers) const
{
    VAMIGA_PUBLIC_SUSPEND
    return cpu->disassRecorded(numbers, fmt, nr, len);
}

string
CPUDebuggerAPI::vectorName(isize i) const
{
    VAMIGA_PUBLIC
    return cpu->debugger.vectorName(u8(i));
}

const CPUConfig &
CPUAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return cpu->getConfig();
}

const CPUInfo &
CPUAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return cpu->info.current();
}

const CPUInfo &
CPUAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return cpu->info.backed();
}


//
// Components (Denise)
//

const DeniseConfig &
DeniseAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return denise->getConfig();
}

const DeniseInfo &
DeniseAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return denise->info.current();
}

const DeniseInfo &
DeniseAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return denise->info.backed();
}


//
// Components (Memory)
//

MemSrc
MemoryDebuggerAPI::getMemSrc(Accessor src, u32 addr) const
{
    VAMIGA_PUBLIC
    
    switch (src) {
            
        case Accessor::CPU:      return mem->getMemSrc<Accessor::CPU>(addr);
        case Accessor::AGNUS:    return mem->getMemSrc<Accessor::AGNUS>(addr);
            
        default:
            throw CoreError(CoreError::OPT_INV_ARG, "CPU or AGNUS");
    }
}

const char *
MemoryDebuggerAPI::regName(u32 addr) const
{
    VAMIGA_PUBLIC
    
    return MemoryDebugger::regName(addr);
}

u8
MemoryDebuggerAPI::spypeek8(Accessor src, u32 addr) const
{
    VAMIGA_PUBLIC
    
    switch (src) {
            
        case Accessor::CPU:      return mem->spypeek8<Accessor::CPU>(addr);
        case Accessor::AGNUS:    return mem->spypeek8<Accessor::AGNUS>(addr);
            
        default:
            throw CoreError(CoreError::OPT_INV_ARG, "CPU or AGNUS");
    }
}

u16
MemoryDebuggerAPI::spypeek16(Accessor src, u32 addr) const
{
    VAMIGA_PUBLIC
    
    switch (src) {
            
        case Accessor::CPU:      return mem->spypeek16<Accessor::CPU>(addr);
        case Accessor::AGNUS:    return mem->spypeek16<Accessor::AGNUS>(addr);
            
        default:
            throw CoreError(CoreError::OPT_INV_ARG, "CPU or AGNUS");
    }
}

string
MemoryDebuggerAPI::ascDump(Accessor src, u32 addr, isize bytes) const
{
    VAMIGA_PUBLIC
    
    switch (src) {
            
        case Accessor::CPU:      return mem->debugger.ascDump<Accessor::CPU>(addr, bytes);
        case Accessor::AGNUS:    return mem->debugger.ascDump<Accessor::AGNUS>(addr, bytes);
            
        default:
            throw CoreError(CoreError::OPT_INV_ARG, "CPU or AGNUS");
    }
}

string
MemoryDebuggerAPI::hexDump(Accessor src, u32 addr, isize bytes, isize sz) const
{
    VAMIGA_PUBLIC
    
    switch (src) {
            
        case Accessor::CPU:      return mem->debugger.hexDump<Accessor::CPU>(addr, bytes, sz);
        case Accessor::AGNUS:    return mem->debugger.hexDump<Accessor::AGNUS>(addr, bytes, sz);
            
        default:
            throw CoreError(CoreError::OPT_INV_ARG, "CPU or AGNUS");
    }
}

string
MemoryDebuggerAPI::memDump(Accessor src, u32 addr, isize bytes, isize sz) const
{
    VAMIGA_PUBLIC
    
    switch (src) {
            
        case Accessor::CPU:      return mem->debugger.memDump<Accessor::CPU>(addr, bytes, sz);
        case Accessor::AGNUS:    return mem->debugger.memDump<Accessor::AGNUS>(addr, bytes, sz);
            
        default:
            throw CoreError(CoreError::OPT_INV_ARG, "CPU or AGNUS");
    }
}

const MemConfig &
MemoryAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return mem->getConfig();
}

const MemInfo &
MemoryAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return mem->info.current();
}

const MemInfo &
MemoryAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return mem->info.backed();
}

const MemMetrics &
MemoryAPI::getMetrics() const
{
    VAMIGA_PUBLIC
    return mem->metrics.current();
}

const MemMetrics &
MemoryAPI::getCachedMetrics() const
{
    VAMIGA_PUBLIC
    return mem->metrics.backed();
}

RomTraits
MemoryAPI::getRomTraits() const
{
    VAMIGA_PUBLIC
    return mem->getRomTraits();
}

RomTraits
MemoryAPI::getWomTraits() const
{
    VAMIGA_PUBLIC
    return mem->getWomTraits();
}

RomTraits
MemoryAPI::getExtTraits() const
{
    VAMIGA_PUBLIC
    return mem->getExtTraits();
}

void
MemoryAPI::loadRomAsync(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->callAsync([this, path]{ mem->loadRom(path); });
}

void
MemoryAPI::loadExtAsync(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->callAsync([this, path]{ mem->loadExt(path); });
}

void
MemoryAPI::loadRom(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->loadRom(path);
    });
}

void
MemoryAPI::loadExt(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->loadExt(path);
    });
}

void
MemoryAPI::loadRom(const u8 *buf, isize len)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->loadRom(buf, len);
    });
}

void
MemoryAPI::loadExt(const u8 *buf, isize len)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->loadExt(buf, len);
    });
}

void
MemoryAPI::saveRom(const fs::path &path)
{
    VAMIGA_PUBLIC_SUSPEND
    mem->saveRom(path);
}

void
MemoryAPI::saveWom(const fs::path &path)
{
    VAMIGA_PUBLIC_SUSPEND
    mem->saveWom(path);
}

void
MemoryAPI::saveExt(const fs::path &path)
{
    VAMIGA_PUBLIC_SUSPEND
    mem->saveExt(path);
}

void
MemoryAPI::deleteRom()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->deleteRom();
    });
}

void
MemoryAPI::deleteWom()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->deleteWom();
    });
}

void
MemoryAPI::deleteExt()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->deleteExt();
    });
}

void
MemoryAPI::setNvramPath(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->akiko.setNvramPath(path);
    });
}

void
MemoryAPI::setBatteryRamPath(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        mem->motherboard.batteryRam.setPath(path);
    });
}


//
// Components (Paula)
//

const StateMachineInfo &
AudioChannelAPI::getInfo() const
{
    VAMIGA_PUBLIC
    
    switch (channel) {
            
        case 0:     return paula->channel0.info.current();
        case 1:     return paula->channel1.info.current();
        case 2:     return paula->channel2.info.current();
        default:    return paula->channel3.info.current();
    }
}

const StateMachineInfo &
AudioChannelAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    
    switch (channel) {
            
        case 0:     return paula->channel0.info.backed();
        case 1:     return paula->channel1.info.backed();
        case 2:     return paula->channel2.info.backed();
        default:    return paula->channel3.info.backed();
    }
}

const DiskControllerConfig &
DiskControllerAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return diskController->getConfig();
}

const DiskControllerInfo &
DiskControllerAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return diskController->info.current();
}

const DiskControllerInfo &
DiskControllerAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return diskController->info.backed();
}

const UARTInfo &
UARTAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return uart->info.current();
}

const UARTInfo &
UARTAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return uart->info.backed();
}

const PaulaInfo &
PaulaAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return paula->info.current();
}

const PaulaInfo &
PaulaAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return paula->info.backed();
}


//
// Components (RTC)
//

const RTCConfig &
RTCAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return rtc->getConfig();
}

void
RTCAPI::update()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        rtc->update();
    });
}


//
// Ports
//


//
// Ports (AudioPort)
//

const AudioPortConfig &
AudioPortAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return port->getConfig();
}

const AudioPortInfo &
AudioPortAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return port->info.current();
}

const AudioPortInfo &
AudioPortAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return port->info.backed();
}

const AudioPortMetrics &
AudioPortAPI::getMetrics() const
{
    VAMIGA_PUBLIC
    return port->metrics.current();
}

const AudioPortMetrics &
AudioPortAPI::getCachedMetrics() const
{
    VAMIGA_PUBLIC
    return port->metrics.backed();
}

isize
AudioPortAPI::copyMono(float *buffer, isize n)
{
    VAMIGA_PUBLIC
    return port->copyMono(buffer, n);
}

isize
AudioPortAPI::copyStereo(float *left, float *right, isize n)
{
    VAMIGA_PUBLIC
    return port->copyStereo(left, right, n);
}

isize
AudioPortAPI::copyInterleaved(float *buffer, isize n)
{
    VAMIGA_PUBLIC
    return port->copyInterleaved(buffer, n);
}

float
AudioPortAPI::drawL(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const
{
    VAMIGA_PUBLIC
    return port->stream.drawL(buffer, width, height, maxAmp, color);
}

float
AudioPortAPI::drawR(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const
{
    VAMIGA_PUBLIC
    return port->stream.drawR(buffer, width, height, maxAmp, color);
}


//
// Ports (ControlPort)
//

const ControlPortInfo &
ControlPortAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return controlPort->info.current();
}

const ControlPortInfo &
ControlPortAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return controlPort->info.backed();
}


//
// Ports (SerialPort)
//

const SerialPortConfig &
SerialPortAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return serialPort->getConfig();
}

const SerialPortInfo &
SerialPortAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return serialPort->info.current();
}

const SerialPortInfo &
SerialPortAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return serialPort->info.backed();
}

int
SerialPortAPI::readIncomingPrintableByte() const
{
    VAMIGA_PUBLIC
    return serialPort->readIncomingPrintableByte();
}

int
SerialPortAPI::readOutgoingPrintableByte() const
{
    VAMIGA_PUBLIC
    return serialPort->readOutgoingPrintableByte();
}


//
// Ports (VideoPort)
//

const VideoPortConfig &
VideoPortAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return videoPort->getConfig();
}

const VideoPortInfo &
VideoPortAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return videoPort->info.current();
}

const VideoPortInfo &
VideoPortAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return videoPort->info.backed();
}

void
VideoPortAPI::lockTexture()
{
    VAMIGA_PUBLIC
    emu->lockTexture();
}

void
VideoPortAPI::unlockTexture()
{
    VAMIGA_PUBLIC
    emu->unlockTexture();
}

const u32 *
VideoPortAPI::getTexture() const
{
    VAMIGA_PUBLIC
    return (u32 *)emu->getTexture().pixels.ptr;
}

const u32 *
VideoPortAPI::getTexture(isize *nr, bool *lof, bool *prevlof) const
{
    VAMIGA_PUBLIC
    
    auto &frameBuffer = emu->getTexture();
    
    *nr = isize(frameBuffer.nr);
    *lof = frameBuffer.lof;
    *prevlof = frameBuffer.prevlof;
    
    return (u32 *)frameBuffer.pixels.ptr;
}

const u32 *
VideoPortAPI::getXrayTexture() const
{
    VAMIGA_PUBLIC
    return (u32 *)emu->getXrayTexture().pixels.ptr;
}

const u32 *
VideoPortAPI::getXrayTexture(isize *nr) const
{
    VAMIGA_PUBLIC

    auto &texture = emu->getXrayTexture();

    *nr = isize(texture.nr);

    return (u32 *)texture.pixels.ptr;
}

void
VideoPortAPI::saveTexture(const fs::path &path) const
{
    VAMIGA_PUBLIC
    emu->lockTexture();
    try { videoPort->saveTexture(path); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::saveTexture(const fs::path &path, isize x1, isize x2, isize y1, isize y2) const
{
    VAMIGA_PUBLIC
    emu->lockTexture();
    try { videoPort->saveTexture(path, x1, x2, y1, y2); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::saveXrayTexture(const fs::path &path) const
{
    VAMIGA_PUBLIC
    emu->lockTexture();
    try { videoPort->saveXrayTexture(path); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::saveXrayTexture(const fs::path &path, isize x1, isize x2, isize y1, isize y2) const
{
    VAMIGA_PUBLIC
    emu->lockTexture();
    try { videoPort->saveXrayTexture(path, x1, x2, y1, y2); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::findInnerArea(isize &x1, isize &x2, isize &y1, isize &y2) const
{
    VAMIGA_PUBLIC_SUSPEND
    videoPort->findInnerArea(x1, x2, y1, y2);
}

void
VideoPortAPI::findInnerAreaNormalized(double &x1, double &x2, double &y1, double &y2) const
{
    VAMIGA_PUBLIC_SUSPEND
    videoPort->findInnerAreaNormalized(x1, x2, y1, y2);
}

//
// Peripherals
//

//
// Peripherals (Shader settings)
//

std::map<string, string>
ShaderSettingsAPI::get() const
{
    VAMIGA_PUBLIC
    return shaderSettings->get();
}

void
ShaderSettingsAPI::set(const string &name, const string &value)
{
    VAMIGA_PUBLIC
    shaderSettings->set(name, value);
}

void
ShaderSettingsAPI::set(const std::map<string, string> &values)
{
    VAMIGA_PUBLIC
    shaderSettings->set(values);
}

void
ShaderSettingsAPI::reset(const string &name)
{
    VAMIGA_PUBLIC
    shaderSettings->reset(name);
}

void
ShaderSettingsAPI::reset()
{
    VAMIGA_PUBLIC
    shaderSettings->reset();
}


//
// Peripherals (Keyboard)
//

const KeyboardConfig &
KeyboardAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return keyboard->getConfig();
}

const KeyboardInfo &
KeyboardAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return keyboard->info.current();
}

const KeyboardInfo &
KeyboardAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return keyboard->info.backed();
}

bool
KeyboardAPI::isPressed(KeyCode key) const
{
    VAMIGA_PUBLIC
    return keyboard->isPressed(key);
}

void
KeyboardAPI::press(KeyCode key, double delay, double duration)
{
    VAMIGA_PUBLIC

    emu->put(Command(Cmd::KEY_PRESS, KeyCmd { .keycode = key, .delay = delay }));

    if (duration != 0.0) {
        emu->put(Command(Cmd::KEY_RELEASE, KeyCmd { .keycode = key, .delay = delay + duration }));
    }
}

void
KeyboardAPI::toggle(KeyCode key, double delay, double duration)
{
    VAMIGA_PUBLIC

    emu->put(Command(Cmd::KEY_TOGGLE, KeyCmd { .keycode = key, .delay = delay }));

    if (duration != 0.0) {
        emu->put(Command(Cmd::KEY_TOGGLE, KeyCmd { .keycode = key, .delay = delay + duration }));
    }
}

void
KeyboardAPI::release(KeyCode key, double delay)
{
    VAMIGA_PUBLIC

    emu->put(Command(Cmd::KEY_RELEASE, KeyCmd { .keycode = key, .delay = delay }));
}

void
KeyboardAPI::releaseAll(double delay)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::KEY_RELEASE_ALL, KeyCmd { .delay = delay }));
}

bool
KeyboardAPI::isLocked(KeyCode key) const
{
    VAMIGA_PUBLIC
    return keyboard->isLocked(key);
}

void
KeyboardAPI::lock(KeyCode key, double delay)
{
    VAMIGA_PUBLIC

    emu->put(Command(Cmd::KEY_LOCK, KeyCmd { .keycode = key, .delay = delay }));
}

void
KeyboardAPI::unlock(KeyCode key, double delay)
{
    VAMIGA_PUBLIC

    emu->put(Command(Cmd::KEY_UNLOCK, KeyCmd { .keycode = key, .delay = delay }));
}

void KeyboardAPI::abortTyping()
{
    VAMIGA_PUBLIC
    emu->put(Cmd::KEY_ABORT_TYPING);
}


//
// Peripherals (FloppyDrive)
//

const FloppyDriveConfig &
FloppyDriveAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return drive->getConfig();
}

const FloppyDriveInfo &
FloppyDriveAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return drive->info.current();
}

const FloppyDriveInfo &
FloppyDriveAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return drive->info.backed();
}

bool
FloppyDriveAPI::getFlag(DiskFlags mask) const
{
    VAMIGA_PUBLIC
    return drive->getFlag(mask);
}

void
FloppyDriveAPI::setFlag(DiskFlags mask, bool value)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->setFlag(mask, value);
    });
}

bool 
FloppyDriveAPI::isInsertable(Diameter t, Density d) const
{
    VAMIGA_PUBLIC
    return drive->isInsertable(t, d);
}

void
FloppyDriveAPI::insertBlankDisk(amiga::FSFormat fstype, amiga::BootBlockId bb,
                                string name, const std::filesystem::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->insertNew(fstype, bb, name, path);
    });
}

void
FloppyDriveAPI::insertBlankDiskAsync(amiga::FSFormat fstype, amiga::BootBlockId bb,
                                     string name, const std::filesystem::path &path)
{
    VAMIGA_PUBLIC
    emu->callAsync([this, fstype, bb, name, path]{ drive->insertNew(fstype, bb, name, path); });
}

void
FloppyDriveAPI::insert(const fs::path &path, bool wp)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->swapDisk(path);
        if (drive->disk) drive->disk->setWriteProtection(wp);
    });
}

void
FloppyDriveAPI::insertAsync(const fs::path &path, bool wp)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::DSK_INSERT, i64(drive->objid), i64(wp)), path.string());
}

void
FloppyDriveAPI::insert(std::span<const u8> buffer, ImageFormat fmt, bool wp)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->swapDisk(buffer.data(), isize(buffer.size()), fmt);
        if (drive->disk) drive->disk->setWriteProtection(wp);
    });
}

void
FloppyDriveAPI::ejectDisk()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->ejectDisk();
    });
}

void
FloppyDriveAPI::writeToFile(const std::filesystem::path& path)
{
    VAMIGA_PUBLIC_SUSPEND
    drive->writeToFile(path);
}

fs::path
FloppyDriveAPI::path() const
{
    VAMIGA_PUBLIC
    return drive->getPath();
}

bool
FloppyDriveAPI::needsPersisting() const
{
    VAMIGA_PUBLIC
    return drive->needsPersisting();
}

void
FloppyDriveAPI::persist()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->persist();
    });
}

string
FloppyDriveAPI::readTrackBits(isize track)
{
    VAMIGA_PUBLIC_SUSPEND
    return drive->readTrackBits(track);
}


//
// Peripherals (HardDrive)
//

CdDriveInfo
CdDriveAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return motherboard->getDriveInfo();
}

bool
CdDriveAPI::isDiscImage(const fs::path &path)
{
    return CdImage::isCompatible(path);
}

void
CdDriveAPI::insert(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        motherboard->insertDisc(path);
    });
}

void
CdDriveAPI::eject()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        motherboard->ejectDisc();
    });
}

fs::path
CdDriveAPI::getPath() const
{
    VAMIGA_PUBLIC
    fs::path result;
    emu->call([&]{
        if (auto *disc = motherboard->getDisc()) result = disc->getPath();
    });
    return result;
}

class HardDrive &
HardDriveAPI::getDrive()
{
    VAMIGA_PUBLIC
    return *drive;
}

const HardDriveConfig &
HardDriveAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return drive->getConfig();
}

const HardDriveInfo &
HardDriveAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return drive->info.current();
}

const HardDriveInfo &
HardDriveAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return drive->info.backed();
}

const HardDriveTraits &
HardDriveAPI::getTraits() const
{
    VAMIGA_PUBLIC
    return drive->getTraits();
}

const PartitionTraits &
HardDriveAPI::getPartitionTraits(isize nr) const
{
    VAMIGA_PUBLIC
    return drive->getPartitionTraits(nr);
}

bool
HardDriveAPI::getFlag(DiskFlags mask)
{
    VAMIGA_PUBLIC
    return drive->getFlag(mask);
}

void
HardDriveAPI::setFlag(DiskFlags mask, bool value)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->setFlag(mask, value);
    });
}

std::vector<std::tuple<isize,isize,isize>>
HardDriveAPI::geometries(isize numBlocks) const
{
    VAMIGA_PUBLIC
    return GeometryDescriptor::driveGeometries(numBlocks);
}

void 
HardDriveAPI::changeGeometry(isize c, isize h, isize s, isize b)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->changeGeometry(c, h, s, b);
    });
}

void
HardDriveAPI::attach(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->init(path);
    });
}

void
HardDriveAPI::attachToRVM(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->init(path, drive->amiga.requireRVM());
    });
}

void
HardDriveAPI::create(isize megabytes, amiga::FSFormat fs, const string &name)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->create(drive->amiga.requireRVM(), megabytes, fs, name);
    });
}

void
HardDriveAPI::attachToRVMAsync(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->callAsync([this, path]{
        try { drive->init(path, drive->amiga.requireRVM()); } catch (...) {
            drive->amiga.msgQueue.put(Msg::HDR_ATTACH, drive->objid, 0, "", std::current_exception());
        }
    });
}

void
HardDriveAPI::attach(isize c, isize h, isize s, isize b)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        auto geometry = GeometryDescriptor(c, h, s, b);
        drive->init(geometry);
    });
}

void 
HardDriveAPI::format(amiga::FSFormat fs, const string &name)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->format(fs, FSName(name));
    });
}

void
HardDriveAPI::detach()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->detach();
    });
}

void
HardDriveAPI::importFolder(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->importFolder(path);
    });
}

void
HardDriveAPI::importFolderAsync(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::HDR_IMPORT, i64(drive->objid)), path.string());
}

fs::path
HardDriveAPI::path() const
{
    VAMIGA_PUBLIC
    return drive->getPath();
}

void
HardDriveAPI::loadIntoMemory()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->loadIntoMemory();
    });
}

void
HardDriveAPI::saveAs(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->saveAs(path);
    });
}

void
HardDriveAPI::persist()
{
    VAMIGA_PUBLIC
    emu->call([&]{
        drive->persist();
    });
}

void
HardDriveAPI::writeToFile(const fs::path &path)
{
    VAMIGA_PUBLIC_SUSPEND
    drive->writeToFile(path);
}


//
// Peripherals (HdController)
//

const HdcInfo &
HdControllerAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return controller->info.current();
}

const HdcInfo &
HdControllerAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return controller->info.backed();
}

const HdcMetrics &
HdControllerAPI::getMetrics() const
{
    VAMIGA_PUBLIC
    return controller->metrics.current();
}

const HdcMetrics &
HdControllerAPI::getCachedMetrics() const
{
    VAMIGA_PUBLIC
    return controller->metrics.backed();
}


//
// Peripherals (Joystick)
//

const JoystickConfig &
JoystickAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return joystick->getConfig();
}

const JoystickInfo &
JoystickAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return joystick->info.current();
}

const JoystickInfo &
JoystickAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return joystick->info.backed();
}

void 
JoystickAPI::trigger(GamePadAction event)
{
    VAMIGA_PUBLIC
    emu->put(Cmd::JOY_EVENT, GamePadCmd { .port = joystick->objid, .action = event });
}

void
JoystickAPI::trigger(const std::array<bool, 5> &state, const std::array<bool, 5> &previous)
{
    VAMIGA_PUBLIC

    u32 mask = 0;
    for (usize i = 0; i < 5; i++) {

        if (state[i]) mask |= 1u << i;
        if (previous[i]) mask |= 1u << (i + 8);
    }

    emu->put(Command(Cmd::JOY_STATE, JoyStateCmd { .port = joystick->objid, .state = mask }));
}


//
// Peripherals (Mouse)
//

const MouseConfig &
MouseAPI::getConfig() const
{
    VAMIGA_PUBLIC
    return mouse->getConfig();
}

void
MouseAPI::setXY(double x, double y)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::MOUSE_MOVE_ABS, CoordCmd { .port = mouse->objid, .x = x, .y = y }));
}

void
MouseAPI::setDxDy(double dx, double dy)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::MOUSE_MOVE_REL, CoordCmd { .port = mouse->objid, .x = dx, .y = dy }));
}

void
MouseAPI::trigger(GamePadAction action)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::MOUSE_BUTTON, GamePadCmd { .port = mouse->objid, .action = action }));
}

bool
MouseAPI::detectShakeXY(double x, double y)
{
    VAMIGA_PUBLIC
    return mouse->detectShakeXY(x, y);
}

bool 
MouseAPI::detectShakeDxDy(double dx, double dy)
{
    VAMIGA_PUBLIC
    return mouse->detectShakeDxDy(dx, dy);
}


//
// Misc (MsgQueue)
//

bool
MsgQueueAPI::getMsg(Message &msg, std::exception_ptr &exception)
{
    VAMIGA_PUBLIC
    return msgQueue->get(msg, exception);
}

void
MsgQueueAPI::lockMsgQueue()
{
    VAMIGA_PUBLIC
    msgQueue->lock();
}

void
MsgQueueAPI::unlockMsgQueue()
{
    VAMIGA_PUBLIC
    msgQueue->unlock();
}

//
// DefaultsAPI
//

void
DefaultsAPI::load(const fs::path &path)
{
    VAMIGA_PUBLIC
    defaults->load(path);
}

void
DefaultsAPI::load(std::ifstream &stream)
{
    VAMIGA_PUBLIC
    defaults->load(stream);
}

void
DefaultsAPI::load(std::stringstream &stream)
{
    VAMIGA_PUBLIC
    defaults->load(stream);
}

void
DefaultsAPI::save(const fs::path &path)
{
    VAMIGA_PUBLIC
    defaults->save(path);
}

void
DefaultsAPI::save(std::ofstream &stream)
{
    VAMIGA_PUBLIC
    defaults->save(stream);
}

void
DefaultsAPI::save(std::stringstream &stream)
{
    VAMIGA_PUBLIC
    defaults->save(stream);
}

string
DefaultsAPI::getRaw(const string &key) const
{
    VAMIGA_PUBLIC
    return defaults->getRaw(key);
}

i64
DefaultsAPI::get(const string &key) const
{
    VAMIGA_PUBLIC
    return defaults->get(key);
}

i64
DefaultsAPI::get(Opt opt, isize nr) const
{
    VAMIGA_PUBLIC
    return defaults->get(opt, nr);
}

string
DefaultsAPI::getFallbackRaw(const string &key) const
{
    VAMIGA_PUBLIC
    return defaults->getFallbackRaw(key);
}

i64
DefaultsAPI::getFallback(const string &key) const
{
    VAMIGA_PUBLIC
    return defaults->getFallback(key);
}

i64
DefaultsAPI::getFallback(Opt opt, isize nr) const
{
    VAMIGA_PUBLIC
    return defaults->getFallback(opt, nr);
}

void
DefaultsAPI::set(const string &key, const string &value)
{
    VAMIGA_PUBLIC
    defaults->set(key, value);
}

void
DefaultsAPI::set(Opt opt, const string &value)
{
    VAMIGA_PUBLIC
    defaults->set(opt, value);
}

void
DefaultsAPI::set(Opt opt, const string &value, std::vector<isize> objids)
{
    VAMIGA_PUBLIC
    defaults->set(opt, value, objids);
}

void
DefaultsAPI::set(Opt opt, i64 value)
{
    VAMIGA_PUBLIC
    defaults->set(opt, value);
}

void
DefaultsAPI::set(Opt opt, i64 value, std::vector<isize> objids)
{
    VAMIGA_PUBLIC
    defaults->set(opt, value, objids);
}

void
DefaultsAPI::setFallback(const string &key, const string &value)
{
    VAMIGA_PUBLIC
    defaults->setFallback(key, value);
}

void
DefaultsAPI::setFallback(Opt opt, const string &value)
{
    VAMIGA_PUBLIC
    defaults->setFallback(opt, value);
}

void
DefaultsAPI::setFallback(Opt opt, const string &value, std::vector<isize> objids)
{
    VAMIGA_PUBLIC
    defaults->setFallback(opt, value, objids);
}

void
DefaultsAPI::setFallback(Opt opt, i64 value)
{
    VAMIGA_PUBLIC
    defaults->setFallback(opt, value);
}

void
DefaultsAPI::setFallback(Opt opt, i64 value, std::vector<isize> objids)
{
    VAMIGA_PUBLIC
    defaults->setFallback(opt, value, objids);
}

void
DefaultsAPI::remove()
{
    VAMIGA_PUBLIC
    defaults->remove();
}

void
DefaultsAPI::remove(const string &key)
{
    VAMIGA_PUBLIC
    defaults->remove(key);
}

void
DefaultsAPI::remove(Opt opt)
{
    VAMIGA_PUBLIC
    defaults->remove(opt);
}

void
DefaultsAPI::remove(Opt opt, std::vector <isize> objids)
{
    VAMIGA_PUBLIC
    defaults->remove(opt, objids);
}


//
// RemoteManagerAPI
//

const RemoteManagerInfo &
RemoteManagerAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return remoteManager->info.current();
}

const RemoteManagerInfo &
RemoteManagerAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return remoteManager->info.backed();
}

void
RemoteManagerAPI::send(ServerType server, const string &payload)
{
    VAMIGA_PUBLIC
    remoteManager->send(server, payload);
}


//
// RetroShellAPI
//

const RetroShellInfo &
RetroShellAPI::getInfo() const
{
    VAMIGA_PUBLIC
    return retroShell->info.current();
}

const RetroShellInfo &
RetroShellAPI::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return retroShell->info.backed();
}

string
RetroShellAPI::text() const
{
    VAMIGA_PUBLIC_SUSPEND
    return string(retroShell->text());
}

void
RetroShellAPI::press(RSKey key, bool shift)
{
    VAMIGA_PUBLIC
    emu->put(Command(Cmd::RSH_PRESS_KEY, i64(key), i64(shift)));
}

void
RetroShellAPI::press(char c)
{
    VAMIGA_PUBLIC
    emu->put(Cmd::RSH_PRESS_CHAR, i64(c));
}

void
RetroShellAPI::press(const string &s)
{
    VAMIGA_PUBLIC
    emu->put(Cmd::RSH_PRESS_TEXT, s);
}

isize
RetroShellAPI::execScriptAsync(const fs::path &path)
{
    VAMIGA_PUBLIC
    return retroShell->asyncExecScript(path);
}

isize
RetroShellAPI::execScriptAsync(std::stringstream &ss)
{
    VAMIGA_PUBLIC
    return retroShell->asyncExecScript(ss);
}

isize
RetroShellAPI::execScriptAsync(const std::ifstream &fs)
{
    VAMIGA_PUBLIC
    return retroShell->asyncExecScript(fs);
}

isize
RetroShellAPI::execScriptAsync(const string &contents)
{
    VAMIGA_PUBLIC
    return retroShell->asyncExecScript(contents);
}

/*
void
RetroShellAPI::import(const FloppyDrive &dfn)
{
    VAMIGA_PUBLIC_SUSPEND
    retroShell->navigator.import(dfn);
}

void
RetroShellAPI::import(const HardDrive &hdn, isize part)
{
    VAMIGA_PUBLIC_SUSPEND
    retroShell->navigator.import(hdn, part);
}

void
RetroShellAPI::importDf(isize n)
{
    VAMIGA_PUBLIC_SUSPEND
    retroShell->navigator.importDf(n);
}

void
RetroShellAPI::importHd(isize n, isize part)
{
    VAMIGA_PUBLIC_SUSPEND
    retroShell->navigator.importHd(n, part);
}

void
RetroShellAPI::import(const fs::path &path, bool recursive, bool contents)
{
    VAMIGA_PUBLIC_SUSPEND
    retroShell->console.navImport(path, recursive, contents);
}
*/

void
RetroShellAPI::exportBlocks(const std::filesystem::path &path)
{
    VAMIGA_PUBLIC_SUSPEND
    retroShell->console.exportBlocks(path);
}

void
RetroShellAPI::setStream(std::ostream &os)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        retroShell->setStream(os);
    });
}


//
// VAmiga API
//

VAmiga::VAmiga() {

    emu = new Emulator();

    // Wire all APIs...

    // Components
    amiga.emu = emu;
    amiga.amiga = &emu->main;

    agnus.emu = emu;
    agnus.agnus = &emu->main.agnus;
    agnus.logicAnalyzer.emu = emu;
    agnus.logicAnalyzer.logicAnalyzer = &emu->main.logicAnalyzer;
    agnus.xray.emu = emu;
    agnus.xray.xray = &emu->main.agnus.xray;
    agnus.copper.emu = emu;
    agnus.copper.copper = &emu->main.agnus.copper;
    agnus.copper.breakpoints.emu = emu;
    agnus.copper.breakpoints.guards = &emu->main.agnus.copper.debugger.breakpoints;
    agnus.copper.breakpoints.type = GuardType::COPPER_BREAKPOINT;
    agnus.copper.watchpoints.emu = emu;
    agnus.copper.watchpoints.guards = &emu->main.agnus.copper.debugger.watchpoints;
    agnus.copper.watchpoints.type = GuardType::COPPER_WATCHPOINT;
    agnus.beamtraps.emu = emu;
    agnus.beamtraps.guards = &emu->main.agnus.debugger.beamtraps;
    agnus.beamtraps.type = GuardType::BEAMTRAP;
    agnus.blitter.emu = emu;
    agnus.blitter.blitter = &emu->main.agnus.blitter;

    ciaA.emu = emu;
    ciaA.cia = &emu->main.ciaA;

    ciaB.emu = emu;
    ciaB.cia = &emu->main.ciaB;

    cpu.emu = emu;
    cpu.cpu = &emu->main.cpu;
    cpu.debugger.emu = emu;
    cpu.debugger.cpu = &emu->main.cpu;
    cpu.breakpoints.emu = emu;
    cpu.breakpoints.guards = &emu->main.cpu.breakpoints;
    cpu.breakpoints.type = GuardType::BREAKPOINT;
    cpu.watchpoints.emu = emu;
    cpu.watchpoints.guards = &emu->main.cpu.watchpoints;
    cpu.watchpoints.type = GuardType::WATCHPOINT;
    cpu.catchpoints.emu = emu;
    cpu.catchpoints.guards = &emu->main.cpu.catchpoints;
    cpu.catchpoints.type = GuardType::CATCHPOINT;

    denise.emu = emu;
    denise.denise = &emu->main.denise;

    mem.emu = emu;
    mem.mem = &emu->main.mem;
    mem.debugger.emu = emu;
    mem.debugger.mem = &emu->main.mem;

    paula.emu = emu;
    paula.paula = &emu->main.paula;
    paula.audioChannel0.emu = emu;
    paula.audioChannel0.paula = &emu->main.paula;
    paula.audioChannel1.emu = emu;
    paula.audioChannel1.paula = &emu->main.paula;
    paula.audioChannel2.emu = emu;
    paula.audioChannel2.paula = &emu->main.paula;
    paula.audioChannel3.emu = emu;
    paula.audioChannel3.paula = &emu->main.paula;
    paula.diskController.emu = emu;
    paula.diskController.diskController = &emu->main.paula.diskController;
    paula.uart.emu = emu;
    paula.uart.uart = &emu->main.paula.uart;

    rtc.emu = emu;
    rtc.rtc = &emu->main.rtc;

    // Ports
    audioPort.emu = emu;
    audioPort.port = &emu->main.audioPort;

    controlPort1.emu = emu;
    controlPort1.controlPort = &emu->main.controlPort1;
    controlPort1.joystick.emu = emu;
    controlPort1.joystick.joystick = &emu->main.controlPort1.joystick;
    controlPort1.mouse.emu = emu;
    controlPort1.mouse.mouse = &emu->main.controlPort1.mouse;

    controlPort2.emu = emu;
    controlPort2.controlPort = &emu->main.controlPort2;
    controlPort2.joystick.emu = emu;
    controlPort2.joystick.joystick = &emu->main.controlPort2.joystick;
    controlPort2.mouse.emu = emu;
    controlPort2.mouse.mouse = &emu->main.controlPort2.mouse;

    serialPort.emu = emu;
    serialPort.serialPort = &emu->main.serialPort;

    videoPort.emu = emu;
    videoPort.videoPort = &emu->main.videoPort;

    // Peripherals
    df0.emu = emu;
    df0.drive = &emu->main.df0;

    df1.emu = emu;
    df1.drive = &emu->main.df1;

    df2.emu = emu;
    df2.drive = &emu->main.df2;

    df3.emu = emu;
    df3.drive = &emu->main.df3;

    hd0.emu = emu;
    hd0.drive = &emu->main.hd0;
    hd0.controller.emu = emu;
    hd0.controller.controller = &emu->main.hd0con;

    hd1.emu = emu;
    hd1.drive = &emu->main.hd1;
    hd1.controller.emu = emu;
    hd1.controller.controller = &emu->main.hd1con;

    hd2.emu = emu;
    hd2.drive = &emu->main.hd2;
    hd2.controller.emu = emu;
    hd2.controller.controller = &emu->main.hd2con;

    hd3.emu = emu;
    hd3.drive = &emu->main.hd3;
    hd3.controller.emu = emu;
    hd3.controller.controller = &emu->main.hd3con;

    cd0.emu = emu;
    cd0.motherboard = &emu->main.motherboard;
    
    keyboard.emu = emu;
    keyboard.keyboard = &emu->main.keyboard;

    shaderSettings.emu = emu;
    shaderSettings.shaderSettings = &emu->main.shaderSettings;

    // Misc

    msgQueue.emu = emu;
    msgQueue.msgQueue = &emu->main.msgQueue;

    remoteManager.emu = emu;
    remoteManager.remoteManager = &emu->main.remoteManager;

    retroShell.emu = emu;
    retroShell.retroShell = &emu->main.retroShell;
}

VAmiga::~VAmiga()
{
    VAMIGA_PUBLIC

    // A suspended emulator thread cannot be halted, so give up forgotten suspensions
    while (emu->isSuspendedByCurrentThread()) emu->resume();

    halt();
    delete emu;
}

string
VAmiga::version()
{
    return Amiga::version();
}

string
VAmiga::build()
{
    return Amiga::build();
}

string
VAmiga::snapshotVersion()
{
    return Amiga::snapshotVersion();
}

const EmulatorInfo &
VAmiga::getInfo() const
{
    VAMIGA_PUBLIC
    return emu->info.current();
}

const EmulatorInfo &
VAmiga::getCachedInfo() const
{
    VAMIGA_PUBLIC
    return emu->info.backed();
}

const EmulatorMetrics &
VAmiga::getMetrics() const
{
    VAMIGA_PUBLIC
    return emu->metrics.current();
}

const EmulatorMetrics &
VAmiga::getCachedMetrics() const
{
    VAMIGA_PUBLIC
    return emu->metrics.backed();
}

bool
VAmiga::isPoweredOn() const
{
    VAMIGA_PUBLIC
    return emu->main.isPoweredOn();
}

bool
VAmiga::isPoweredOff() const
{
    VAMIGA_PUBLIC
    return emu->main.isPoweredOff();
}

bool
VAmiga::isPaused() const
{
    VAMIGA_PUBLIC
    return emu->main.isPaused();
}

bool
VAmiga::isRunning() const
{
    VAMIGA_PUBLIC
    return emu->main.isRunning();
}

bool
VAmiga::isSuspended() const
{
    VAMIGA_PUBLIC
    return emu->isSuspended();
}

bool
VAmiga::isHalted() const
{
    VAMIGA_PUBLIC
    return emu->main.isHalted();
}

bool
VAmiga::isWarping() const
{
    VAMIGA_PUBLIC
    return emu->isWarping();
}

bool
VAmiga::isTracking() const
{
    VAMIGA_PUBLIC
    return emu->isTracking();
}

void
VAmiga::checkReady() const
{
    VAMIGA_PUBLIC
    emu->checkReady();
}

void
VAmiga::powerOn()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::POWER_ON));
}

void
VAmiga::powerOnAsync()
{
    VAMIGA_PUBLIC
    emu->put(Cmd::POWER_ON);
}

void
VAmiga::powerOff()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::POWER_OFF));
}

void
VAmiga::powerOffAsync()
{
    VAMIGA_PUBLIC
    emu->put(Cmd::POWER_OFF);
}

void
VAmiga::run()
{
    VAMIGA_PUBLIC
    
    // Throw an exception if the emulator is not ready to run
    checkReady();
    
    emu->sendAndWait(Command(Cmd::RUN));
}

void
VAmiga::runAsync()
{
    VAMIGA_PUBLIC
    
    // Throw an exception if the emulator is not ready to run
    checkReady();
    
    emu->put(Cmd::RUN);
}

void
VAmiga::pause()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::PAUSE));
}

void
VAmiga::pauseAsync()
{
    VAMIGA_PUBLIC
    emu->put(Cmd::PAUSE);
}

void
VAmiga::hardReset()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::HARD_RESET));
}

void 
VAmiga::hardResetAsync()
{
    VAMIGA_PUBLIC
    emu->put(Cmd::HARD_RESET);
}

void
VAmiga::softReset()
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::SOFT_RESET));
}

void
VAmiga::softResetAsync()
{
    VAMIGA_PUBLIC
    emu->put(Cmd::SOFT_RESET);
}

void
VAmiga::halt()
{
    VAMIGA_PUBLIC
    
    // Nothing to do without a running emulator thread
    if (!emu->isLaunched()) return;

    // A suspended thread cannot process the halt command, so waiting for it would never end
    if (emu->isSuspendedByCurrentThread()) throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread is suspended by the calling thread.");

    // Signal the emulator to halt
    emu->put(Cmd::HALT);
    
    // Wait for the thread to terminate
    emu->join();
}

void
VAmiga::warpOn(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::WARP_ON, source));
}

void
VAmiga::warpOnAsync(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::WARP_ON, source);
}

void
VAmiga::warpOff(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::WARP_OFF, source));
}

void
VAmiga::warpOffAsync(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::WARP_OFF, source);
}

void
VAmiga::trackOn(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::TRACK_ON, source));
}

void
VAmiga::trackOnAsync(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::TRACK_ON, source);
}

void
VAmiga::trackOff(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::TRACK_OFF, source));
}

void
VAmiga::trackOffAsync(isize source)
{
    VAMIGA_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::TRACK_OFF, source);
}

void
VAmiga::stepInto()
{
    VAMIGA_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::STEP_INTO));
}

void
VAmiga::stepOver()
{
    VAMIGA_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::STEP_OVER));
}

void
VAmiga::finishLine()
{
    VAMIGA_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::FINISH_LINE));
}

void
VAmiga::finishFrame()
{
    VAMIGA_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::FINISH_FRAME));
}

void
VAmiga::wakeUp()
{
    VAMIGA_PUBLIC
    emu->wakeUp();
}

void
VAmiga::launch(const void *listener, Callback *func)
{
    VAMIGA_PUBLIC
    emu->launch(listener, func);
}

void
VAmiga::removeListener()
{
    VAMIGA_PUBLIC
    emu->main.msgQueue.setListener(nullptr, nullptr);
}

bool
VAmiga::isLaunched() const
{
    VAMIGA_PUBLIC
    return emu->isLaunched();
}

i64
VAmiga::get(Opt opt) const
{
    VAMIGA_PUBLIC
    return emu->get(opt);
}

i64
VAmiga::get(Opt opt, isize id) const
{
    VAMIGA_PUBLIC
    return emu->get(opt, id);
}

void
VAmiga::setAsync(ModelPreset model)
{
    VAMIGA_PUBLIC
    putAsync(Cmd::CONFIG_MODEL, (i64)model);
}

void
VAmiga::setAsync(MonitorPreset monitor)
{
    VAMIGA_PUBLIC
    putAsync(Cmd::CONFIG_MONITOR, (i64)monitor);
}

void
VAmiga::setAsync(ProfilePreset profile)
{
    VAMIGA_PUBLIC
    putAsync(Cmd::CONFIG_PROFILE, (i64)profile);
}

void
VAmiga::setAsync(Opt opt, i64 value)
{
    VAMIGA_PUBLIC
    putAsync(Cmd::CONFIG_ALL, ConfigCmd { .option = opt, .value = value });
}

void
VAmiga::set(ModelPreset model)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_MODEL, (i64)model));
}

void
VAmiga::set(MonitorPreset monitor)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_MONITOR, (i64)monitor));
}

void
VAmiga::set(ProfilePreset profile)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_PROFILE, (i64)profile));
}

OptionList
VAmiga::presetOptions(ModelPreset model)
{
    return Amiga::presetOptions(model);
}

OptionList
VAmiga::presetOptions(MonitorPreset monitor)
{
    return Amiga::presetOptions(monitor);
}

OptionList
VAmiga::presetOptions(ProfilePreset profile)
{
    return Amiga::presetOptions(profile);
}

std::vector<u32>
VAmiga::shippedRoms(ModelPreset model)
{
    return Amiga::shippedRoms(model);
}

void
VAmiga::set(Opt opt, i64 value)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_ALL, ConfigCmd { .option = opt, .value = value }));
}

void
VAmiga::set(Opt opt, i64 value, isize id)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG, ConfigCmd { .option = opt, .value = value, .id = id }));
}

void
VAmiga::check(Opt opt, i64 value)
{
    VAMIGA_PUBLIC
    emu->check(opt, value);
}

void
VAmiga::check(Opt opt, i64 value, isize id)
{
    VAMIGA_PUBLIC
    emu->check(opt, value, { id });
}

void
VAmiga::setAsync(Opt opt, i64 value, isize id)
{
    VAMIGA_PUBLIC
    putAsync(Cmd::CONFIG, ConfigCmd { .option = opt, .value = value, .id = id });
}

void
VAmiga::sync()
{
    VAMIGA_PUBLIC

    // A command that does nothing: once it has been carried out, so has everything before it
    emu->sendAndWait(Command(Cmd::NONE));
}

void
VAmiga::exportConfig(const fs::path &path, bool diff) const
{
    VAMIGA_PUBLIC_SUSPEND
    emu->main.exportConfig(path, diff);
}

void
VAmiga::exportConfig(std::ostream &stream, bool diff) const
{
    VAMIGA_PUBLIC_SUSPEND
    emu->main.exportConfig(stream, diff);
}

void
VAmiga::call(const std::function<void()> &fn)
{
    VAMIGA_PUBLIC
    emu->call(fn);
}

void
VAmiga::callAsync(std::function<void()> fn, std::function<void(std::exception_ptr)> done)
{
    VAMIGA_PUBLIC
    emu->callAsync(std::move(fn), std::move(done));
}

void
VAmiga::put(const Command &cmd, const std::string &str)
{
    VAMIGA_PUBLIC
    emu->sendAndWait(cmd, str);
}

void
VAmiga::putAsync(const Command &cmd, const std::string &str)
{
    VAMIGA_PUBLIC
    emu->put(cmd, str);
}


//
// AmigaAPI
//

std::unique_ptr<Snapshot>
AmigaAPI::takeSnapshot(Compressor compressor)
{
    VAMIGA_PUBLIC

    std::unique_ptr<Snapshot> result;
    emu->call([&]{ result = amiga->takeSnapshot(compressor); });
    return result;
}

void
AmigaAPI::scheduleSnapshot(Compressor compressor, isize delay, bool repeat)
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->scheduleSnapshot(compressor, delay, repeat); });
}

bool
AmigaAPI::isWorkspaceOption(Opt opt) const
{
    VAMIGA_PUBLIC

    // Which component owns an option never changes. No need to sync.
    return amiga->isWorkspaceOption(opt);
}

std::optional<RVMInfo>
AmigaAPI::getRVMInfo() const
{
    VAMIGA_PUBLIC
    std::optional<RVMInfo> result;
    emu->call([&]{
        if (auto *rvm = amiga->getRVM()) result = RVMInfo { rvm->root(), rvm->getManifest() };
    });
    return result;
}

void
AmigaAPI::loadVm(const fs::path &path, const utl::UUID &snapshot)
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->loadVm(path, snapshot); });
}

void
AmigaAPI::saveVm() const
{
    VAMIGA_PUBLIC_SUSPEND
    amiga->saveVm();
}

void
AmigaAPI::saveVmAsync() const
{
    VAMIGA_PUBLIC
    emu->callAsync([this]{
        try { amiga->saveVm(); } catch (...) {
            amiga->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
AmigaAPI::saveVmAs(const fs::path &path) const
{
    VAMIGA_PUBLIC_SUSPEND
    amiga->saveVmAs(path);
}

void
AmigaAPI::saveVmAsAsync(const fs::path &path) const
{
    VAMIGA_PUBLIC
    emu->callAsync([this, path]{
        try { amiga->saveVmAs(path); } catch (...) {
            amiga->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
AmigaAPI::hibernate(bool workspace, bool snapshot) const
{
    VAMIGA_PUBLIC_SUSPEND
    amiga->hibernate(workspace, snapshot);
}

void
AmigaAPI::hibernateAsync(bool workspace, bool snapshot) const
{
    VAMIGA_PUBLIC
    emu->callAsync([this, workspace, snapshot]{
        try { amiga->hibernate(workspace, snapshot); } catch (...) {
            amiga->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
AmigaAPI::cancelScheduledSnapshots()
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->cancelScheduledSnapshots(); });
}

void
AmigaAPI::loadWorkspace(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        amiga->loadWorkspace(path);
    });
}


void
AmigaAPI::loadSnapshot(const Snapshot &snapshot)
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->loadSnapshot(snapshot); });
}

void
AmigaAPI::loadSnapshotAsync(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->callAsync([this, path]{ amiga->loadSnapshot(path); });
}

void
AmigaAPI::loadSnapshotAsync(const utl::UUID &uuid)
{
    VAMIGA_PUBLIC
    emu->callAsync([this, uuid]{ amiga->loadSnapshot(uuid); });
}

void
AmigaAPI::loadSnapshot(const fs::path &path)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        amiga->loadSnapshot(path);
    });
}

void
AmigaAPI::saveSnapshot(const fs::path &path, Compressor compressor) const
{
    VAMIGA_PUBLIC_SUSPEND
    amiga->saveSnapshot(path, compressor);
}

void
AmigaAPI::saveSnapshotAsync(Compressor compressor) const
{
    VAMIGA_PUBLIC
    emu->callAsync([this, compressor]{
        try { amiga->saveSnapshot(compressor); } catch (...) {
            amiga->msgQueue.put(Msg::SNAPSHOT_SAVED, std::current_exception());
        }
    });
}

void
AmigaAPI::removeSnapshot(const utl::UUID &uuid)
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->removeSnapshot(uuid); });
}

isize
AmigaAPI::defaultSnapshotLimit()
{
    return Amiga::defaultSnapshotLimit;
}

isize
AmigaAPI::getSnapshotLimit() const
{
    VAMIGA_PUBLIC
    isize result = 0;
    emu->call([&]{ result = amiga->getSnapshotLimit(); });
    return result;
}

void
AmigaAPI::setSnapshotLimit(isize limit)
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->setSnapshotLimit(limit); });
}

utl::UUID
AmigaAPI::saveScreenshot(const u8 *data, isize size, const string &extension)
{
    VAMIGA_PUBLIC
    utl::UUID result;
    emu->call([&]{ result = amiga->saveScreenshot(data, size, extension); });
    return result;
}

void
AmigaAPI::removeScreenshot(const utl::UUID &uuid)
{
    VAMIGA_PUBLIC
    emu->call([&]{ amiga->removeScreenshot(uuid); });
}

u64
AmigaAPI::getAutoInspectionMask() const
{
    VAMIGA_PUBLIC
    return amiga->getAutoInspectionMask();
}

void
AmigaAPI::setAutoInspectionMask(u64 mask)
{
    VAMIGA_PUBLIC
    emu->call([&]{
        amiga->setAutoInspectionMask(mask);
    });
}

void
AmigaAPI::setAutoInspectionMaskAsync(u64 mask)
{
    VAMIGA_PUBLIC
    emu->put(Cmd::INSPECTION_TARGET, i64(mask));
}

bool
AmigaAPI::getMsg(Message &msg, std::exception_ptr &exception)
{
    VAMIGA_PUBLIC
    return amiga->msgQueue.get(msg, exception);
}


//
// Danger zone: raw access to the components
//

Emulator &
VAmiga::getEmulator()
{
    return *emu;
}

Amiga &
VAmiga::getAmiga()
{
    return *amiga.amiga;
}

Agnus &
VAmiga::getAgnus()
{
    return *agnus.agnus;
}

LogicAnalyzer &
VAmiga::getLogicAnalyzer()
{
    return *agnus.logicAnalyzer.logicAnalyzer;
}

XRay &
VAmiga::getXRay()
{
    return *agnus.xray.xray;
}

Copper &
VAmiga::getCopper()
{
    return *agnus.copper.copper;
}

Blitter &
VAmiga::getBlitter()
{
    return *agnus.blitter.blitter;
}

CIA &
VAmiga::getCIA(isize nr)
{
    if (nr < 0 || nr > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return nr == 0 ? *ciaA.cia : *ciaB.cia;
}

CPU &
VAmiga::getCPU()
{
    return *cpu.cpu;
}

Denise &
VAmiga::getDenise()
{
    return *denise.denise;
}

Memory &
VAmiga::getMemory()
{
    return *mem.mem;
}

Paula &
VAmiga::getPaula()
{
    return *paula.paula;
}

DiskController &
VAmiga::getDiskController()
{
    return *paula.diskController.diskController;
}

UART &
VAmiga::getUART()
{
    return *paula.uart.uart;
}

RTC &
VAmiga::getRTC()
{
    return *rtc.rtc;
}

AudioPort &
VAmiga::getAudioPort()
{
    return *audioPort.port;
}

ControlPort &
VAmiga::getControlPort(isize nr)
{
    if (nr < 0 || nr > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return nr == 0 ? *controlPort1.controlPort : *controlPort2.controlPort;
}

Joystick &
VAmiga::getJoystick(isize port)
{
    if (port < 0 || port > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return port == 0 ? *controlPort1.joystick.joystick : *controlPort2.joystick.joystick;
}

Mouse &
VAmiga::getMouse(isize port)
{
    if (port < 0 || port > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return port == 0 ? *controlPort1.mouse.mouse : *controlPort2.mouse.mouse;
}

SerialPort &
VAmiga::getSerialPort()
{
    return *serialPort.serialPort;
}

VideoPort &
VAmiga::getVideoPort()
{
    return *videoPort.videoPort;
}

FloppyDrive &
VAmiga::getFloppyDrive(isize nr)
{
    if (nr < 0 || nr > 3) throw CoreError(CoreError::OPT_INV_ARG, "0...3");

    return *df[nr]->drive;
}

HardDrive &
VAmiga::getHardDrive(isize nr)
{
    if (nr < 0 || nr > 3) throw CoreError(CoreError::OPT_INV_ARG, "0...3");

    return *hd[nr]->drive;
}

HdController &
VAmiga::getHdController(isize nr)
{
    if (nr < 0 || nr > 3) throw CoreError(CoreError::OPT_INV_ARG, "0...3");

    return *hd[nr]->controller.controller;
}

Keyboard &
VAmiga::getKeyboard()
{
    return *keyboard.keyboard;
}

MsgQueue &
VAmiga::getMsgQueue()
{
    return *msgQueue.msgQueue;
}

RemoteManager &
VAmiga::getRemoteManager()
{
    return *remoteManager.remoteManager;
}

RetroShell &
VAmiga::getRetroShell()
{
    return *retroShell.retroShell;
}

Defaults &
VAmiga::getDefaults()
{
    return *defaults.defaults;
}

}
