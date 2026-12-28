// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Wd33c93.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

Wd33c93::Wd33c93(Amiga& ref) : SubComponent(ref)
{
    subComponents = std::vector<CoreComponent *> {

        &disk0,
        &disk1,
        &disk2,
        &disk3
    };
}

void
Wd33c93::_didReset(bool hard)
{
    // The reset line of the system is connected to the MR- pin
    if (hard) std::memset(regs, 0, sizeof(regs));

    regs[REG_OWN_ID] = 0;
    regs[REG_SOURCE_ID] &= 0x1F;
    regs[REG_STATUS] = 0;

    sasr = 0;
    intrq = true;
    lci = false;
    dbr = false;
    written = false;
    target = -1;
    atn = false;
    ackHeld = false;
    state = State::IDLE;
    command = 0;
    xferPhase = ScsiPhase::BUS_FREE;
    sbtCount = 0;
    reqReported = false;
    discPending = false;
}

void
Wd33c93::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        static const char *states[] = { "IDLE", "SELECT", "TRANSFER", "SELECT_AND_TRANSFER" };

        os << tab("State");
        os << states[long(state)] << std::endl;
        os << tab("Command");
        os << hex(command) << std::endl;
        os << tab("Connected target");
        os << (target < 0 ? "-" : std::to_string(target)) << std::endl;
        os << tab("Bus phase");
        os << ScsiPhaseEnum::key(busPhase()) << std::endl;
        os << tab("ATN / ACK held");
        os << bol(atn) << " / " << bol(ackHeld) << std::endl;
        os << tab("Address register");
        os << hex(sasr) << std::endl;
        os << tab("Auxiliary status");
        os << hex(peekAux()) << std::endl;
        os << std::endl;

        for (isize i = 0; i < 32; i += 8) {

            os << "    " << hex(u8(i)) << " : ";
            for (isize j = 0; j < 8; j++) os << hex(regs[i + j]) << " ";
            os << std::endl;
        }
    }
}

bool
Wd33c93::dmaMode() const
{
    return (regs[REG_CONTROL] & 0xE0) && state != State::IDLE && isDataPhase(xferPhase);
}

ScsiPhase
Wd33c93::busPhase() const
{
    return target < 0 ? ScsiPhase::BUS_FREE : disk().getPhase();
}

u32
Wd33c93::getCount() const
{
    return u32(regs[REG_COUNT_HI]) << 16 | u32(regs[REG_COUNT_HI + 1]) << 8 | regs[REG_COUNT_HI + 2];
}

void
Wd33c93::setCount(u32 value)
{
    regs[REG_COUNT_HI] = u8(value >> 16);
    regs[REG_COUNT_HI + 1] = u8(value >> 8);
    regs[REG_COUNT_HI + 2] = u8(value);
}

isize
Wd33c93::bytesLeft() const
{
    return (state == State::TRANSFER && (command & 0x80)) ? sbtCount : isize(getCount());
}

void
Wd33c93::countByte()
{
    if (state == State::TRANSFER && (command & 0x80)) {
        if (sbtCount) sbtCount--;
    } else {
        if (auto count = getCount()) setCount(count - 1);
    }
}

isize
Wd33c93::cdbLength() const
{
    switch (regs[REG_CDB1] >> 5) {

        case 0: return 6;
        case 1: return 10;
        case 5: return 12;

        default:

            // In advanced mode, the Own ID register specifies the length
            if ((regs[REG_OWN_ID] & 0x08) && (regs[REG_OWN_ID] & 0x0F) > 0) {
                return std::min(regs[REG_OWN_ID] & 0x0F, 12);
            }
            return 6;
    }
}

u8
Wd33c93::peekAux() const
{
    u8 result = 0;

    if (intrq) result |= AUX_INT;
    if (lci) result |= AUX_LCI;
    if (state != State::IDLE) result |= AUX_BSY;
    if (dbr && !dmaMode()) result |= AUX_DBR;

    return result;
}

u8
Wd33c93::peekReg()
{
    auto result = spypeekReg();

    switch (sasr) {

        case REG_STATUS:

            // Reading the status clears the interrupt
            if (intrq) {

                logmsg(LOG_SDM, "Status %02x read\n", result);
                intrq = false;
                sdmac.wdChanged();
                checkService();
            }
            break;

        case REG_DATA:

            // The host has taken a byte
            if (dbr && isInputPhase(xferPhase) && !dmaMode()) {

                dbr = false;
                step();
            }
            break;

        default:
            break;
    }

    advance();
    return result;
}

u8
Wd33c93::spypeekReg() const
{
    switch (sasr) {

        case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E:

            // Undefined registers read as all ones
            return 0xFF;

        case REG_AUX:

            return peekAux();

        default:

            return regs[sasr];
    }
}

