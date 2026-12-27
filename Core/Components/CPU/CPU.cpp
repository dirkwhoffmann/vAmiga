// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "CmdQueue.h"
#include "Emulator.h"
#include "CPU.h"
#include "Agnus.h"
#include "Amiga.h"
#include "Memory.h"
#include "MsgQueue.h"
#include "utl/support.h"
#include "utl/io.h"


//
// Moira
//

namespace vamiga::moira {

void
Moira::sync(int cycles)
{
    CPU *cpu = (CPU *)this;

    if (!cpu->config.overclocking) {

        // Advance the CPU clock
        clock += cycles;

        // Emulate Agnus up to the same cycle
        agnus.execute(CPU_AS_DMA_CYCLES(cycles));

    } else {

        // Compute the number of mico-cycles executed in one DMA cycle
        auto microCyclesPerCycle = 2 * cpu->config.overclocking;

        // Execute some cycles at normal speed if required
        while (cpu->slowCycles && cycles) {

            cpu->debt += microCyclesPerCycle;
            cycles--;
            cpu->slowCycles--;
        }

        // Execute all other cycles
        cpu->debt += cycles;

        while (cpu->debt >= microCyclesPerCycle) {

            // Advance the CPU clock by one DMA cycle
            clock += 2;

            // Emulate Agnus for one DMA cycle
            agnus.execute();

            cpu->debt -= microCyclesPerCycle;
        }
    }
}

u8
Moira::read8(u32 addr) const
{
    return mem.peek8<Accessor::CPU>(addr);
}

u16
Moira::read16(u32 addr) const
{
    return mem.peek16<Accessor::CPU>(addr);
}

u32
Moira::read32(u32 addr) const
{
    return mem.peek32<Accessor::CPU>(addr);
}

u16
Moira::read16Dasm(u32 addr) const
{
    auto result = mem.spypeek16<Accessor::CPU>(addr);
    
    // For LINE-A instructions, check if the opcode is a software trap
    if (Debugger::isLineAInstr(result)) result = debugger.swTraps.resolve(result);

    return result;
}

u16
Moira::read16OnReset(u32 addr) const
{
    return mem.chip ? read16(addr) : 0;
}

void
Moira::write8(u32 addr, u8 val) const
{
    if CONSTEXPR (LOG_XFILES != LOG_OFF) {
        if (addr - reg.pc < 5) xfiles("write8 close to PC %x\n", reg.pc);
    }
    mem.poke8 <Accessor::CPU> (addr, val);
}

void
Moira::write16(u32 addr, u16 val) const
{
    if CONSTEXPR (LOG_XFILES != LOG_OFF) {
        if (addr - reg.pc < 5) xfiles("write16 close to PC %x\n", reg.pc);
    }
    mem.poke16 <Accessor::CPU> (addr, val);
}

void
Moira::write32(u32 addr, u32 val) const
{
    if CONSTEXPR (LOG_XFILES != LOG_OFF) {
        if (addr - reg.pc < 5) xfiles("write32 close to PC %x\n", reg.pc);
    }
    mem.poke32 <Accessor::CPU> (addr, val);
}

u8
Moira::dsack(u32 addr) const
{
    return mem.dsack(addr);
}

bool
Moira::ciin(u32 addr) const
{
    return mem.ciin(addr);
}

bool
Moira::acceptsTasWrite(u32 addr) const
{
    return true;
}

bool
Moira::handleIllegal(u16 opcode, u32 &pc)
{
    return false;
}

bool
Moira::handleTrap(u8 nr, u32 &pc)
{
    return false;
}

IrqMode
Moira::readIrqVector(u8 level, u8 *vector) const
{
    return IrqMode::AUTO;
}

void
Moira::willExecute(const char *func, Instr I, Mode M, Size S, u16 opcode)
{
    switch (I) {

        case Instr::STOP:

            if (!(opcode & 0x2000)) {
                // xfiles("STOP instruction (%x)\n", opcode);
            }
            break;

        case Instr::TAS:

            xfiles("TAS instruction\n");
            break;

        case Instr::BKPT:

            xfiles("BKPT instruction\n");
            break;

        default:
        {
            
            char str[128];
            disassembleInstr(str, reg.pc0);
            printf("%s\n", str);
            break;
        }
    }
}

void
Moira::didExecute(const char *func, Instr I, Mode M, Size S, u16 opcode)
{
    switch (I) {

        case Instr::RESET:

            xfiles("RESET instruction\n");
            amiga.softReset();
            break;

        default:
            break;
    }
}

void
Moira::willAccessBus(u32 addr, Size size, bool write)
{

}

void
Moira::willExecute(CpuSpaceType type, u8 arg)
{

}

void
Moira::didExecute(CpuSpaceType type, u8 arg)
{

}

void
Moira::didLogInstruction(const Registers &reg)
{
    if CONSTEXPR (TRACE_FRAME != -1) {

        if (agnus.pos.frame == TRACE_FRAME) {

            char sr[18], instr[128];
            disassembleSR(sr, reg.sr);
            disassembleInstr(instr, reg.pc0);
            
            logmsg(LOG_TRACE, "%s  %s\n", sr, instr);
        }
    }
}

void
Moira::willExecute(M68kException exc, u16 vector)
{
    /*
    switch (exc) {

        case RESET:             xfiles("RESET\n");              break;
        case EXC_BUS_ERROR:     xfiles("EXC_BUS_ERROR\n");      break;
        case ADDRESS_ERROR:     xfiles("ADDRESS_ERROR\n");      break;
        case ILLEGAL:           xfiles("ILLEGAL\n");            break;
        case DIVIDE_BY_ZERO:    xfiles("DIVIDE_BY_ZERO\n");     break;
        case CHK:               xfiles("CHK\n");                break;
        case TRAPV:             xfiles("TRAPV\n");              break;
        case EXC_PRIVILEGE:     xfiles("EXC_PRIVILEGE\n");      break;
        case TRACE:             xfiles("TRACE\n");              break;
        case LINEA:             xfiles("LINEA\n");              break;
        case LINEF:             xfiles("LINEF\n");              break;
        case FORMAT_ERROR:      xfiles("FORMAT_ERROR\n");       break;
        case IRQ_UNINITIALIZED: xfiles("IRQ_UNINITIALIZED\n");  break;
        case IRQ_SPURIOUS:      xfiles("IRQ_SPURIOUS\n");       break;
        case TRAP:              xfiles("TRAP\n");               break;

        default:
            break;
    }
    */
}

void
Moira::didExecute(M68kException exc, u16 vector)
{

}

void
Moira::didResetCPU()
{
    emulator.isTracking() ? debugger.enableLogging() : debugger.disableLogging();
}

void
Moira::didHaltCPU()
{
    msgQueue.put(Msg::CPU_HALT);
}

void
Moira::didEnableMMU()
{

}

void
Moira::didDisableMMU()
{

}

void
Moira::willInterrupt(u8 level)
{
    logmsg(LOG_INT, "Executing level %d IRQ\n", level);
}

void
Moira::didChangePC(u32 addr)
{

}

void
Moira::didJumpToVector(int nr, u32 addr)
{
    bool isIrqException = nr >= 24 && nr <= 31;

    if (isIrqException) {
        logmsg(LOG_INT, "Exception %d: Changing PC to %x\n", nr, addr);
    }
}

void
Moira::didChangeCACR(u32 value)
{

}

void
Moira::didChangeCAAR(u32 value)
{

}

void
Moira::didReachSoftstop(u32 addr)
{
    amiga.setFlag(RL::SOFTSTOP_REACHED);
}

void
Moira::didReachBreakpoint(u32 addr)
{
    amiga.setFlag(RL::BREAKPOINT_REACHED);
}

void
Moira::didReachWatchpoint(u32 addr)
{
    amiga.setFlag(RL::WATCHPOINT_REACHED);
}

void
Moira::didReachCatchpoint(u8 vector)
{
    amiga.setFlag(RL::CATCHPOINT_REACHED);
}

void
Moira::didReachSoftwareTrap(u32 addr)
{
    amiga.setFlag(RL::SWTRAP_REACHED);
}

}


