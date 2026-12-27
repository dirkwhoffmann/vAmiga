// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "CPUTypes.h"
#include "SubComponent.h"
#include "CmdQueue.h"
#include "GuardList.h"
#include "Moira.h"
#include "MediaError.h"
#include "utl/storage.h"
#include "utl/wrappers.h"

namespace vamiga {

class CPU : public moira::Moira
{
    friend class Moira;

    Descriptions descriptions = {{

        .type           = Class::CPU,
        .name           = "CPU",
        .description    = "Central Processing Unit",
        .shell          = "cpu"
    }};

    Options options = {

        // CPU
        Opt::CPU_REVISION,
        Opt::CPU_COPROCESSOR,
        Opt::CPU_DASM_REVISION,
        Opt::CPU_DASM_SYNTAX,
        Opt::CPU_DASM_NUMBERS,
        Opt::CPU_OVERCLOCKING,
        Opt::CPU_RESET_VAL,
        Opt::CPU_START_DELAY,        
    };

    // The current configuration
    CPUConfig config = {};

    // The frame tracer's locking bit to turn instruction logging on and off
    static constexpr isize TRACE_SOURCE = 6;

public:

    // The current state
    utl::Backed<CPUInfo> info;

    // Breakpoints, Watchpoints, Catchpoints
    GuardList breakpoints = GuardList(amiga, debugger.breakpoints, GuardType::BREAKPOINT);
    GuardList watchpoints = GuardList(amiga, debugger.watchpoints, GuardType::WATCHPOINT);
    GuardList catchpoints = GuardList(amiga, debugger.catchpoints, GuardType::CATCHPOINT);

    // Sub-cycle counter (overclocking)
    i64 debt;

    // Number of cycles that should be executed at normal speed (overclocking)
    i64 slowCycles;


    //
    // Initializing
    //

public:

    CPU(Amiga& ref);

    CPU& operator= (const CPU& other) {

        CLONE(debt)
        CLONE(slowCycles)
        CLONE(config)

        // Configuration and state of the Moira core
        copyState(other);

        return *this;
    }

    
    //
    // Methods from Serializable
    //
    
private:

    template <class T>
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        // Items from CPU class
        worker

        << debt
        << slowCycles;

        // Restore the power-up state of the Moira core. This has to happen here and
        // not in _didReset(), because other components (e.g., Paula) expect a clean
        // CPU state (e.g., IPL == 0) in their own _didReset() functions.
        if (isResetter(worker)) { Moira::clearState(); return; }

        worker

        // Persistent items
        << config.revision
        << config.copro
        << config.dasmRevision
        << config.overclocking
        << config.regResetVal
        << config.startDelay;

        // Configuration and state of the Moira core
        try {

            Moira::serialize(worker);

        } catch (const moira::SnapshotError &) {

            throw MediaError(MediaError::SNAP_CORRUPTED);
        }

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

private:

    void _dump(Category category, std::ostream &os) const override;


    void _didLoad() override;
    void _trackOn() override;
    void _trackOff() override;

public:

    void _didReset(bool hard) override;

    
    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }
    


    //
    // Analyzing
    //

public:

    CPUInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:
    
    const CPUConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Working with the clock
    //

public:

    // Returns the clock in CPU cycles
    CPUCycle getCpuClock() const { return getClock(); }

    // Returns the clock in master cycles
    Cycle getMasterClock() const { return CPU_CYCLES(getClock()); }

    // Delays the CPU by a certain amout of master cycles
    void addWaitStates(Cycle cycles) { clock += AS_CPU_CYCLES(cycles); }
    
    // Resynchronizes an overclocked CPU with the Agnus clock
    void resyncOverclockedCpu();


    //
    // Frame boundaries
    //

public:

    // Called by Agnus at the end of each frame
    void eofHandler();


    //
    // Running the disassembler
    //
    
    /* Disassembles an instruction according to a format string. The
     * following directives are supported:
     *
     *   %p  Instruction address
     *   %b  Instruction words
     *   %i  Instruction
     *   %f  Status register flags
     *   %Nd Data register DN (N = 0 ... 7)
     *   %Na Address register AN (N = 0 ... 7)
     *
     * A number in front of %p, %b, %i, or %f pads the output with spaces to
     * the given width. The register directives print the registers of the
     * CPU state the instruction has been recorded in (or the current CPU state
     * if the instruction is not taken from the log buffer). Throws CoreError
     * (OPT_INV_ARG) if the format string is invalid. If 'len' is given, it
     * receives the length of the instruction in bytes.
     */
    string disass(const string &fmt, u32 addr, isize *len = nullptr) const;
    string disassRecorded(const string &fmt, isize nr, isize *len = nullptr) const;

    /* Variants that print the numbers in the given format, regardless of
     * CPU_DASM_NUMBERS. They switch the format temporarily, so the emulator
     * must be suspended if the caller isn't the emulator thread.
     */
    string disass(DasmNumbers numbers, const string &fmt, u32 addr, isize *len = nullptr);
    string disassRecorded(DasmNumbers numbers, const string &fmt, isize nr, isize *len = nullptr);

private:

    // Runs a function while the disassembler uses the given number format
    template <class F> auto withNumbers(DasmNumbers numbers, F &&func);

public:


    // Dumps a portion of the log buffer
    void dumpLogBuffer(std::ostream &os, isize count) const;
    void dumpLogBuffer(std::ostream &os) const;

    // Disassembles a memory range
    void disassembleRange(std::ostream &os, u32 addr, isize count) const;
    void disassembleRange(std::ostream &os, std::pair<u32, u32> range, isize max = 255) const;


    //
    // Changing state
    //
    
    // Continues program execution at the specified address
    void jump(u32 addr);
    
    
    //
    // Instruction delegates
    //

    void willExecute(const char *func, moira::Instr I, moira::Mode M, moira::Size S, u16 opcode);
    void didExecute(const char *func, moira::Instr I, moira::Mode M, moira::Size S, u16 opcode);
    void willExecute(moira::M68kException exc, u16 vector);
    void didExecute(moira::M68kException exc, u16 vector);

};

}