void
Wd33c93::pokeAddr(u8 value)
{
    sasr = value & 0x1F;
}

void
Wd33c93::pokeReg(u8 value)
{
    logmsg(LOG_SDM, "WD33C93[%02x] = %02x\n", sasr, value);

    switch (sasr) {

        case REG_COMMAND:

            execute(value);
            break;

        case REG_DATA:

            regs[REG_DATA] = value;

            // The host has delivered a byte
            if (dbr && !isInputPhase(xferPhase) && state != State::IDLE && !dmaMode()) {

                dbr = false;
                written = true;
                step();
            }
            break;

        case REG_STATUS:
        case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E:
        case REG_AUX:

            break;

        default:

            regs[sasr] = value;
    }

    advance();
}

u8
Wd33c93::dmaRead()
{
    auto result = regs[REG_DATA];

    if (drq() && isInputPhase(xferPhase)) {

        dbr = false;
        step();
    }
    return result;
}

void
Wd33c93::dmaWrite(u8 value)
{
    if (drq() && !isInputPhase(xferPhase)) {

        regs[REG_DATA] = value;
        dbr = false;
        written = true;
        step();
    }
}

void
Wd33c93::hardReset()
{
    logmsg(LOG_SDM, "Master reset\n");

    if (target >= 0) disk().busFree();
    agnus.cancel<SLOT_SCSI>();

    _didReset(false);
    sdmac.wdChanged();
}

void
Wd33c93::advance()
{
    // The address register does not advance on these registers
    if (sasr == REG_COMMAND || sasr == REG_DATA || sasr == REG_AUX) return;

    sasr = (sasr + 1) & 0x1F;
}

void
Wd33c93::execute(u8 value)
{
    logmsg(LOG_SDM, "Command %02x\n", value);

    regs[REG_COMMAND] = value;
    auto cmd = value & 0x7F;

    // Reset is accepted in any state
    if (cmd == 0x00) { cmdReset(); return; }

    // All other commands are ignored while an interrupt is pending
    if (intrq) {

        logmsg(LOG_SDM, "Command %02x ignored (interrupt pending)\n", value);
        lci = true;
        return;
    }
    lci = false;

    switch (cmd) {

        case 0x01: cmdAbort(); return;
        case 0x02: if (target >= 0) atn = true; return;
        case 0x03: cmdNegateAck(); return;
        case 0x04: cmdDisconnect(); return;
        case 0x0F: regs[REG_CONTROL] |= CTRL_IDI; return;

        case 0x06: case 0x07: case 0x08: case 0x09: case 0x20: case 0x21:

            // A Level II command is ignored while another one is running
            if (state != State::IDLE) {

                logmsg(LOG_SDM, "Command %02x ignored (busy)\n", value);
                lci = true;
                return;
            }

            command = value;
            if (cmd == 0x20 || cmd == 0x21) cmdTransfer(); else cmdSelect();
            return;

        default:

            logmsg(LOG_SDM, "Invalid command %02x\n", value);
            interrupt(0x40);
    }
}

void
Wd33c93::cmdReset()
{
    if (target >= 0) disk().busFree();
    disconnect();

    for (isize i = 0x01; i <= 0x16; i++) regs[i] = 0;
    regs[REG_COMMAND] = 0;

    state = State::IDLE;
    command = 0;
    intrq = false;
    lci = false;
    dbr = false;
    written = false;
    discPending = false;

    sdmac.wdChanged();
    scheduleEvent(resetDelay, SCSI_RESET);
}

void
Wd33c93::cmdAbort()
{
    switch (state) {

        case State::SELECT:

            agnus.cancel<SLOT_SCSI>();
            state = State::IDLE;
            interrupt(0x22);
            break;

        case State::TRANSFER:
        case State::SELECT_AND_TRANSFER:

            state = State::IDLE;
            dbr = written = false;
            reqReported = true;
            interrupt(0x28 | u8(busPhase()));
            break;

        default:
            break;
    }
}

void
Wd33c93::cmdNegateAck()
{
    if (!ackHeld) return;

    // The target continues once ACK is negated
    ackHeld = false;
    dbr = false;
    reqReported = false;
    disk().ack(atn);

    checkService();
}

void
Wd33c93::cmdDisconnect()
{
    if (target < 0) return;

    disk().busFree();
    disconnect();

    state = State::IDLE;
    dbr = written = false;
    sdmac.wdChanged();
}