//
// CPU
//

namespace vamiga {

CPU::CPU(Amiga& ref) : moira::Moira(ref)
{
    info.bind([this] { return cacheInfo(); } );
}

i64
CPU::getOption(Opt option) const
{
    switch (option) {

        case Opt::CPU_REVISION:      return (long)config.revision;
        case Opt::CPU_DASM_REVISION: return (long)config.dasmRevision;
        case Opt::CPU_DASM_SYNTAX:   return (long)config.dasmSyntax;
        case Opt::CPU_DASM_NUMBERS:  return (long)config.dasmNumbers;
        case Opt::CPU_OVERCLOCKING:  return (long)config.overclocking;
        case Opt::CPU_RESET_VAL:     return (long)config.regResetVal;
        case Opt::CPU_START_DELAY:   return (long)config.startDelay;
        case Opt::CPU_COPROCESSOR:   return (long)config.copro;

        default:
            fatalError;
    }
}

void
CPU::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::CPU_REVISION:

            if (!CPURevEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, CPURevEnum::keyList());
            }
            return;

        case Opt::CPU_COPROCESSOR:

            if (!CoproEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, CoproEnum::keyList());
            }
            return;

        case Opt::CPU_DASM_REVISION:

            if (!DasmRevEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, DasmRevEnum::keyList());
            }
            return;

        case Opt::CPU_DASM_SYNTAX:

            if (!DasmSyntaxEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, DasmSyntaxEnum::keyList());
            }
            return;

        case Opt::CPU_DASM_NUMBERS:

            if (!DasmNumbersEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, DasmNumbersEnum::keyList());
            }
            return;

        case Opt::CPU_OVERCLOCKING:
        case Opt::CPU_RESET_VAL:

            return;

        case Opt::CPU_START_DELAY:

            if (value < 0 || value > 1000) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...1000");
            }
            return;
            
        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

