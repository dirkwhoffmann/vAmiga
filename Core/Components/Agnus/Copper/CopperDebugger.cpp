// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "CopperDebugger.h"
#include "Emulator.h"
#include "Copper.h"
#include "utl/io.h"
#include "utl/support.h"

namespace vamiga {

CopperBreakpoints::CopperBreakpoints(Copper& ref) : GuardList(ref.amiga, GuardType::COPPER_BREAKPOINT), copper(ref)
{

}

void
CopperBreakpoints::setNeedsCheck(bool value)
{
    copper.checkForBreakpoints = value;
}

CopperWatchpoints::CopperWatchpoints(Copper& ref) : GuardList(ref.amiga, GuardType::COPPER_WATCHPOINT), copper(ref)
{

}

void
CopperWatchpoints::setNeedsCheck(bool value)
{
    copper.checkForWatchpoints = value;
}

void
CopperDebugger::_didReset(bool hard)
{
    cache.clear();
    current1 = nullptr;
    current2 = nullptr;
}

void
CopperDebugger::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    auto print = [&](const string &name, const GuardList &guards) {

        for (int i = 0; i < guards.elements(); i++) {

            auto bp = *guards.guardNr(i);
            auto nr = name + std::to_string(i);

            os << tab(nr);
            os << hex(bp.addr);

            if (!bp.enabled) os << " (Disabled)";
            else if (bp.ignore) os << " (Disabled for " << dec(bp.ignore) << " hits)";
            os << std::endl;
        }
    };

    if (!emulator.isTracking()) {

        os << "No recorded data. Debug mode is off." << std::endl;
        return;
    }
    
    if (category == Category::List1 && current1) {

        isize count = (current1->end - current1->start) / 4;
        for (isize i = 0; i < count && i < 100; i++) {
            os << string(disassemble(1, i, true)) << std::endl;
        }
    }
    
    if (category == Category::List2 && current2) {

        isize count = (current2->end - current2->start) / 4;
        for (isize i = 0; i < count && i < 100; i++) {
            os << string(disassemble(2, i, true)) << std::endl;
        }
    }
    
    if (category == Category::Breakpoints) {

        if (breakpoints.elements()) {
            print("Breakpoint", breakpoints);
        } else {
            os << "No breakpoints set" << std::endl;
        }
    }

    if (category == Category::Watchpoints) {

        if (watchpoints.elements()) {
            print("Watchpoint", watchpoints);
        } else {
            os << "No watchpoints set" << std::endl;
        }
    }
}

u32
CopperDebugger::startOfCopperList(isize nr) const
{
    assert(nr == 1 || nr == 2);

    {   SYNCHRONIZED
        
        u32 result = 0;
        
        if (nr == 1 && current1) result = current1->start;
        if (nr == 2 && current2) result = current2->start;
        
        return result;
    }
}

u32
CopperDebugger::endOfCopperList(isize nr) const
{
    assert(nr == 1 || nr == 2);

    {   SYNCHRONIZED
        
        u32 result = 0;
        
        if (nr == 1 && current1) result = current1->end;
        if (nr == 2 && current2) result = current2->end;
        
        return result;
    }
}

void
CopperDebugger::advanced()
{
    {   SYNCHRONIZED
        
        auto addr = copper.coppc;
        auto nr = copper.copList;
        assert(nr == 1 || nr == 2);
        
        // Adjust the end address if the Copper went beyond
        if (nr == 1 && current1 && current1->end < addr) {
            current1->end = addr;
        }
        if (nr == 2 && current2 && current2->end < addr) {
            current2->end = addr;
        }
    }
}

void
CopperDebugger::jumped()
{
    {   SYNCHRONIZED
        
        auto addr = copper.coppc;
        auto nr = copper.copList;
        assert(nr == 1 || nr == 2);
        
        // Lookup Copper list in cache
        auto list = cache.find(addr);
        
        // Create a new list if it was not found
        if (list == cache.end()) {
            cache.insert(std::make_pair(addr, CopperList { addr, addr }));
            list = cache.find(addr);
        }
        
        // Switch to the new list
        if (nr == 1) {
            current1 = &list->second;
        } else {
            current2 = &list->second;
        }
    }
}

void
CopperDebugger::disassemble(std::ostream &os, isize list, bool symbolic, isize maxLines) const
{
    assert(list == 1 || list == 2);
    
    auto prog = list == 1 ? current1 : current2;
    if (!prog) {
        os << "No recorded data. Debug mode is off." << std::endl;
        return;
    }
    auto cnt  = isize(prog->end - prog->start) / 4;
    auto addr = u32(list == 1 ? copper.cop1lc : copper.cop2lc);
    
    for (isize i = 0; i < cnt && i < maxLines; i++, addr += 4) {
        
        auto word1 = mem.spypeek16 <Accessor::AGNUS> (addr);
        auto word2 = mem.spypeek16 <Accessor::AGNUS> (addr + 2);
        
        os << std::uppercase << std::hex << std::setfill('0');
        os << "$" << std::setw(4) << addr;
        os << ": $" << std::setw(4) << word1;
        os << " $" << std::setw(4) << word2;
        
        if (symbolic) os << "    " << string(disassemble(list, i, true));
        os << std::endl;
    }
}

string
CopperDebugger::disassemble(isize list, isize offset, bool symbolic, DasmNumbers numbers) const
{
    assert(list == 1 || list == 2);
    
    u32 addr = (u32)((list == 1 ? copper.cop1lc : copper.cop2lc) + 4 * offset);
    return disassemble(addr, symbolic, numbers);
}

string
CopperDebugger::disassemble(u32 addr, bool symbolic, DasmNumbers numbers) const
{
    const bool hex = numbers == DasmNumbers::HEX;

    if (symbolic) {
        
        // Prints a number, e.g., "$0C40" or "3136"
        auto num = [&](u16 value, int digits) {
            
            char str[16];
            if (hex) {
                snprintf(str, sizeof(str), "$%0*X", digits, value);
            } else {
                snprintf(str, sizeof(str), "%d", value);
            }
            return string(str);
        };

        // Prints a beam position or a mask, e.g., "($2A,$04)" or "(42,4)"
        auto pair = [&](u16 v, u16 h) { return "(" + num(v, 2) + "," + num(h, 2) + ")"; };
        
        if (copper.isMoveCmd(addr)) {
            
            auto target = string(MemoryDebugger::regName(copper.getRA(addr)));
            return "MOVE " + num(copper.getDW(addr), 4) + ", " + target;
        }
        
        string result = copper.isWaitCmd(addr) ? "WAIT" : "SKIP";
        if (!copper.getBFD(addr)) result += "b";
        
        result += " " + pair(copper.getVP(addr), copper.getHP(addr));
        
        auto vm = copper.getVM(addr);
        auto hm = copper.getHM(addr);
        if (vm != 0xFF || hm != 0xFF) result += ", " + pair(vm, hm);
        
        return result;
        
    } else {
        
        auto word1 = mem.spypeek16 <Accessor::AGNUS> (addr);
        auto word2 = mem.spypeek16 <Accessor::AGNUS> (addr + 2);
        
        auto num = [&](u16 value) { return hex ? utl::hexstr <4> (value) : std::to_string(value); };
        
        return "dc.w " + num(word1) + "," + num(word2);
    }
}

}