void
Wd33c93::cmdSelect()
{
    bool combination = (command & 0x7F) >= 0x08;

    if (target >= 0) {

        // A Select-And-Transfer command resumes when connected
        if (combination) {

            state = State::SELECT_AND_TRANSFER;
            dbr = written = false;
            reqReported = true;
            step();

        } else {

            interrupt(0x40);
        }
        return;
    }

    if (combination) regs[REG_CMD_PHASE] = 0;

    state = State::SELECT;
    scheduleEvent(selectDelay, SCSI_SELECT);
}

void
Wd33c93::cmdTransfer()
{
    if (target < 0 || ackHeld) {

        interrupt(0x40);
        return;
    }

    xferPhase = disk().getPhase();
    sbtCount = 1;
    dbr = written = false;
    reqReported = true;
    state = State::TRANSFER;

    step();
}

void
Wd33c93::step()
{
    switch (state) {

        case State::TRANSFER:               stepTransfer(); break;
        case State::SELECT_AND_TRANSFER:    stepSelectAndTransfer(); break;

        default:
            break;
    }

    sdmac.wdChanged();
}

void
Wd33c93::stepTransfer()
{
    bool pad = (command & 0x7F) == 0x21;

    while (state == State::TRANSFER) {

        // Wait for the host (or the DMA controller)
        if (dbr) return;

        auto &d = disk();

        // Wait for the target to execute a command
        if (d.isBusy()) { scheduleEvent(commandDelay, SCSI_STEP); return; }

        auto phase = d.getPhase();

        if (phase == ScsiPhase::BUS_FREE) {

            disconnect();
            finish(0x41);
            return;
        }

        if (bytesLeft() == 0) {

            // Completed with the next REQ
            finish(0x18 | u8(phase));
            return;
        }

        if (phase != xferPhase) {

            // The target has changed the phase before the count has expired
            finish(0x48 | u8(phase));
            return;
        }

        if (isInputPhase(phase)) {

            auto value = d.read();
            bool last = bytesLeft() == 1;
            countByte();

            // A Message In transfer pauses with ACK asserted
            if (phase == ScsiPhase::MSG_IN && last) {

                regs[REG_DATA] = value;
                ackHeld = true;
                dbr = !pad;
                finish(0x20);
                return;
            }

            d.ack(atn);
            if (!pad) { regs[REG_DATA] = value; dbr = true; }

        } else {

            if (!pad && !written) { dbr = true; return; }
            written = false;

            // ATN is negated before the last byte of a message
            if (phase == ScsiPhase::MSG_OUT && bytesLeft() == 1) atn = false;

            countByte();
            d.write(pad ? 0 : regs[REG_DATA], atn);
        }
    }
}

void
Wd33c93::stepSelectAndTransfer()
{
    auto terminate = [&](ScsiPhase phase) {

        logmsg(LOG_SDM, "Select-And-Transfer terminated in phase %s (command phase %02x)\n",
               ScsiPhaseEnum::key(phase), regs[REG_CMD_PHASE]);
        finish(0x48 | u8(phase));
    };

    while (state == State::SELECT_AND_TRANSFER) {

        // Wait for the host (or the DMA controller)
        if (dbr) return;

        auto &d = disk();

        // Wait for the target to execute a command
        if (d.isBusy()) { scheduleEvent(commandDelay, SCSI_STEP); return; }

        auto phase = d.getPhase();
        auto cp = regs[REG_CMD_PHASE];
        auto cdbEnd = u8(0x30 + cdbLength());
        xferPhase = phase;

        if (phase == ScsiPhase::BUS_FREE) {

            disconnect();
            finish(0x41);
            return;
        }

        // Message Out: send IDENTIFY
        if (cp < 0x20 && (command & 0x7F) == 0x08) {

            if (phase != ScsiPhase::MSG_OUT) { terminate(phase); return; }

            u8 identify = 0x80 | (regs[REG_SOURCE_ID] & 0x80 ? 0x40 : 0) | (regs[REG_TARGET_LUN] & 7);
            atn = false;
            d.write(identify, false);
            regs[REG_CMD_PHASE] = 0x20;
            continue;
        }

        // Command: send the CDB
        if (cp < cdbEnd) {

            if (phase != ScsiPhase::COMMAND) { terminate(phase); return; }

            if (cp < 0x30) cp = 0x30;
            d.write(regs[REG_CDB1 + (cp - 0x30)], false);
            regs[REG_CMD_PHASE] = cp + 1;
            continue;
        }

        switch (phase) {

            case ScsiPhase::DATA_IN:
            case ScsiPhase::DATA_OUT:
            {
                if (cp >= 0x46 || getCount() == 0) { terminate(phase); return; }

                // In advanced mode, the data direction is checked (DPD)
                bool in = regs[REG_DEST_ID] & 0x40;
                if ((regs[REG_OWN_ID] & 0x08) && in != (phase == ScsiPhase::DATA_IN)) {
                    terminate(phase);
                    return;
                }

                if (phase == ScsiPhase::DATA_IN) {

                    regs[REG_DATA] = d.read();
                    d.ack(false);
                    dbr = true;

                } else {

                    if (!written) { dbr = true; return; }
                    written = false;
                    d.write(regs[REG_DATA], false);
                }

                countByte();
                if (getCount() == 0) regs[REG_CMD_PHASE] = 0x46;
                break;
            }
            case ScsiPhase::STATUS:

                if (cp >= 0x47) { terminate(phase); return; }

                regs[REG_CMD_PHASE] = 0x47;
                regs[REG_TARGET_LUN] = d.read();
                d.ack(false);
                regs[REG_CMD_PHASE] = 0x50;
                break;

            case ScsiPhase::MSG_IN:

                // After the status, COMMAND COMPLETE is expected
                if (cp != 0x50 || d.read() != SCSI_MSG_COMMAND_COMPLETE) {
                    terminate(phase);
                    return;
                }

                d.ack(false);
                regs[REG_CMD_PHASE] = 0x60;

                // The target releases the bus
                disconnect();

                /* With EDI set, the interrupt is delayed until the target has
                 * disconnected. Otherwise, it is generated right away, and
                 * another one follows when the bus becomes free.
                 */
                if (!(regs[REG_CONTROL] & CTRL_EDI)) discPending = true;
                finish(0x16);
                return;

            default:

                terminate(phase);
                return;
        }
    }
}