// Translates a number format for Moira
static moira::DasmNumberFormat
numberFormat(DasmNumbers numbers)
{
    const bool hex = numbers == DasmNumbers::HEX;

    return moira::DasmNumberFormat {

        .prefix = hex ? "$" : "",
        .radix = u8(hex ? 16 : 10),
        .upperCase = false,
        .plainZero = false
    };
}

void
CPU::setOption(Opt option, i64 value)
{
    auto cpuModel  = [&](CPURev rev) { return moira::CPUModel(rev); };
    auto cpModel   = [&](Copro rev) { return moira::CPModel(rev); };
    auto dasmModel = [&](DasmRev rev) { return moira::CPUModel(rev); };
    auto syntax    = [&](DasmSyntax rev) { return moira::Syntax(rev); };

    switch (option) {

        case Opt::CPU_REVISION:

            config.revision = CPURev(value);
            setModel(cpuModel(config.revision), dasmModel(config.dasmRevision));
            return;

        case Opt::CPU_COPROCESSOR:

            config.copro = Copro(value);
            setCPModel(cpModel(config.copro));
            return;

            
        case Opt::CPU_DASM_REVISION:

            config.dasmRevision = DasmRev(value);
            setModel(cpuModel(config.revision), dasmModel(config.dasmRevision));
            return;

        case Opt::CPU_DASM_SYNTAX:

        {
            config.dasmSyntax = DasmSyntax(value);

            auto style = getDasmStyle();
            style.syntax = syntax(config.dasmSyntax);
            setDasmStyle(style);
            return;
        }

        case Opt::CPU_DASM_NUMBERS:

            config.dasmNumbers = DasmNumbers(value);

        {
            auto style = getDasmStyle();
            style.numberFormat = numberFormat(config.dasmNumbers);
            setDasmStyle(style);
            return;
        }

        case Opt::CPU_OVERCLOCKING:

            config.overclocking = isize(value);
            msgQueue.put(Msg::OVERCLOCKING, config.overclocking);
            return;

        case Opt::CPU_RESET_VAL:

            config.regResetVal = u32(value);
            return;

        case Opt::CPU_START_DELAY:

            config.startDelay = isize(value);
            return;
            
        default:
            fatalError;
    }
}

