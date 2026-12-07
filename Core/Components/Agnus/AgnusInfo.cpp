// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Agnus.h"
#include "CIA.h"
#include "CPU.h"
#include "utl/io.h"

namespace vamiga {

const char *
Agnus::eventName(EventSlot slot, EventID id)
{
    EventSlotEnum::validate(slot);
    
    switch (slot) {

        case SLOT_REG:
            
            switch (id) {

                case EVENT_NONE:    return "none";
                case REG_CHANGE:    return "REG_CHANGE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_CIAA:
        case SLOT_CIAB:

            switch (id) {
                case EVENT_NONE:    return "none";
                case CIA_EXECUTE:   return "CIA_EXECUTE";
                case CIA_WAKEUP:    return "CIA_WAKEUP";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_BPL:

            switch (isize(id)) {
                case EVENT_NONE:                return "none";
                case DRAW_ODD:                  return "BPL [O]";
                case DRAW_EVEN:                 return "BPL [E]";
                case DRAW_ODD | DRAW_EVEN:      return "BPL [OE]";
                case BPL_L1:                    return "BPL_L1";
                case BPL_L1 | DRAW_ODD:         return "BPL_L1 [O]";
                case BPL_L1 | DRAW_EVEN:        return "BPL_L1 [E]";
                case BPL_L1 | DRAW_BOTH:        return "BPL_L1 [OE]";
                case BPL_L1_MOD:                return "BPL_L1*";
                case BPL_L1_MOD | DRAW_ODD:     return "BPL_L1*[O]";
                case BPL_L1_MOD | DRAW_EVEN:    return "BPL_L1*[E]";
                case BPL_L1_MOD | DRAW_BOTH:    return "BPL_L1*[OE]";
                case BPL_L2:                    return "BPL_L2";
                case BPL_L2 | DRAW_ODD:         return "BPL_L2 [O]";
                case BPL_L2 | DRAW_EVEN:        return "BPL_L2 [E]";
                case BPL_L2 | DRAW_BOTH:        return "BPL_L2 [OE]";
                case BPL_L2_MOD:                return "BPL_L2*";
                case BPL_L2_MOD | DRAW_ODD:     return "BPL_L2*[O]";
                case BPL_L2_MOD | DRAW_EVEN:    return "BPL_L2*[E]";
                case BPL_L2_MOD | DRAW_BOTH:    return "BPL_L2*[OE]";
                case BPL_L3:                    return "BPL_L3";
                case BPL_L3 | DRAW_ODD:         return "BPL_L3 [O]";
                case BPL_L3 | DRAW_EVEN:        return "BPL_L3 [E]";
                case BPL_L3 | DRAW_BOTH:        return "BPL_L3 [OE]";
                case BPL_L3_MOD:                return "BPL_L3*";
                case BPL_L3_MOD | DRAW_ODD:     return "BPL_L3*[O]";
                case BPL_L3_MOD | DRAW_EVEN:    return "BPL_L3*[E]";
                case BPL_L3_MOD | DRAW_BOTH:    return "BPL_L3*[OE]";
                case BPL_L4:                    return "BPL_L4";
                case BPL_L4 | DRAW_ODD:         return "BPL_L4 [O]";
                case BPL_L4 | DRAW_EVEN:        return "BPL_L4 [E]";
                case BPL_L4 | DRAW_BOTH:        return "BPL_L4 [OE]";
                case BPL_L4_MOD:                return "BPL_L4*";
                case BPL_L4_MOD | DRAW_ODD:     return "BPL_L4*[O]";
                case BPL_L4_MOD | DRAW_EVEN:    return "BPL_L4*[E]";
                case BPL_L4_MOD | DRAW_BOTH:    return "BPL_L4*[OE]";
                case BPL_L5:                    return "BPL_L5";
                case BPL_L5 | DRAW_ODD:         return "BPL_L5 [O]";
                case BPL_L5 | DRAW_EVEN:        return "BPL_L5 [E]";
                case BPL_L5 | DRAW_BOTH:        return "BPL_L5 [OE]";
                case BPL_L5_MOD:                return "BPL_L5*";
                case BPL_L5_MOD | DRAW_ODD:     return "BPL_L5*[O]";
                case BPL_L5_MOD | DRAW_EVEN:    return "BPL_L5*[E]";
                case BPL_L5_MOD | DRAW_BOTH:    return "BPL_L5*[OE]";
                case BPL_L6:                    return "BPL_L6";
                case BPL_L6 | DRAW_ODD:         return "BPL_L6 [O]";
                case BPL_L6 | DRAW_EVEN:        return "BPL_L6 [E]";
                case BPL_L6 | DRAW_BOTH:        return "BPL_L6 [OE]";
                case BPL_L6_MOD:                return "BPL_L6*";
                case BPL_L6_MOD | DRAW_ODD:     return "BPL_L6*[O]";
                case BPL_L6_MOD | DRAW_EVEN:    return "BPL_L6*[E]";
                case BPL_L6_MOD | DRAW_BOTH:    return "BPL_L6*[OE]";
                case BPL_L7:                    return "BPL_L7";
                case BPL_L7 | DRAW_ODD:         return "BPL_L7 [O]";
                case BPL_L7 | DRAW_EVEN:        return "BPL_L7 [E]";
                case BPL_L7 | DRAW_BOTH:        return "BPL_L7 [OE]";
                case BPL_L7_MOD:                return "BPL_L7*";
                case BPL_L7_MOD | DRAW_ODD:     return "BPL_L7*[O]";
                case BPL_L7_MOD | DRAW_EVEN:    return "BPL_L7*[E]";
                case BPL_L7_MOD | DRAW_BOTH:    return "BPL_L7*[OE]";
                case BPL_L8:                    return "BPL_L8";
                case BPL_L8 | DRAW_ODD:         return "BPL_L8 [O]";
                case BPL_L8 | DRAW_EVEN:        return "BPL_L8 [E]";
                case BPL_L8 | DRAW_BOTH:        return "BPL_L8 [OE]";
                case BPL_L8_MOD:                return "BPL_L8*";
                case BPL_L8_MOD | DRAW_ODD:     return "BPL_L8*[O]";
                case BPL_L8_MOD | DRAW_EVEN:    return "BPL_L8*[E]";
                case BPL_L8_MOD | DRAW_BOTH:    return "BPL_L8*[OE]";
                case BPL_H1:                    return "BPL_H1";
                case BPL_H1 | DRAW_ODD:         return "BPL_H1 [O]";
                case BPL_H1 | DRAW_EVEN:        return "BPL_H1 [E]";
                case BPL_H1 | DRAW_BOTH:        return "BPL_H1 [OE]";
                case BPL_H1_MOD:                return "BPL_H1*";
                case BPL_H1_MOD | DRAW_ODD:     return "BPL_H1*[O]";
                case BPL_H1_MOD | DRAW_EVEN:    return "BPL_H1*[E]";
                case BPL_H1_MOD | DRAW_BOTH:    return "BPL_H1*[OE]";
                case BPL_H2:                    return "BPL_H2";
                case BPL_H2 | DRAW_ODD:         return "BPL_H2 [O]";
                case BPL_H2 | DRAW_EVEN:        return "BPL_H2 [E]";
                case BPL_H2 | DRAW_BOTH:        return "BPL_H2 [OE]";
                case BPL_H2_MOD:                return "BPL_H2*";
                case BPL_H2_MOD | DRAW_ODD:     return "BPL_H2*[O]";
                case BPL_H2_MOD | DRAW_EVEN:    return "BPL_H2*[E]";
                case BPL_H2_MOD | DRAW_BOTH:    return "BPL_H2*[OE]";
                case BPL_H3:                    return "BPL_H3";
                case BPL_H3 | DRAW_ODD:         return "BPL_H3 [O]";
                case BPL_H3 | DRAW_EVEN:        return "BPL_H3 [E]";
                case BPL_H3 | DRAW_BOTH:        return "BPL_H3 [OE]";
                case BPL_H3_MOD:                return "BPL_H3*";
                case BPL_H3_MOD | DRAW_ODD:     return "BPL_H3*[O]";
                case BPL_H3_MOD | DRAW_EVEN:    return "BPL_H3*[E]";
                case BPL_H3_MOD | DRAW_BOTH:    return "BPL_H3*[OE]";
                case BPL_H4:                    return "BPL_H4";
                case BPL_H4 | DRAW_ODD:         return "BPL_H4 [O]";
                case BPL_H4 | DRAW_EVEN:        return "BPL_H4 [E]";
                case BPL_H4 | DRAW_BOTH:        return "BPL_H4 [OE]";
                case BPL_H4_MOD:                return "BPL_H4*";
                case BPL_H4_MOD | DRAW_ODD:     return "BPL_H4*[O]";
                case BPL_H4_MOD | DRAW_EVEN:    return "BPL_H4*[E]";
                case BPL_H4_MOD | DRAW_BOTH:    return "BPL_H4*[OE]";
                case BPL_H5:                    return "BPL_H5";
                case BPL_H5 | DRAW_ODD:         return "BPL_H5 [O]";
                case BPL_H5 | DRAW_EVEN:        return "BPL_H5 [E]";
                case BPL_H5 | DRAW_BOTH:        return "BPL_H5 [OE]";
                case BPL_H5_MOD:                return "BPL_H5*";
                case BPL_H5_MOD | DRAW_ODD:     return "BPL_H5*[O]";
                case BPL_H5_MOD | DRAW_EVEN:    return "BPL_H5*[E]";
                case BPL_H5_MOD | DRAW_BOTH:    return "BPL_H5*[OE]";
                case BPL_H6:                    return "BPL_H6";
                case BPL_H6 | DRAW_ODD:         return "BPL_H6 [O]";
                case BPL_H6 | DRAW_EVEN:        return "BPL_H6 [E]";
                case BPL_H6 | DRAW_BOTH:        return "BPL_H6 [OE]";
                case BPL_H6_MOD:                return "BPL_H6*";
                case BPL_H6_MOD | DRAW_ODD:     return "BPL_H6*[O]";
                case BPL_H6_MOD | DRAW_EVEN:    return "BPL_H6*[E]";
                case BPL_H6_MOD | DRAW_BOTH:    return "BPL_H6*[OE]";
                case BPL_H7:                    return "BPL_H7";
                case BPL_H7 | DRAW_ODD:         return "BPL_H7 [O]";
                case BPL_H7 | DRAW_EVEN:        return "BPL_H7 [E]";
                case BPL_H7 | DRAW_BOTH:        return "BPL_H7 [OE]";
                case BPL_H7_MOD:                return "BPL_H7*";
                case BPL_H7_MOD | DRAW_ODD:     return "BPL_H7*[O]";
                case BPL_H7_MOD | DRAW_EVEN:    return "BPL_H7*[E]";
                case BPL_H7_MOD | DRAW_BOTH:    return "BPL_H7*[OE]";
                case BPL_H8:                    return "BPL_H8";
                case BPL_H8 | DRAW_ODD:         return "BPL_H8 [O]";
                case BPL_H8 | DRAW_EVEN:        return "BPL_H8 [E]";
                case BPL_H8 | DRAW_BOTH:        return "BPL_H8 [OE]";
                case BPL_H8_MOD:                return "BPL_H8*";
                case BPL_H8_MOD | DRAW_ODD:     return "BPL_H8*[O]";
                case BPL_H8_MOD | DRAW_EVEN:    return "BPL_H8*[E]";
                case BPL_H8_MOD | DRAW_BOTH:    return "BPL_H8*[OE]";
                case BPL_S1:                    return "BPL_S1";
                case BPL_S1 | DRAW_ODD:         return "BPL_S1 [O]";
                case BPL_S1 | DRAW_EVEN:        return "BPL_S1 [E]";
                case BPL_S1 | DRAW_BOTH:        return "BPL_S1 [OE]";
                case BPL_S1_MOD:                return "BPL_S1*";
                case BPL_S1_MOD | DRAW_ODD:     return "BPL_S1*[O]";
                case BPL_S1_MOD | DRAW_EVEN:    return "BPL_S1*[E]";
                case BPL_S1_MOD | DRAW_BOTH:    return "BPL_S1*[OE]";
                case BPL_S2:                    return "BPL_S2";
                case BPL_S2 | DRAW_ODD:         return "BPL_S2 [O]";
                case BPL_S2 | DRAW_EVEN:        return "BPL_S2 [E]";
                case BPL_S2 | DRAW_BOTH:        return "BPL_S2 [OE]";
                case BPL_S2_MOD:                return "BPL_S2*";
                case BPL_S2_MOD | DRAW_ODD:     return "BPL_S2*[O]";
                case BPL_S2_MOD | DRAW_EVEN:    return "BPL_S2*[E]";
                case BPL_S2_MOD | DRAW_BOTH:    return "BPL_S2*[OE]";

                case BPL_S3:                    return "BPL_S3";
                case BPL_S3 | DRAW_ODD:         return "BPL_S3 [O]";
                case BPL_S3 | DRAW_EVEN:        return "BPL_S3 [E]";
                case BPL_S3 | DRAW_BOTH:        return "BPL_S3 [OE]";
                case BPL_S3_MOD:                return "BPL_S3*";
                case BPL_S3_MOD | DRAW_ODD:     return "BPL_S3*[O]";
                case BPL_S3_MOD | DRAW_EVEN:    return "BPL_S3*[E]";
                case BPL_S3_MOD | DRAW_BOTH:    return "BPL_S3*[OE]";

                case BPL_S4:                    return "BPL_S4";
                case BPL_S4 | DRAW_ODD:         return "BPL_S4 [O]";
                case BPL_S4 | DRAW_EVEN:        return "BPL_S4 [E]";
                case BPL_S4 | DRAW_BOTH:        return "BPL_S4 [OE]";
                case BPL_S4_MOD:                return "BPL_S4*";
                case BPL_S4_MOD | DRAW_ODD:     return "BPL_S4*[O]";
                case BPL_S4_MOD | DRAW_EVEN:    return "BPL_S4*[E]";
                case BPL_S4_MOD | DRAW_BOTH:    return "BPL_S4*[OE]";

                case BPL_S5:                    return "BPL_S5";
                case BPL_S5 | DRAW_ODD:         return "BPL_S5 [O]";
                case BPL_S5 | DRAW_EVEN:        return "BPL_S5 [E]";
                case BPL_S5 | DRAW_BOTH:        return "BPL_S5 [OE]";
                case BPL_S5_MOD:                return "BPL_S5*";
                case BPL_S5_MOD | DRAW_ODD:     return "BPL_S5*[O]";
                case BPL_S5_MOD | DRAW_EVEN:    return "BPL_S5*[E]";
                case BPL_S5_MOD | DRAW_BOTH:    return "BPL_S5*[OE]";

                case BPL_S6:                    return "BPL_S6";
                case BPL_S6 | DRAW_ODD:         return "BPL_S6 [O]";
                case BPL_S6 | DRAW_EVEN:        return "BPL_S6 [E]";
                case BPL_S6 | DRAW_BOTH:        return "BPL_S6 [OE]";
                case BPL_S6_MOD:                return "BPL_S6*";
                case BPL_S6_MOD | DRAW_ODD:     return "BPL_S6*[O]";
                case BPL_S6_MOD | DRAW_EVEN:    return "BPL_S6*[E]";
                case BPL_S6_MOD | DRAW_BOTH:    return "BPL_S6*[OE]";

                case BPL_S7:                    return "BPL_S7";
                case BPL_S7 | DRAW_ODD:         return "BPL_S7 [O]";
                case BPL_S7 | DRAW_EVEN:        return "BPL_S7 [E]";
                case BPL_S7 | DRAW_BOTH:        return "BPL_S7 [OE]";
                case BPL_S7_MOD:                return "BPL_S7*";
                case BPL_S7_MOD | DRAW_ODD:     return "BPL_S7*[O]";
                case BPL_S7_MOD | DRAW_EVEN:    return "BPL_S7*[E]";
                case BPL_S7_MOD | DRAW_BOTH:    return "BPL_S7*[OE]";

                case BPL_S8:                    return "BPL_S8";
                case BPL_S8 | DRAW_ODD:         return "BPL_S8 [O]";
                case BPL_S8 | DRAW_EVEN:        return "BPL_S8 [E]";
                case BPL_S8 | DRAW_BOTH:        return "BPL_S8 [OE]";
                case BPL_S8_MOD:                return "BPL_S8*";
                case BPL_S8_MOD | DRAW_ODD:     return "BPL_S8*[O]";
                case BPL_S8_MOD | DRAW_EVEN:    return "BPL_S8*[E]";
                case BPL_S8_MOD | DRAW_BOTH:    return "BPL_S8*[OE]";

                default:                        return "*** INVALID ***";
            }
            break;

        case SLOT_DAS:

            switch (id) {
                case EVENT_NONE:    return "none";
                case DAS_REFRESH:   return "DAS_REFRESH";
                case DAS_D0:        return "DAS_D0";
                case DAS_D1:        return "DAS_D1";
                case DAS_D2:        return "DAS_D2";
                case DAS_A0:        return "DAS_A0";
                case DAS_A1:        return "DAS_A1";
                case DAS_A2:        return "DAS_A2, DAS_HSYNC";
                case DAS_A3:        return "DAS_A3";
                case DAS_S0_1:      return "DAS_S0_1";
                case DAS_S0_2:      return "DAS_S0_2";
                case DAS_S1_1:      return "DAS_S1_1";
                case DAS_S1_2:      return "DAS_S1_2";
                case DAS_S2_1:      return "DAS_S2_1";
                case DAS_S2_2:      return "DAS_S2_2";
                case DAS_S3_1:      return "DAS_S3_1";
                case DAS_S3_2:      return "DAS_S3_2";
                case DAS_S4_1:      return "DAS_S4_1";
                case DAS_S4_2:      return "DAS_S4_2";
                case DAS_S5_1:      return "DAS_S5_1";
                case DAS_S5_2:      return "DAS_S5_2";
                case DAS_S6_1:      return "DAS_S6_1";
                case DAS_S6_2:      return "DAS_S6_2";
                case DAS_S7_1:      return "DAS_S7_1";
                case DAS_S7_2:      return "DAS_S7_2";
                case DAS_SDMA:      return "DAS_SDMA";
                case DAS_TICK:      return "DAS_TICK";
                    // case DAS_HSYNC:     return "DAS_HSYNC";
                case DAS_EOL:       return "DAS_EOL";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_COP:

            switch (id) {

                case EVENT_NONE:       return "none";
                case COP_REQ_DMA:      return "COP_REQ_DMA";
                case COP_WAKEUP:       return "COP_WAKEUP";
                case COP_WAKEUP_BLIT:  return "COP_WAKEUP_BLIT";
                case COP_FETCH:        return "COP_FETCH";
                case COP_MOVE:         return "COP_MOVE";
                case COP_WAIT_OR_SKIP: return "WAIT_OR_SKIP";
                case COP_WAIT1:        return "COP_WAIT1";
                case COP_WAIT2:        return "COP_WAIT2";
                case COP_WAIT_BLIT:    return "COP_WAIT_BLIT";
                case COP_SKIP1:        return "COP_SKIP1";
                case COP_SKIP2:        return "COP_SKIP1";
                case COP_JMP1:         return "COP_JMP1";
                case COP_JMP2:         return "COP_JMP2";
                case COP_VBLANK:       return "COP_VBLANK";
                default:               return "*** INVALID ***";
            }
            break;

        case SLOT_BLT:

            switch (id) {

                case EVENT_NONE:    return "none";
                case BLT_STRT1:     return "BLT_STRT1";
                case BLT_STRT2:     return "BLT_STRT2";
                case BLT_COPY_SLOW: return "BLT_COPY_SLOW";
                case BLT_COPY_FAKE: return "BLT_COPY_FAKE";
                case BLT_LINE_SLOW: return "BLT_LINE_SLOW";
                case BLT_LINE_FAKE: return "BLT_LINE_FAKE";
                case BLT_BBUSY:     return "BLT_BBUSY";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_SEC:

            switch (id) {

                case EVENT_NONE:    return "none";
                case SEC_TRIGGER:   return "SEC_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_CH0:
        case SLOT_CH1:
        case SLOT_CH2:
        case SLOT_CH3:

            switch (id) {

                case EVENT_NONE:    return "none";
                case CHX_PERFIN:    return "CHX_PERFIN";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_DSK:

            switch (id) {

                case EVENT_NONE:    return "none";
                case DSK_ROTATE:    return "DSK_ROTATE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_VBL:

            switch (id) {

                case EVENT_NONE:    return "none";
                case VBL_STROBE0:   return "VBL_STROBE0";
                case VBL_STROBE1:   return "VBL_STROBE1";
                case VBL_STROBE2:   return "VBL_STROBE2";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_IRQ:

            switch (id) {

                case EVENT_NONE:    return "none";
                case IRQ_CHECK:     return "IRQ_CHECK";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_IPL:

            switch (id) {

                case EVENT_NONE:    return "none";
                case IPL_CHANGE:    return "IPL_CHANGE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_KBD:

            switch (id) {

                case EVENT_NONE:    return "none";
                case KBD_TIMEOUT:   return "KBD_TIMEOUT";
                case KBD_DAT:       return "KBD_DAT";
                case KBD_CLK0:      return "KBD_CLK0";
                case KBD_CLK1:      return "KBD_CLK1";
                case KBD_SYNC_DAT0: return "KBD_SYNC_DAT0";
                case KBD_SYNC_CLK0: return "KBD_SYNC_CLK0";
                case KBD_SYNC_DAT1: return "KBD_SYNC_DAT1";
                case KBD_SYNC_CLK1: return "KBD_SYNC_CLK1";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_TXD:

            switch (id) {

                case EVENT_NONE:    return "none";
                case TXD_BIT:       return "TXD_BIT";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_RXD:

            switch (id) {

                case EVENT_NONE:    return "none";
                case RXD_BIT:       return "RXD_BIT";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_POT:

            switch (id) {

                case EVENT_NONE:    return "none";
                case POT_DISCHARGE: return "POT_DISCHARGE";
                case POT_CHARGE:    return "POT_CHARGE";
                default:            return "*** INVALID ***";
            }
            break;
            
        case SLOT_TER:

            switch (id) {

                case EVENT_NONE:    return "none";
                case TER_TRIGGER:   return "TER_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_DC0:
        case SLOT_DC1:
        case SLOT_DC2:
        case SLOT_DC3:

            switch (id) {

                case EVENT_NONE:    return "none";
                case DCH_INSERT:    return "DCH_INSERT";
                case DCH_EJECT:     return "DCH_EJECT";
                default:            return "*** INVALID ***";
            }
            break;
            
        case SLOT_HD0:
        case SLOT_HD1:
        case SLOT_HD2:
        case SLOT_HD3:

            switch (id) {

                case EVENT_NONE:    return "none";
                case HDR_IDLE:      return "HDR_IDLE";
                case HDR_ATA:       return "HDR_ATA";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_SCSI:

            switch (id) {

                case EVENT_NONE:    return "none";
                case SCSI_RESET:    return "SCSI_RESET";
                case SCSI_SELECT:   return "SCSI_SELECT";
                case SCSI_TIMEOUT:  return "SCSI_TIMEOUT";
                case SCSI_STEP:     return "SCSI_STEP";
                case SCSI_SERVICE:  return "SCSI_SERVICE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_SDMA:

            switch (id) {

                case EVENT_NONE:    return "none";
                case SDMA_BURST:    return "SDMA_BURST";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_MSE1:
        case SLOT_MSE2:
            
            switch (id) {
                    
                case EVENT_NONE:        return "none";
                case MSE_PUSH_LEFT:     return "MSE_PUSH_LEFT";
                case MSE_RELEASE_LEFT:  return "MSE_RELEASE_LEFT";
                case MSE_PUSH_RIGHT:    return "MSE_PUSH_RIGHT";
                case MSE_RELEASE_RIGHT: return "MSE_RELEASE_RIGHT";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_SNP:

            switch (id) {

                case EVENT_NONE:        return "none";
                case SNP_TAKE:          return "SNP_TAKE";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_RSH0:
        case SLOT_RSH1:
        case SLOT_RSH2:

            switch (id) {

                case EVENT_NONE:        return "none";
                case RSH_WAKEUP:        return "RSH_WAKEUP";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_KEY:
            
            switch (id) {
                    
                case EVENT_NONE:        return "none";
                case KEY_AUTO_TYPE:     return "KEY_AUTO_TYPE";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_SER:
            
            switch (id) {
                    
                case EVENT_NONE:        return "none";
                case SER_RECEIVE:       return "SER_RECEIVE";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_BTR:

            switch (id) {

                case EVENT_NONE:    return "none";
                case BTR_TRIGGER:   return "BTR_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_ALA:

            switch (id) {

                case EVENT_NONE:    return "none";
                case ALA_TRIGGER:   return "ALA_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_INS:

            switch (id) {

                case EVENT_NONE:    return "none";
                case INS_RECORD:    return "INS_RECORD";
                default:            return "*** INVALID ***";
            }
            break;
            
        default:
            fatalError;
    }
}

void
Agnus::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }
    
    if (category == Category::State) {
        
        os << tab("Clock");
        os << dec(clock) << std::endl;
        os << tab("Resolution");
        os << ResolutionEnum::key(res) << std::endl;
        os << tab("scrollOdd");
        os << dec(scrollOdd) << std::endl;
        os << tab("scrollEven");
        os << dec(scrollEven) << std::endl;
        os << tab("BLS signal");
        os << bol(bls) << std::endl;
        
        // sequencer.dump(Category::State, os);
    }

    if (category == Category::Beam) {

        os << tab("Frame");
        os << dec(pos.frame) << bol(isPAL(), " (PAL)", " (NTSC)") << std::endl;
        os << tab("Position");
        os << "(" << dec(pos.v) << "," << dec(pos.h) << ")" << std::endl;
        os << tab("Latched");
        os << "(" << dec(latchedPos.v) << "," << dec(latchedPos.h) << ")" << std::endl;
        os << tab("LOF");
        os << dec(pos.lof) << std::endl;
        os << tab("LOF toggle");
        os << dec(pos.lofToggle) << std::endl;
        os << tab("LOL");
        os << dec(pos.lol) << std::endl;
        os << tab("LOL toggle");
        os << dec(pos.lolToggle) << std::endl;
    }

    if (category == Category::Registers) {

        os << tab("DMACON") << hex(dmacon) << std::endl;
        os << tab("BPLCON0") << hex(bplcon0) << std::endl;
        os << std::endl;
        os << tab("DDFSTRT") << hex(sequencer.ddfstrt) << std::endl;
        os << tab("DDFSTOP") << hex(sequencer.ddfstop) << std::endl;
        os << std::endl;
        os << tab("DIWSTRT") << hex(sequencer.diwstrt) << std::endl;
        os << tab("DIWSTOP") << hex(sequencer.diwstop) << std::endl;
        os << std::endl;
        os << tab("DSKPT") << hex(dskpt) << std::endl;
        os << std::endl;
        os << tab("BPL0PT") << hex(bplpt[0]) << "  BPL1PT : " << hex(bplpt[1]) << std::endl;
        os << tab("BPL2PT") << hex(bplpt[2]) << "  BPL3PT : " << hex(bplpt[3]) << std::endl;
        os << tab("BPL4PT") << hex(bplpt[4]) << "  BPL5PT : " << hex(bplpt[5]) << std::endl;
        os << tab("BPL6PT") << hex(bplpt[6]) << "  BPL6PT : " << hex(bplpt[7]) << std::endl;
        os << std::endl;
        os << tab("SPR0PT") << hex(sprpt[0]) << "  SPR1PT : " << hex(sprpt[1]) << std::endl;
        os << tab("SPR2PT") << hex(sprpt[2]) << "  SPR3PT : " << hex(sprpt[3]) << std::endl;
        os << tab("SPR4PT") << hex(sprpt[4]) << "  SPR5PT : " << hex(sprpt[5]) << std::endl;
        os << tab("SPR6PT") << hex(sprpt[6]) << "  SPR7PT : " << hex(sprpt[7]) << std::endl;
        os << std::endl;
        os << tab("AUD0PT") << hex(audpt[0]) << "  AUD1PT : " << hex(audpt[1]) << std::endl;
        os << tab("AUD2PT") << hex(audpt[2]) << "  AUD3PT : " << hex(audpt[3]) << std::endl;
        os << std::endl;
        os << tab("AUD0LC") << hex(audlc[0]) << "  AUD1LC : " << hex(audlc[1]) << std::endl;
        os << tab("AUD2LC") << hex(audlc[2]) << "  AUD3LC : " << hex(audlc[3]) << std::endl;
    }
    
    if (category == Category::Bus) {
        
        for (isize i = 0; i < NTSC::HPOS_CNT; i++) {
            
            isize cycle = (i / 6) + (i % 6) * ((NTSC::HPOS_CNT + 1) / 6);
            
            string key = std::to_string(cycle) + ":";
            os << std::left << std::setw(5) << key;
            
            string value = BusOwnerEnum::key(busOwner[cycle]);
            os << std::left << std::setw(8) << value;
            
            if (i % 6 == 5) { os << std::endl; } else { os << "  "; }
        }
        os << std::endl;
    }
    
    if (category == Category::Events) {

        auto current = info.current();

        os << std::left << std::setw(10) << "Slot";
        os << std::left << std::setw(14) << "Event";
        os << std::left << std::setw(18) << "Trigger position";
        os << std::left << std::setw(16) << "Trigger cycle" << std::endl;
        
        for (isize i = 0; i < SLOT_COUNT; i++) {
            
            auto &sinfo = current.slotInfo[i];

            os << std::left << std::setw(10) << EventSlotEnum::key(sinfo.slot);
            os << std::left << std::setw(14) << sinfo.eventName;
            
            if (sinfo.trigger != NEVER) {
                
                if (sinfo.frameRel < 0) {
                    os << std::left << std::setw(18) << "previous frame";
                } else if (sinfo.frameRel > 0) {
                    os << std::left << std::setw(18) << "upcoming frame";
                } else {
                    string vpos = std::to_string(sinfo.vpos);
                    string hpos = std::to_string(sinfo.hpos);
                    string pos = "(" + vpos + "," + hpos + ")";
                    os << std::left << std::setw(18) << pos;
                }
                
                if (sinfo.triggerRel == 0) {
                    os << std::left << std::setw(16) << "due immediately";
                } else {
                    string cycle = std::to_string(sinfo.triggerRel / 8);
                    os << std::left << std::setw(16) << "due in " + cycle + " DMA cycles";
                }
            }
            os << std::endl;
        }
    }
    
    if (category == Category::Dma) {
        
        sequencer.dump(Category::Dma, os);
    }
    
    if (category == Category::Signals) {
        
        sequencer.dump(Category::Signals, os);
    }
}

AgnusInfo
Agnus::cacheInfo() const
{
    AgnusInfo info;

    info.vpos     = pos.v;
    info.hpos     = pos.h;
    info.frame    = pos.frame;

    info.dmacon   = dmacon;
    info.bplcon0  = bplcon0;
    info.ddfstrt  = sequencer.ddfstrt;
    info.ddfstop  = sequencer.ddfstop;
    info.diwstrt  = sequencer.diwstrt;
    info.diwstop  = sequencer.diwstop;
    info.diwhigh  = sequencer.diwhigh;
    info.fmode    = fmode;

    info.bpl1mod  = bpl1mod;
    info.bpl2mod  = bpl2mod;
    info.bltamod  = blitter.bltamod;
    info.bltbmod  = blitter.bltbmod;
    info.bltcmod  = blitter.bltcmod;
    info.bltdmod  = blitter.bltdmod;
    info.bltcon0  = blitter.bltcon0;
    info.bls      = bls;

    info.coppc0   = copper.coppc0 & ptrMask;
    info.dskpt    = dskpt & ptrMask;
    info.bltpt[0] = blitter.bltapt & ptrMask;
    info.bltpt[1] = blitter.bltbpt & ptrMask;
    info.bltpt[2] = blitter.bltcpt & ptrMask;
    info.bltpt[3] = blitter.bltdpt & ptrMask;
    for (isize i = 0; i < 8; i++) info.bplpt[i] = bplpt[i] & ptrMask;
    for (isize i = 0; i < 4; i++) info.audpt[i] = audpt[i] & ptrMask;
    for (isize i = 0; i < 4; i++) info.audlc[i] = audlc[i] & ptrMask;
    for (isize i = 0; i < 8; i++) info.sprpt[i] = sprpt[i] & ptrMask;

    info.eventInfo.cpuClock = cpu.getMasterClock();
    info.eventInfo.cpuCycles = cpu.getCpuClock();
    info.eventInfo.dmaClock = agnus.clock;
    info.eventInfo.ciaAClock = ciaa.getClock();
    info.eventInfo.ciaBClock  = ciab.getClock();
    info.eventInfo.frame = agnus.pos.frame;
    info.eventInfo.vpos = agnus.pos.v;
    info.eventInfo.hpos = agnus.pos.h;

    for (isize i = 0; i < SLOT_COUNT; i++) {

        info.slotInfo[i].slot = EventSlot(i);
        info.slotInfo[i].eventId = id[i];
        info.slotInfo[i].trigger = trigger[i];
        info.slotInfo[i].triggerRel = trigger[i] - agnus.clock;

        auto beam = pos + isize(AS_DMA_CYCLES(trigger[i] - clock));

        info.slotInfo[i].vpos = beam.v;
        info.slotInfo[i].hpos = beam.h;
        info.slotInfo[i].frameRel = isize(beam.frame - pos.frame);

        info.slotInfo[i].eventName = eventName((EventSlot)i, id[i]);
    }

    return info;
}

AgnusMetrics
Agnus::cacheMetrics() const
{
    return stats;
}

void
Agnus::updateStats()
{
    constexpr double w = 0.5;
    
    auto copperUsage = stats.usage[BUS_COPPER];
    auto blitterUsage = stats.usage[BUS_BLITTER];
    auto diskUsage = stats.usage[BUS_DISK];
    
    auto audioUsage =
    stats.usage[BUS_AUD0] +
    stats.usage[BUS_AUD1] +
    stats.usage[BUS_AUD2] +
    stats.usage[BUS_AUD3];

    auto spriteUsage =
    stats.usage[BUS_SPRITE0] +
    stats.usage[BUS_SPRITE1] +
    stats.usage[BUS_SPRITE2] +
    stats.usage[BUS_SPRITE3] +
    stats.usage[BUS_SPRITE4] +
    stats.usage[BUS_SPRITE5] +
    stats.usage[BUS_SPRITE6] +
    stats.usage[BUS_SPRITE7];
    
    auto bitplaneUsage =
    stats.usage[BUS_BPL1] +
    stats.usage[BUS_BPL2] +
    stats.usage[BUS_BPL3] +
    stats.usage[BUS_BPL4] +
    stats.usage[BUS_BPL5] +
    stats.usage[BUS_BPL6];

    stats.copperActivity = w * stats.copperActivity + (1 - w) * double(copperUsage);
    stats.blitterActivity = w * stats.blitterActivity + (1 - w) * double(blitterUsage);
    stats.diskActivity = w * stats.diskActivity + (1 - w) * double(diskUsage);
    stats.audioActivity = w * stats.audioActivity + (1 - w) * double(audioUsage);
    stats.spriteActivity = w * stats.spriteActivity + (1 - w) * double(spriteUsage);
    stats.bitplaneActivity = w * stats.bitplaneActivity + (1 - w) * double(bitplaneUsage);
    
    for (isize i = 0; i < BUS_COUNT; i++) stats.usage[i] = 0;
}

}