void
Wd33c93::finish(u8 status)
{
    state = State::IDLE;
    if (status != 0x20) dbr = false;
    written = false;

    interrupt(status);
}

void
Wd33c93::disconnect()
{
    target = -1;
    atn = false;
    ackHeld = false;
    reqReported = false;
}

void
Wd33c93::interrupt(u8 status)
{
    logmsg(LOG_SDM, "Interrupt %02x\n", status);

    regs[REG_STATUS] = status;
    intrq = true;
    sdmac.wdChanged();
}

void
Wd33c93::checkService()
{
    if (intrq || state != State::IDLE) return;

    if (discPending || (target >= 0 && !ackHeld && !reqReported)) {
        scheduleEvent(serviceDelay, SCSI_SERVICE);
    }
}

void
Wd33c93::serviceEvent()
{
    auto event = agnus.id[SLOT_SCSI];
    agnus.cancel<SLOT_SCSI>();

    switch (event) {

        case SCSI_RESET:

            interrupt(regs[REG_OWN_ID] & 0x08 ? 0x01 : 0x00);
            break;

        case SCSI_SELECT:
        {
            auto id = regs[REG_DEST_ID] & 7;
            auto cmd = command & 0x7F;
            bool withAtn = cmd == 0x06 || cmd == 0x08;

            if (id < 4 && disks[id]->select(withAtn)) {

                logmsg(LOG_SDM, "Selected target %d\n", id);

                target = i8(id);
                atn = withAtn;
                ackHeld = false;
                reqReported = false;
                discPending = false;

                if (cmd == 0x06 || cmd == 0x07) {

                    state = State::IDLE;
                    interrupt(0x11);

                } else {

                    state = State::SELECT_AND_TRANSFER;
                    regs[REG_CMD_PHASE] = 0x10;
                    reqReported = true;
                    step();
                }
                break;
            }

            // Without a timeout, the command runs until it is aborted
            if (auto period = regs[REG_TIMEOUT]; period) {

                // Tper (ms) = register * 80 / Fclk (MHz)
                scheduleEvent(USEC(i64(period) * 80000000 / clock), SCSI_TIMEOUT);
            }
            break;
        }
        case SCSI_TIMEOUT:

            logmsg(LOG_SDM, "Selection timeout (ID %d)\n", regs[REG_DEST_ID] & 7);
            state = State::IDLE;
            interrupt(0x42);
            break;

        case SCSI_STEP:

            if (target >= 0) disk().setReady();
            step();
            break;

        case SCSI_SERVICE:

            if (intrq || state != State::IDLE) break;

            if (discPending) {

                discPending = false;
                interrupt(0x85);

            } else if (target >= 0 && !ackHeld && !reqReported) {

                auto phase = disk().getPhase();

                if (phase == ScsiPhase::BUS_FREE) {

                    disconnect();
                    interrupt(0x85);

                } else {

                    reqReported = true;
                    interrupt(0x88 | u8(phase));
                }
            }
            break;

        default:
            break;
    }
}

void
Wd33c93::scheduleEvent(Cycle delay, EventID id)
{
    agnus.scheduleRel<SLOT_SCSI>(delay, id);
}

}