void
CPU::_didReset(bool hard)
{
    if (hard) {

        // Make sure the correct memory banks are seen
        mem.updateMemSrcTables();
        
        // Reset the Moira core (its state has been cleared in serialize())
        Moira::reset();
        
        // Initialize all data and address registers with the startup value
        for(int i = 0; i < 8; i++) reg.d[i] = reg.a[i] = config.regResetVal;
        reg.a[7] = reg.isp;
        
        // Remove all recorded instructions and set the log flag if needed
        debugger.clearLog();
        if (emulator.isTracking()) flags |= moira::State::LOGGING;

        // Arm the frame tracer if the very first frame is to be traced
        if CONSTEXPR (TRACE_FRAME == 0) emulator.trackOn(TRACE_SOURCE);

    } else {
        
        /* "The RESET instruction causes the processor to assert RESET for 124
         *  clock periods toreset the external devices of the system. The
         *  internal state of the processor is not affected. Neither the status
         *  register nor any of the internal registers is affected by an
         *  internal reset operation. All external devices in the system should
         *  be reset at the completion of the RESET instruction."
         *  [Motorola M68000 User Manual]
         */
    }
}

CPUInfo
CPU::cacheInfo() const
{
    CPUInfo info;

    info.clock = clock;

    info.pc0 = getPC0() & 0xFFFFFF;
    info.ird = getIRD();
    info.irc = getIRC();

    for (int i = 0; i < 8; i++) {
        info.d[i] = getD(i);
        info.a[i] = getA(i);
    }
    info.isp = getISP();
    info.usp = getUSP();
    info.msp = getMSP();
    info.vbr = getVBR();
    info.sr = getSR();
    info.sfc = (u8)getSFC();
    info.dfc = (u8)getDFC();
    info.cacr = (u8)getCACR();
    info.caar = (u8)getCAAR();
    info.ipl = (u8)getIPL();
    info.fc = (u8)getFC();

    info.halt = isHalted();

    return info;
}

