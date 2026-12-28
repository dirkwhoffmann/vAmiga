// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Sequencer.h"
#include "Agnus.h"
#include <climits>

namespace vamiga {

void
Sequencer::initBplEvents()
{
    for (isize i = 0; i < HPOS_CNT; i++) bplEvent[i] = EVENT_NONE;
    for (isize i = 0; i < HPOS_CNT; i++) nextBplEvent[i] = HPOS_MAX;
}

void
Sequencer::initSigRecorder()
{
    sigRecorder.clear();

    sigRecorder.insert(0x18, SIG_SHW);
    sigRecorder.insert(ddfstrt, SIG_BPHSTART);
    sigRecorder.insert(ddfstop, SIG_BPHSTOP);
    sigRecorder.insert(0xD8, SIG_RHW);
    sigRecorder.insert(NTSC::HPOS_CNT, SIG_DONE);

    sigRecorder.modified = false;
}

void
Sequencer::computeBplEventTable(const SigRecorder &sr)
{
    // AGA takes the ECS path
    agnus.isOCS() ? computeBplEventTable<false>(sr) : computeBplEventTable<true>(sr);
}

template <bool ecs> void
Sequencer::computeBplEventTable(const SigRecorder &sr)
{
    logmsg(LOG_SEQ, "computeBplEvents\n");

    auto state = ddfInitial;

    // Update the DMA and BMCTL bits
    state.bmapen = agnus.bpldma(agnus.dmaconInitial);
    state.bplcon0 = agnus.bplcon0Initial;
    computeFetchUnit(state.bplcon0, agnus.fmode);
    
    // Evaluate the current state of the vertical DIW flipflop
    if (!state.bpv) { state.bprun = false; state.cnt = 0; }
    
    // Fill the event table
    if (sr.modified || (state.bpv && state.bmapen) || SEQ_ON_STEROIDS) {
        computeBplEventsSlow <ecs> (sr, state);
    } else {
        computeBplEventsFast <ecs> (sr, state);
    }
    
    // Update the jump table
    updateBplJumpTable();

    // Rectify the scheduled event
    agnus.scheduleBplEventForCycle(agnus.pos.h);
    
    // Write back the new ddf state
    ddf = state;

    // Check if we need to recompute all events in the next scanline
    if (state != ddfInitial) {

        logmsg(LOG_SEQ, "Recompute table in next line\n");
        hsyncActions |= UPDATE_BPL_TABLE;
    }
}

template <bool ecs> void
Sequencer::computeBplEventsFast(const SigRecorder &sr, DDFState &state)
{
    // This path can be taken only if bitplane DMA if off in the entire line
    assert(!sr.modified);
    assert(!state.bpv || !state.bmapen);

    logmsg(LOG_SEQ, "Fast path (no bitplane DMA in this line)\n");

    // Erase all events
    for (isize i = 0; i < HPOS_CNT; i++) bplEvent[i] = EVENT_NONE;
    bprunUp = LONG_MAX;

    // Add drawing flags
    auto odd = agnus.scrollOdd;
    auto even = agnus.scrollEven;
    switch (agnus.resolution(state.bplcon0)) {

        case Resolution::LORES:

            odd &= 0b111;
            even &= 0b111;

            if (odd == even) {
                for (isize i = odd; i < HPOS_CNT; i += 8) bplEvent[i] = (EventID)3;
            } else {
                for (isize i = odd; i < HPOS_CNT; i += 8) bplEvent[i] = (EventID)1;
                for (isize i = even; i < HPOS_CNT; i += 8) bplEvent[i] = (EventID)2;
            }
            break;

        case Resolution::HIRES:

            odd &= 0b11;
            even &= 0b11;

            if (odd == even) {
                for (isize i = odd; i < HPOS_CNT; i += 4) bplEvent[i] = (EventID)3;
            } else {
                for (isize i = odd; i < HPOS_CNT; i += 4) bplEvent[i] = (EventID)1;
                for (isize i = even; i < HPOS_CNT; i += 4) bplEvent[i] = (EventID)2;
            }
            break;

        case Resolution::SHRES:

            odd &= 0b11;
            even &= 0b11;

            if (odd == even) {
                for (isize i = odd; i < HPOS_CNT; i += 2) bplEvent[i] = (EventID)3;
            } else {
                for (isize i = odd; i < HPOS_CNT; i += 2) bplEvent[i] = (EventID)1;
                for (isize i = even; i < HPOS_CNT; i += 2) bplEvent[i] = (EventID)2;
            }
            break;

        default:
            fatalError;
    }

    // Emulate all signal events
    for (isize i = 0;; i++) {
        
        auto signal = sigRecorder.elements[i];
        processSignal <ecs> (signal, state);
        
        if (signal & SIG_DONE) break;
    }
}

template <bool ecs> void
Sequencer::computeBplEventsSlow(const SigRecorder &sr, DDFState &state)
{
    logmsg(LOG_SEQ, "Slow path\n");

    bprunUp = LONG_MAX;

    // Iterate over all recorder signals
    for (isize i = 0, cycle = 0;; i++) {
        
        assert(i < sigRecorder.count());

        auto signal = sigRecorder.elements[i];
        isize trigger = (isize)sigRecorder.keys[i];
        
        assert(trigger <= HPOS_CNT);
        
        // Emulate the display logic up to the next signal change
        computeBplEvents <ecs> (cycle, trigger, state);
        
        // Emulate the signal change
        processSignal <ecs> (signal, state);

        // Exit if the DONE signal has been processed
        if (signal & SIG_DONE) break;

        cycle = trigger;
    }
}

template <bool ecs> void
Sequencer::computeBplEvents(isize strt, isize stop, DDFState &state)
{
    isize mask;

    switch (agnus.resolution(state.bplcon0)) {

        case Resolution::LORES: mask = 0b111; break;
        case Resolution::HIRES: mask = 0b011; break;
        case Resolution::SHRES: mask = 0b001; break;

        default:
            fatalError;
    }

    for (isize j = strt; j < stop; j++) {

        assert(j >= 0 && j <= HPOS_MAX);

        EventID id;

        auto counter = state.cnt << 1 | (j & 1);

        if (counter == 0) {

            if (state.lastFu) {

                // logmsg(1, "%d: STOP\n", j);
                state.bprun = false;
                state.lastFu = false;
                state.bphstop = false;
                if constexpr (!ecs) state.shw = false;
            }

            if (state.stopreq) {

                // logmsg(1, "%d: LASTFU\n", j);
                state.stopreq = false;
                state.lastFu = true;
            }
        }

        if (state.bprun) {

            id = fetch[state.lastFu ? 1 : 0][counter];
            if (IS_ODD(j)) state.cnt = (state.cnt + 1) & cntMask();

        } else {

            id = EVENT_NONE;
            state.cnt = 0;
        }

        // Superimpose drawing flags
        // isize jj = j >= 1 ? j : PAL::HPOS_CNT + j;
        isize jj = j;
        
        if ((jj & mask) == (agnus.scrollOdd & mask))  id = (EventID)(id | 1);
        if ((jj & mask) == (agnus.scrollEven & mask)) id = (EventID)(id | 2);

        bplEvent[j] = id;

        // Remember the first cycle where BPRUN went up
        if (state.bprun) bprunUp = std::min(bprunUp, j);
    }
}

template <> void
Sequencer::processSignal <false> (u32 signal, DDFState &state)
{
    //
    // OCS logic
    //

    if (signal & SIG_CON) {
        
        state.bplcon0 = HI_WORD(signal);
        computeFetchUnit(state.bplcon0, agnus.fmode);
    }
    switch (signal & (SIG_BMAPEN_CLR | SIG_BMAPEN_SET)) {
            
        case SIG_BMAPEN_CLR:

            state.bmapen = false;
            state.bprun = false;
            state.cnt = 0;
            break;
            
        case SIG_BMAPEN_SET:

            state.bmapen = true;
            break;
    }
    switch (signal & (SIG_VFLOP_SET | SIG_VFLOP_CLR)) {
            
        case SIG_VFLOP_SET:

            state.bpv = true;
            break;
            
        case SIG_VFLOP_CLR:

            state.bpv = false;
            state.bprun = false;
            state.cnt = 0;
            break;
    }
    switch (signal & (SIG_SHW | SIG_RHW)) {
            
        case SIG_SHW:
            
            state.shw = true;
            break;
            
        case SIG_RHW:

            state.rhw |= state.bprun;
            state.stopreq |= state.bprun;
            break;
    }
    switch (signal & (SIG_BPHSTART | SIG_BPHSTOP)) {
            
        case SIG_BPHSTART | SIG_BPHSTOP:
            
            if (state.bprun) {
                
                state.bphstart &= !state.bprun;
                state.bphstop |= state.bprun;
                state.stopreq |= state.bprun;

            } else {
                
                state.bphstart = state.bphstart || state.shw;
                state.bprun = (state.bprun || state.shw) && state.bpv && state.bmapen;
            }
            break;

        case SIG_BPHSTART:

            state.bphstart |= state.shw && state.bmapen;
            state.bprun = (state.bprun || state.shw) && state.bpv && state.bmapen;
            break;
            
        case SIG_BPHSTOP:

            state.bphstart &= !state.bprun;
            state.bphstop |= state.bprun;
            state.stopreq |= state.bprun;
            break;
    }
    if (signal & SIG_DONE) {
        
        state.rhw = false;
        state.stopreq = false;
    }
}

template <> void
Sequencer::processSignal <true> (u32 signal, DDFState &state)
{
    //
    // ECS logic
    //
    
    if (signal & SIG_CON) {
        
        state.bplcon0 = HI_WORD(signal);
        computeFetchUnit(state.bplcon0, agnus.fmode);
    }
    switch (signal & (SIG_VFLOP_SET | SIG_VFLOP_CLR)) {
            
        case SIG_VFLOP_SET:

            state.bpv = true;
            break;
            
        case SIG_VFLOP_CLR:

            state.bpv = false;
            state.bprun = false;
            state.cnt = 0;
            break;
    }
    switch (signal & (SIG_SHW | SIG_RHW)) {
            
        case SIG_SHW:
            
            state.shw = true;
            state.bprun |= state.bphstart && !(signal & SIG_BPHSTOP);
            break;
            
        case SIG_RHW:

            state.rhw = true;
            state.stopreq |= state.bprun;
            break;
    }
    switch (signal & (SIG_BPHSTART | SIG_BPHSTOP | SIG_SHW | SIG_RHW)) {
            
        case SIG_BPHSTART | SIG_BPHSTOP | SIG_SHW:
            
            state.bphstart = true;
            state.bprun = (state.bprun || state.shw) && state.bpv && state.bmapen;
            break;
            
        case SIG_BPHSTART | SIG_BPHSTOP | SIG_RHW:
            
            state.bphstop |= state.bprun;
            state.stopreq |= state.bprun;
            state.bphstart = true;
            break;
            
        case SIG_BPHSTART | SIG_BPHSTOP:
            
            state.bphstop |= state.bprun;
            state.stopreq |= state.bprun;
            // state.bphstart = true;
            state.bphstart = state.bpv; // Likely fix for test case arosddf2 and arosddf4
            state.bprun = (state.bprun || state.shw) && state.bpv && state.bmapen;
            break;

        case SIG_BPHSTART:
        case SIG_BPHSTART | SIG_SHW:
        case SIG_BPHSTART | SIG_RHW:

            state.bphstart = true;
            state.bprun = (state.bprun || state.shw) && state.bpv && state.bmapen;
            break;
            
        case SIG_BPHSTOP:
        case SIG_BPHSTOP | SIG_SHW:
        case SIG_BPHSTOP | SIG_RHW:

            state.bphstart = false;
            state.bphstop |= state.bprun;
            state.stopreq |= state.bprun;
            break;
    }
    switch (signal & (SIG_BMAPEN_CLR | SIG_BMAPEN_SET)) {

        case SIG_BMAPEN_CLR:

            state.bmapen = false;
            state.bprun = false;
            state.cnt = 0;
            break;

        case SIG_BMAPEN_SET:

            state.bmapen = true;
            state.bprun = (state.bprun || state.shw) && state.bpv && state.bphstart;
            break;
    }
    if (signal & SIG_DONE) {
        
        state.rhw = false;
        state.shw = false;
        state.bphstop = false;
        
        // AGA hard stop
        if (fetchUnitSize > 1) {
            
            state.bprun = false;
            state.lastFu = false;
            state.stopreq = false;
            state.cnt = 0;
        }
    }
}

void
Sequencer::updateBplJumpTable(i16 end)
{
    assert(end <= HPOS_MAX);
    assert(nextBplEvent[HPOS_MAX] == HPOS_MAX);

    u8 next = nextBplEvent[end];
    
    for (isize i = end; i >= 0; i--) {
        
        nextBplEvent[i] = next;
        if (bplEvent[i]) next = (i8)i;
    }
}

void
Sequencer::computeFetchUnit(u16 bplcon0, u16 fmode)
{
    memset(fetch, 0, sizeof(fetch));
    
    if (agnus.isAGA()) {
        
        u16 bpu = (bplcon0 & 0x7000) >> 12 | (bplcon0 & 0x0010) >> 1;
        u16 fm = agnus.fmode & 0b11;
                
        switch (agnus.resolution(bplcon0)) {
                
            case Resolution::LORES:
                
                fetchUnitSize = (fm == 0b11) ? 4 : (fm == 0b00) ? 1 : 2;

                switch (bpu) {
                        
                    case 1: computeLoresFetchUnit <1> (fm); break;
                    case 2: computeLoresFetchUnit <2> (fm); break;
                    case 3: computeLoresFetchUnit <3> (fm); break;
                    case 4: computeLoresFetchUnit <4> (fm); break;
                    case 5: computeLoresFetchUnit <5> (fm); break;
                    case 6: computeLoresFetchUnit <6> (fm); break;
                    case 7: computeLoresFetchUnit <7> (fm); break;
                    case 8: computeLoresFetchUnit <8> (fm); break;

                    default:
                        computeLoresFetchUnit <0> (fm); break;
                }
                break;
                
            case Resolution::HIRES:
                
                fetchUnitSize = (fm == 0b11) ? 2 : 1;

                if (fm == 0b00 && bpu > 4) bpu = 0;

                switch (bpu) {
                        
                    case 1: computeHiresFetchUnit <1> (fm); break;
                    case 2: computeHiresFetchUnit <2> (fm); break;
                    case 3: computeHiresFetchUnit <3> (fm); break;
                    case 4: computeHiresFetchUnit <4> (fm); break;
                    case 5: computeHiresFetchUnit <5> (fm); break;
                    case 6: computeHiresFetchUnit <6> (fm); break;
                    case 7: computeHiresFetchUnit <7> (fm); break;
                    case 8: computeHiresFetchUnit <8> (fm); break;
                        
                    default:
                        computeHiresFetchUnit <0> (fm); break;
                }
                break;
                
            case Resolution::SHRES:
                
                fetchUnitSize = 1;

                if (bpu > ((fm == 0b11) ? 8 : (fm == 0b00) ? 2 : 4)) bpu = 0;

                switch (bpu) {
                        
                    case 1: computeShresFetchUnit <1> (fm); break;
                    case 2: computeShresFetchUnit <2> (fm); break;
                    case 3: computeShresFetchUnit <3> (fm); break;
                    case 4: computeShresFetchUnit <4> (fm); break;
                    case 5: computeShresFetchUnit <5> (fm); break;
                    case 6: computeShresFetchUnit <6> (fm); break;
                    case 7: computeShresFetchUnit <7> (fm); break;
                    case 8: computeShresFetchUnit <8> (fm); break;
                        
                    default:
                        computeShresFetchUnit <0> (fm); break;
                }
                break;
        }
        
    } else {
        
        auto bpu = (bplcon0 & 0x7000) >> 12;
                
        switch (agnus.resolution(bplcon0)) {
                
            case Resolution::LORES:
                
                fetchUnitSize = 1;
                
                switch (bpu) {
                        
                    case 1: computeLoresFetchUnit <1> (); break;
                    case 2: computeLoresFetchUnit <2> (); break;
                    case 3: computeLoresFetchUnit <3> (); break;
                    case 4: computeLoresFetchUnit <4> (); break;
                    case 5: computeLoresFetchUnit <5> (); break;
                    case 6: computeLoresFetchUnit <6> (); break;
                    case 7: computeLoresFetchUnit <4> (); break;

                    default:
                        computeLoresFetchUnit <0> (); break;
                }
                break;
                
            case Resolution::HIRES:
                
                fetchUnitSize = 1;
                
                switch (bpu) {
                        
                    case 1: computeHiresFetchUnit <1> (); break;
                    case 2: computeHiresFetchUnit <2> (); break;
                    case 3: computeHiresFetchUnit <3> (); break;
                    case 4: computeHiresFetchUnit <4> (); break;
                        
                    default:
                        computeHiresFetchUnit <0> (); break;
                }
                break;
                
            case Resolution::SHRES:
                
                fetchUnitSize = 1;
                
                switch (bpu) {
                        
                    case 1: computeShresFetchUnit <1> (); break;
                    case 2: computeShresFetchUnit <2> (); break;
                        
                    default:
                        computeShresFetchUnit <0> (); break;
                }
                break;
        }
    }
}

template <u8 channels> void
Sequencer::computeLoresFetchUnit(u16 fmode)
{
    fetch[0][0] = channels < 8 ? EVENT_NONE : BPL_L8;
    fetch[0][1] = channels < 4 ? EVENT_NONE : BPL_L4;
    fetch[0][2] = channels < 6 ? EVENT_NONE : BPL_L6;
    fetch[0][3] = channels < 2 ? EVENT_NONE : BPL_L2;
    fetch[0][4] = channels < 7 ? EVENT_NONE : BPL_L7;
    fetch[0][5] = channels < 3 ? EVENT_NONE : BPL_L3;
    fetch[0][6] = channels < 5 ? EVENT_NONE : BPL_L5;
    fetch[0][7] = channels < 1 ? EVENT_NONE : BPL_L1;

    fetch[1][0] = channels < 8 ? EVENT_NONE : BPL_L8_MOD;
    fetch[1][1] = channels < 4 ? EVENT_NONE : BPL_L4_MOD;
    fetch[1][2] = channels < 6 ? EVENT_NONE : BPL_L6_MOD;
    fetch[1][3] = channels < 2 ? EVENT_NONE : BPL_L2_MOD;
    fetch[1][4] = channels < 7 ? EVENT_NONE : BPL_L7_MOD;
    fetch[1][5] = channels < 3 ? EVENT_NONE : BPL_L3_MOD;
    fetch[1][6] = channels < 5 ? EVENT_NONE : BPL_L5_MOD;
    fetch[1][7] = channels < 1 ? EVENT_NONE : BPL_L1_MOD;
}

template <u8 channels> void
Sequencer::computeHiresFetchUnit(u16 fmode)
{
    switch (fmode & 0b11) {
            
        case 0b00:
            
            fetch[0][0] = channels < 4 ? EVENT_NONE : BPL_H4;
            fetch[0][1] = channels < 2 ? EVENT_NONE : BPL_H2;
            fetch[0][2] = channels < 3 ? EVENT_NONE : BPL_H3;
            fetch[0][3] = channels < 1 ? EVENT_NONE : BPL_H1;
            fetch[0][4] = channels < 4 ? EVENT_NONE : BPL_H4;
            fetch[0][5] = channels < 2 ? EVENT_NONE : BPL_H2;
            fetch[0][6] = channels < 3 ? EVENT_NONE : BPL_H3;
            fetch[0][7] = channels < 1 ? EVENT_NONE : BPL_H1;
            
            fetch[1][0] = channels < 4 ? EVENT_NONE : BPL_H4;
            fetch[1][1] = channels < 2 ? EVENT_NONE : BPL_H2;
            fetch[1][2] = channels < 3 ? EVENT_NONE : BPL_H3;
            fetch[1][3] = channels < 1 ? EVENT_NONE : BPL_H1;
            fetch[1][4] = channels < 4 ? EVENT_NONE : BPL_H4_MOD;
            fetch[1][5] = channels < 2 ? EVENT_NONE : BPL_H2_MOD;
            fetch[1][6] = channels < 3 ? EVENT_NONE : BPL_H3_MOD;
            fetch[1][7] = channels < 1 ? EVENT_NONE : BPL_H1_MOD;
            break;
            
        default:
            
            fetch[0][0] = channels < 8 ? EVENT_NONE : BPL_H8;
            fetch[0][1] = channels < 4 ? EVENT_NONE : BPL_H4;
            fetch[0][2] = channels < 6 ? EVENT_NONE : BPL_H6;
            fetch[0][3] = channels < 2 ? EVENT_NONE : BPL_H2;
            fetch[0][4] = channels < 7 ? EVENT_NONE : BPL_H7;
            fetch[0][5] = channels < 3 ? EVENT_NONE : BPL_H3;
            fetch[0][6] = channels < 5 ? EVENT_NONE : BPL_H5;
            fetch[0][7] = channels < 1 ? EVENT_NONE : BPL_H1;
            
            fetch[1][0] = channels < 8 ? EVENT_NONE : BPL_H8_MOD;
            fetch[1][1] = channels < 4 ? EVENT_NONE : BPL_H4_MOD;
            fetch[1][2] = channels < 6 ? EVENT_NONE : BPL_H6_MOD;
            fetch[1][3] = channels < 2 ? EVENT_NONE : BPL_H2_MOD;
            fetch[1][4] = channels < 7 ? EVENT_NONE : BPL_H7_MOD;
            fetch[1][5] = channels < 3 ? EVENT_NONE : BPL_H3_MOD;
            fetch[1][6] = channels < 5 ? EVENT_NONE : BPL_H5_MOD;
            fetch[1][7] = channels < 1 ? EVENT_NONE : BPL_H1_MOD;
            break;
    }
}

template <u8 channels> void
Sequencer::computeShresFetchUnit(u16 fmode)
{
    switch (fmode & 0b11) {
            
        case 0b00:
            
            fetch[0][0] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][1] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[0][2] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][3] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[0][4] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][5] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[0][6] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][7] = channels < 1 ? EVENT_NONE : BPL_S1;
            
            fetch[1][0] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[1][1] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[1][2] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[1][3] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[1][4] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[1][5] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[1][6] = channels < 2 ? EVENT_NONE : BPL_S2_MOD;
            fetch[1][7] = channels < 1 ? EVENT_NONE : BPL_S1_MOD;
            break;
            
        case 0b01:
        case 0b10:

            fetch[0][0] = channels < 4 ? EVENT_NONE : BPL_S4;
            fetch[0][1] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][2] = channels < 3 ? EVENT_NONE : BPL_S3;
            fetch[0][3] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[0][4] = channels < 4 ? EVENT_NONE : BPL_S4;
            fetch[0][5] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][6] = channels < 3 ? EVENT_NONE : BPL_S3;
            fetch[0][7] = channels < 1 ? EVENT_NONE : BPL_S1;

            fetch[1][0] = channels < 4 ? EVENT_NONE : BPL_S4;
            fetch[1][1] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[1][2] = channels < 3 ? EVENT_NONE : BPL_S3;
            fetch[1][3] = channels < 1 ? EVENT_NONE : BPL_S1;
            fetch[1][4] = channels < 4 ? EVENT_NONE : BPL_S4_MOD;
            fetch[1][5] = channels < 2 ? EVENT_NONE : BPL_S2_MOD;
            fetch[1][6] = channels < 3 ? EVENT_NONE : BPL_S3_MOD;
            fetch[1][7] = channels < 1 ? EVENT_NONE : BPL_S1_MOD;
            break;
            
        case 0b11:

            fetch[0][0] = channels < 8 ? EVENT_NONE : BPL_S8;
            fetch[0][1] = channels < 4 ? EVENT_NONE : BPL_S4;
            fetch[0][2] = channels < 6 ? EVENT_NONE : BPL_S6;
            fetch[0][3] = channels < 2 ? EVENT_NONE : BPL_S2;
            fetch[0][4] = channels < 7 ? EVENT_NONE : BPL_S7;
            fetch[0][5] = channels < 3 ? EVENT_NONE : BPL_S3;
            fetch[0][6] = channels < 5 ? EVENT_NONE : BPL_S5;
            fetch[0][7] = channels < 1 ? EVENT_NONE : BPL_S1;

            fetch[1][0] = channels < 8 ? EVENT_NONE : BPL_S8_MOD;
            fetch[1][1] = channels < 4 ? EVENT_NONE : BPL_S4_MOD;
            fetch[1][2] = channels < 6 ? EVENT_NONE : BPL_S6_MOD;
            fetch[1][3] = channels < 2 ? EVENT_NONE : BPL_S2_MOD;
            fetch[1][4] = channels < 7 ? EVENT_NONE : BPL_S7_MOD;
            fetch[1][5] = channels < 3 ? EVENT_NONE : BPL_S3_MOD;
            fetch[1][6] = channels < 5 ? EVENT_NONE : BPL_S5_MOD;
            fetch[1][7] = channels < 1 ? EVENT_NONE : BPL_S1_MOD;
            break;
    }
}

}
