// -----------------------------------------------------------------------------
// This file is part of Moira - A Motorola 68k emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

// Template implementations of the serialization API (included by Moira.h)

namespace MOIRA_NAMESPACE {

template <class A> void
Moira::serialize(A &ar)
{
    //
    // Version
    //

    i32 version[4] = { Version::major, Version::minor, Version::patch, Version::beta };
    for (auto &v : version) ar << v;

    if (version[0] != Version::major || version[1] != Version::minor ||
        version[2] != Version::patch || version[3] != Version::beta) {

        auto str = [](i32 major, i32 minor, i32 patch, i32 beta) {
            auto result = std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
            return beta ? result + "b" + std::to_string(beta) : result;
        };
        throw SnapshotError("Snapshot was created with Moira " +
                            str(version[0], version[1], version[2], version[3]) +
                            ", expected " +
                            str(Version::major, Version::minor, Version::patch, Version::beta));
    }


    //
    // Configuration
    //

    auto cpu = u8(cpuModel), dasm = u8(dasmModel), cp = u8(cpModel);
    ar << cpu << dasm << cp;

    if (cpu > u8(CPUModel::M68040) || dasm > u8(CPUModel::M68040) || cp > u8(CPModel::M68882)) {
        throw SnapshotError("Snapshot contains an invalid CPU configuration");
    }

    // Switching models resets parts of the state. Hence, apply the configuration
    // before the state is restored. The calls do nothing if nothing has changed.
    setModel(CPUModel(cpu), CPUModel(dasm));
    setCPModel(CPModel(cp));


    //
    // State
    //

    ar << clock;
    serialize(ar, reg);
    ar << queue.edb << queue.irc << queue.ird;
    ar << budget.penalty << budget.accumulated << budget.stalled;
    ar << ipl << nmiTaken << fcl << fcSource << loopModeDelay << readBuffer << writeBuffer;

    // The debugger flags keep their current values
    auto debug = flags & debuggerFlags;
    auto state = flags & ~debuggerFlags;
    ar << state;
    flags = state | debug;

    // Restart information of a faulted instruction (68020+)
    ar << restart.valid;
    serialize(ar, restart.pre);
    serialize(ar, restart.fault);
    ar << restart.preSr << restart.pc << restart.frameSp << restart.frameSr
       << restart.framePC << restart.entrySsp << restart.entryUsp;

    // Faulted data cycle (68030)
    ar << dataCycle.stacked << dataCycle.completed << dataCycle.frameSp << dataCycle.pc
       << dataCycle.addr << dataCycle.ssw << dataCycle.data;

    // Subcomponents
    iCache.serialize(ar);
    dCache.serialize(ar);
    mmu.serialize(ar);
    fpu.serialize(ar);


    //
    // Derived data
    //

    iCache.refresh();
    dCache.refresh();
}

template <class A> void
Moira::serialize(A &ar, Registers &r)
{
    ar << r.pc << r.pc0 << r.prev_pc0;
    serialize(ar, r.sr);
    for (auto &v : r.r) ar << v;
    ar << r.usp << r.isp << r.msp << r.ipl << r.vbr << r.sfc << r.dfc << r.cacr << r.caar;
}

template <class A> void
Moira::serialize(A &ar, StatusRegister &sr)
{
    ar << sr.t1 << sr.t0 << sr.s << sr.m << sr.x << sr.n << sr.z << sr.v << sr.c << sr.ipl;
}

}