void
CPU::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    auto print = [&](const string &name, const GuardList &guards) {

        for (int i = 0; i < guards.elements(); i++) {

            auto bp = *guards.guardNr(i);

            os << tab(name + " " + std::to_string(i));
            os << hex(bp.addr);

            if (!bp.enabled) os << " (Disabled)";
            else if (bp.ignore) os << " (Disabled for " << dec(bp.ignore) << " hits)";
            os << std::endl;
        }
    };

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::Registers) {
        
        os << tab("PC");
        os << hex(reg.pc0) << std::endl;
        os << std::endl;
        
        os << tab("ISP");
        os << hex(reg.isp) << std::endl;
        os << tab("USP");
        os << hex(reg.usp) << std::endl;
        os << tab("IRC");
        os << hex(queue.irc) << std::endl;
        os << tab("IRD");
        os << hex(queue.ird) << std::endl;
        os << std::endl;
        
        os << tab("D0 - D3");
        os << hex(reg.d[0]) << ' ' << hex(reg.d[1]) << ' ';
        os << hex(reg.d[2]) << ' ' << hex(reg.d[3]) << ' ' << std::endl;
        os << tab("D4 - D7");
        os << hex(reg.d[4]) << ' ' << hex(reg.d[5]) << ' ';
        os << hex(reg.d[6]) << ' ' << hex(reg.d[7]) << ' ' << std::endl;
        os << tab("A0 - A3");
        os << hex(reg.a[0]) << ' ' << hex(reg.a[1]) << ' ';
        os << hex(reg.a[2]) << ' ' << hex(reg.a[3]) << ' ' << std::endl;
        os << tab("A4 - A7");
        os << hex(reg.a[4]) << ' ' << hex(reg.a[5]) << ' ';
        os << hex(reg.a[6]) << ' ' << hex(reg.a[7]) << ' ' << std::endl;
        os << std::endl;
        
        os << tab("Flags");
        os << (reg.sr.t1 ? 'T' : 't');
        os << (reg.sr.t0 ? 'T' : 't');
        os << (reg.sr.s ? 'S' : 's');
        os << (reg.sr.m ? 'M' : 'm') << "-";
        os << "<" << dec(reg.sr.ipl) << ">---";
        os << (reg.sr.x ? 'X' : 'x');
        os << (reg.sr.n ? 'N' : 'n');
        os << (reg.sr.z ? 'Z' : 'z');
        os << (reg.sr.v ? 'V' : 'v');
        os << (reg.sr.c ? 'C' : 'c') << std::endl;
    }

    if (category == Category::State) {

        os << tab("Clock");
        os << dec(clock) << std::endl;
        os << tab("Flags");
        os << hex((u16)flags) << std::endl;

        if (flags) {

            using namespace moira::State;
            
            os << std::endl;
            if (flags & HALTED)    os << tab("") << "HALTED" << std::endl;
            if (flags & STOPPED)   os << tab("") << "STOPPED" << std::endl;
            if (flags & LOOPING)   os << tab("") << "LOOPING" << std::endl;
            if (flags & LOGGING)   os << tab("") << "LOGGING" << std::endl;
            if (flags & CHECK_IRQ) os << tab("") << "CHECK_IRQ" << std::endl;
            if (flags & TRACE_EXC) os << tab("") << "TRACE_EXC" << std::endl;
            if (flags & TRACING)   os << tab("") << "TRACING" << std::endl;
            if (flags & CHECK_BP)  os << tab("") << "CHECK_BP" << std::endl;
            if (flags & CHECK_WP)  os << tab("") << "CHECK_WP" << std::endl;
            if (flags & CHECK_CP)  os << tab("") << "CHECK_CP" << std::endl;
            os << std::endl;
        }

        os << tab("Read buffer");
        os << hex(readBuffer) << std::endl;
        os << tab("Write buffer");
        os << hex(readBuffer) << std::endl;
    }
    
    if (category == Category::Breakpoints) {

        if (debugger.breakpoints.elements()) {
            print("Breakpoint", breakpoints);
        } else {
            os << "No breakpoints set" << std::endl;
        }
    }

    if (category == Category::Watchpoints) {

        if (debugger.watchpoints.elements()) {
            print("Watchpoint", watchpoints);
        } else {
            os << "No watchpoints set" << std::endl;
        }
    }
    
    if (category == Category::Catchpoints) {

        if (debugger.catchpoints.elements()) {

            for (int i = 0; i < debugger.catchpoints.elements(); i++) {

                auto wp = debugger.catchpoints.guardNr(i);
                auto nr = "Catchpoint " + std::to_string(i);

                os << tab(nr);
                os << "Vector " << dec(wp->addr);
                os << " (" << cpu.debugger.vectorName(u8(wp->addr)) << ")";
                if (!wp->enabled) os << " (Disabled)";
                else if (wp->ignore) os << " (Disabled for " << wp->ignore << " hits)";
                os << std::endl;
            }

        } else {

            os << "No catchpoints set" << std::endl;
        }
    }

    if (category == Category::SwTraps) {

        if (!debugger.swTraps.traps.empty()) {

            for (auto &trap : debugger.swTraps.traps) {

                os << tab("0x" + hexstr <4> (trap.first));
                os << "Replaced by 0x" << hexstr <4> (trap.second.instruction);
                os << std::endl;
            }

        } else {

            os << "No software traps set" << std::endl;
        }
    }
}

void
CPU::_trackOn()
{
    logmsg(LOG_RUN, "Enabling debug mode\n");
    debugger.enableLogging();
}

void
CPU::_trackOff()
{
    logmsg(LOG_RUN, "Disabling debug mode\n");
    debugger.disableLogging();
}

void
CPU::_didLoad()
{
    /* Because we don't save breakpoints and watchpoints in a snapshot, the
     * CPU flags for checking breakpoints and watchpoints can be in a corrupt
     * state after loading. These flags need to be updated according to the
     * current breakpoint and watchpoint list.
     */
    debugger.breakpoints.setNeedsCheck(debugger.breakpoints.elements() != 0);
    debugger.watchpoints.setNeedsCheck(debugger.watchpoints.elements() != 0);
    
    // Restore the correct logging state
    emulator.isTracking() ? debugger.enableLogging() : debugger.disableLogging();
}

void
CPU::resyncOverclockedCpu()
{
    if (debt) {

        clock += 2;
        agnus.execute();
        debt = 0;
    }
}

void
CPU::eofHandler()
{
    if CONSTEXPR (TRACE_FRAME != -1) {

        if (agnus.pos.frame == TRACE_FRAME) {

            emulator.trackOn(TRACE_SOURCE);
            
        } else if (agnus.pos.frame == TRACE_FRAME + 1) {
            
            emulator.trackOff(TRACE_SOURCE);
        }
        
#ifndef NDEBUG
        if (agnus.pos.frame == TRACE_FRAME) {

            LOG_INT    = LOG_TRACE;
            LOG_INTREG = LOG_TRACE;
            LOG_BPLREG = LOG_TRACE;
            
        } else if (agnus.pos.frame == TRACE_FRAME + 1) {
            
            LOG_INT    = LOG_OFF;
            LOG_INTREG = LOG_OFF;
            LOG_BPLREG = LOG_OFF;
        }
#endif

    }
}

string
CPU::disass(const string &fmt, u32 addr, isize *len) const
{
    try {

        int bytes = 0;
        auto result = disassemble(fmt, addr, &bytes);
        if (len) *len = bytes;
        return result;

    } catch (const std::runtime_error &e) {

        throw CoreError(CoreError::OPT_INV_ARG, e.what());
    }
}

string
CPU::disassRecorded(const string &fmt, isize nr, isize *len) const
{
    try {

        int bytes = 0;
        auto result = debugger.disassembleRecorded(fmt, nr, &bytes);
        if (len) *len = bytes;
        return result;

    } catch (const std::runtime_error &e) {

        throw CoreError(CoreError::OPT_INV_ARG, e.what());
    }
}

template <class F> auto
CPU::withNumbers(DasmNumbers numbers, F &&func)
{
    // Restores the old styles, even if the disassembler throws an exception
    struct Restore {

        CPU &cpu;
        moira::DasmStyle instr, data;
        ~Restore() { cpu.setDasmStyle(instr); cpu.setDataStyle(data); }

    } restore { *this, getDasmStyle(), getDataStyle() };

    // Set the format of the instruction
    auto instr = restore.instr;
    instr.numberFormat = numberFormat(numbers);
    setDasmStyle(instr);

    // Set the format of the address and the instruction words (no prefix)
    auto data = restore.data;
    data.numberFormat.radix = instr.numberFormat.radix;
    setDataStyle(data);

    return func();
}

string
CPU::disass(DasmNumbers numbers, const string &fmt, u32 addr, isize *len)
{
    return withNumbers(numbers, [&] { return disass(fmt, addr, len); });
}

string
CPU::disassRecorded(DasmNumbers numbers, const string &fmt, isize nr, isize *len)
{
    return withNumbers(numbers, [&] { return disassRecorded(fmt, nr, len); });
}

void
CPU::dumpLogBuffer(std::ostream &os, isize count) const
{
    isize num = debugger.loggedInstructions();

    for (isize i = num - count; i < num ; i++) {

        if (i >= 0) os << "   " << disassRecorded("%p  %f  %i", i) << std::endl;
    }
}

void
CPU::dumpLogBuffer(std::ostream &os) const
{
    dumpLogBuffer(os, debugger.loggedInstructions());
}

void
CPU::disassembleRange(std::ostream &os, u32 addr, isize count) const
{
    disassembleRange(os, std::pair<u32, u32>(addr, UINT32_MAX), count);
}

void
CPU::disassembleRange(std::ostream &os, std::pair<u32, u32> range, isize max) const
{
    u32 addr = range.first;
    isize numBytes = 0;
    auto pc = cpu.getPC0();

    for (isize i = 0; i < max && addr <= range.second; i++, addr += u32(numBytes)) {

        auto line = disass("%p  %15b   %i", addr, &numBytes);

        os << (addr == pc ? "->" : "  ");

        if (debugger.breakpoints.isDisabledAt(addr)) {
            os << "b";
        } else if (debugger.breakpoints.isSetAt(addr)) {
            os << "B";
        } else {
            os << " ";
        }

        os << line << std::endl;
    }
}

void
CPU::jump(u32 addr)
{
    debugger.jump(addr);
}

}
