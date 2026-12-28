// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "ScsiDisk.h"
#include "Amiga.h"
#include "utl/io.h"

namespace vamiga {

void
ScsiDisk::_didReset(bool hard)
{
    // A reset clears the bus and is reported by the next command
    phase = ScsiPhase::BUS_FREE;
    busy = false;
    unitAttention = true;

    if (hard) for (auto &c : cmdCount) c = 0;
}

void
ScsiDisk::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        os << tab("SCSI ID");
        os << dec(objid) << std::endl;
        os << tab("Present");
        os << bol(isPresent()) << std::endl;

        if (isPresent()) {

            auto &l = getLayout();

            os << tab("Blocks");
            os << dec(l.blocks) << std::endl;
            os << tab("Virtual RDB");
            os << (l.rdbBlocks() ? std::to_string(l.rdbBlocks()) + " blocks" : "No") << std::endl;
        }

        os << tab("Phase");
        os << ScsiPhaseEnum::key(phase) << std::endl;
        os << tab("Last CDB");
        for (isize i = 0; i < std::max(cdbLen, isize(6)); i++) os << hex(cdb[i]) << " ";
        os << std::endl;
        os << tab("Status");
        os << hex(status) << std::endl;
        os << tab("Sense key / ASC");
        os << hex(senseKey) << " / " << hex(asc) << std::endl;
        os << tab("Unit attention");
        os << bol(unitAttention) << std::endl;
    }

    if (category == Category::Stats) {

        for (isize i = 0; i < 256; i++) {

            if (cmdCount[i]) {
                os << tab("Command " + std::to_string(i));
                os << dec(cmdCount[i]) << std::endl;
            }
        }
    }
}

HardDrive &
ScsiDisk::drive() const
{
    return *hd[objid];
}

bool
ScsiDisk::isPresent() const
{
    auto &d = drive();

    return
    amiga.hdcon[objid]->isNative() &&
    d.isConnected() &&
    d.hasDisk() &&
    getLayout().blocks > 0;
}

const NativeLayout &
ScsiDisk::getLayout() const
{
    auto &d = drive();
    auto emulation = amiga.hdcon[objid]->getConfig().rdbEmulation;

    // Rebuild the layout if it no longer matches the drive
    if (!layout.matches(d, emulation)) {

        // Name the partition like the Zorro controller does
        isize first = 0;
        for (isize i = 0; i < objid; i++) first += hd[i]->numPartitions();

        layout.build(d, emulation, "DH" + std::to_string(first));

        if (layout.rdbBlocks()) {
            logmsg(LOG_SDM, "ID %ld: Virtual RDB with %lld blocks\n",
                   long(objid), (long long)layout.rdbBlocks());
        }
    }

    return layout;
}

bool
ScsiDisk::select(bool atn)
{
    if (!isPresent()) return false;

    lun = 0;
    identified = false;
    msgOutLen = 0;
    msgInLen = msgInPos = 0;
    cdbLen = cdbPos = 0;
    bufLen = bufPos = 0;
    remaining = 0;
    discard = formatHeader = false;
    busy = false;

    resume = ScsiPhase::COMMAND;
    phase = atn ? ScsiPhase::MSG_OUT : ScsiPhase::COMMAND;

    return true;
}

void
ScsiDisk::busFree()
{
    phase = ScsiPhase::BUS_FREE;
    busy = false;
}

void
ScsiDisk::busReset()
{
    busFree();
    unitAttention = true;
}

u8
ScsiDisk::read() const
{
    switch (phase) {

        case ScsiPhase::DATA_IN:    return buffer[bufPos];
        case ScsiPhase::STATUS:     return status;
        case ScsiPhase::MSG_IN:     return msgIn[msgInPos];

        default:
            return 0xFF;
    }
}

void
ScsiDisk::ack(bool atn)
{
    switch (phase) {

        case ScsiPhase::DATA_IN:

            if (++bufPos == bufLen) {
                if (remaining) fillBuffer(); else good();
            }
            break;

        case ScsiPhase::STATUS:
        {
            u8 msg[] = { SCSI_MSG_COMMAND_COMPLETE };
            queueMessage(msg, 1);
            resume = ScsiPhase::BUS_FREE;
            phase = ScsiPhase::MSG_IN;
            break;
        }
        case ScsiPhase::MSG_IN:

            if (++msgInPos == msgInLen) {

                msgInLen = msgInPos = 0;
                phase = resume;
            }
            break;

        default:
            return;
    }

    if (phase != ScsiPhase::BUS_FREE) enter(phase, atn);
}

void
ScsiDisk::write(u8 value, bool atn)
{
    switch (phase) {

        case ScsiPhase::MSG_OUT:
        {
            if (msgOutLen < isize(sizeof(msgOut))) msgOut[msgOutLen++] = value;

            // Check if the message is complete
            auto first = msgOut[0];
            bool complete =
            first == SCSI_MSG_EXTENDED ? msgOutLen >= 2 && msgOutLen >= std::min(msgOut[1] + 2, 8) :
            first >= 0x20 && first <= 0x2F ? msgOutLen == 2 : true;

            // A message ends at the latest when the initiator negates ATN
            if (complete || !atn) {

                processMessage();
                msgOutLen = 0;
            }

            // Leave the message phase when the initiator has nothing more to say
            if (phase == ScsiPhase::MSG_OUT && !atn) {
                phase = msgInLen ? ScsiPhase::MSG_IN : resume;
            }
            break;
        }
        case ScsiPhase::COMMAND:

            if (cdbPos == 0) {

                switch (value >> 5) {

                    case 0:             cdbLen = 6; break;
                    case 1: case 2:     cdbLen = 10; break;
                    case 5:             cdbLen = 12; break;
                    default:            cdbLen = 6; break;
                }
            }
            cdb[cdbPos++] = value;

            if (cdbPos == cdbLen) {
                execute();
                if (phase != ScsiPhase::BUS_FREE) enter(phase, atn);
            }
            break;

        case ScsiPhase::DATA_OUT:

            if (bufPos < isize(sizeof(buffer))) buffer[bufPos] = value;

            if (++bufPos == bufLen) {

                if (!discard) {

                    flushBuffer();

                } else if (formatHeader) {

                    // The header tells the length of the defect list
                    formatHeader = false;
                    receiveData(R16BE(buffer + 2));

                } else {

                    good();
                }
            }
            if (phase != ScsiPhase::BUS_FREE) enter(phase, atn);
            break;

        default:
            break;
    }
}

void
ScsiDisk::enter(ScsiPhase next, bool atn)
{
    if (atn && next != ScsiPhase::MSG_OUT) {

        // The initiator has a message
        resume = next;
        phase = ScsiPhase::MSG_OUT;

    } else {

        phase = next;
    }
}

void
ScsiDisk::processMessage()
{
    auto first = msgOut[0];

    if (first & SCSI_MSG_IDENTIFY) {

        lun = first & 7;
        identified = true;
        return;
    }

    switch (first) {

        case SCSI_MSG_ABORT:

            logmsg(LOG_SDM, "ID %ld: ABORT\n", long(objid));
            busFree();
            break;

        case SCSI_MSG_BUS_DEVICE_RESET:

            logmsg(LOG_SDM, "ID %ld: BUS DEVICE RESET\n", long(objid));
            busReset();
            break;

        case SCSI_MSG_EXTENDED:

            if (msgOutLen == 5 && msgOut[1] == 3 && msgOut[2] == SCSI_EXT_SDTR) {

                // Stay asynchronous (REQ/ACK offset 0)
                u8 msg[] = { SCSI_MSG_EXTENDED, 3, SCSI_EXT_SDTR, msgOut[3], 0 };
                queueMessage(msg, 5);

            } else {

                u8 msg[] = { SCSI_MSG_MESSAGE_REJECT };
                queueMessage(msg, 1);
            }
            break;

        case 0x05: // INITIATOR DETECTED ERROR
        case SCSI_MSG_MESSAGE_REJECT:
        case SCSI_MSG_NOP:
        case 0x09: // MESSAGE PARITY ERROR

            break;

        default:
        {
            logmsg(LOG_SDM, "ID %ld: Rejecting message %02x\n", long(objid), first);
            u8 msg[] = { SCSI_MSG_MESSAGE_REJECT };
            queueMessage(msg, 1);
        }
    }
}

void
ScsiDisk::queueMessage(const u8 *msg, isize len)
{
    for (isize i = 0; i < len && msgInLen < isize(sizeof(msgIn)); i++) {
        msgIn[msgInLen++] = msg[i];
    }
}

void
ScsiDisk::execute()
{
    auto op = cdb[0];

    busy = true;
    discard = false;
    formatHeader = false;
    cmdCount[op]++;

    logmsg(LOG_SDM, "ID %ld: CDB %02x %02x %02x %02x %02x %02x\n",
           long(objid), cdb[0], cdb[1], cdb[2], cdb[3], cdb[4], cdb[5]);

    // Only LUN 0 exists (SCSI-1 initiators pass the LUN in the CDB)
    if ((identified ? lun : cdb[1] >> 5) != 0) {

        if (op == 0x12) {

            u8 data[36] = { 0x7F };
            sendData(data, sizeof(data), cdb[4]);
            return;
        }
        if (op == 0x03) {

            senseKey = SCSI_SENSE_ILLEGAL_REQUEST;
            asc = SCSI_ASC_LUN_NOT_SUPPORTED;
            ascq = 0;
            senseValid = false;
            cmdRequestSense();
            return;
        }
        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_LUN_NOT_SUPPORTED);
        return;
    }

    // Report a reset to the first command that isn't INQUIRY or REQUEST SENSE
    if (unitAttention && op != 0x12 && op != 0x03) {

        unitAttention = false;
        checkCondition(SCSI_SENSE_UNIT_ATTENTION, SCSI_ASC_POWER_ON_RESET);
        return;
    }

    switch (op) {

        case 0x00: // TEST UNIT READY
        case 0x01: // REZERO UNIT
        case 0x0B: // SEEK(6)
        case 0x16: // RESERVE
        case 0x17: // RELEASE
        case 0x1B: // START STOP UNIT
        case 0x2B: // SEEK(10)

            good();
            break;

        case 0x03: // REQUEST SENSE

            cmdRequestSense();
            break;

        case 0x04: // FORMAT UNIT

            // The data is left untouched. A parameter list is received, though.
            if (cdb[1] & 0x10) { receiveData(4); formatHeader = true; } else good();
            break;

        case 0x08: // READ(6)
        {
            isize count = cdb[4] ? cdb[4] : 256;
            cmdRead((cdb[1] & 0x1F) << 16 | cdb[2] << 8 | cdb[3], count);
            break;
        }
        case 0x0A: // WRITE(6)
        {
            isize count = cdb[4] ? cdb[4] : 256;
            cmdWrite((cdb[1] & 0x1F) << 16 | cdb[2] << 8 | cdb[3], count);
            break;
        }
        case 0x12: // INQUIRY

            cmdInquiry();
            break;

        case 0x15: // MODE SELECT(6)

            receiveData(cdb[4]);
            break;

        case 0x1A: // MODE SENSE(6)

            cmdModeSense();
            break;

        case 0x1D: // SEND DIAGNOSTIC

            receiveData(R16BE(cdb + 3));
            break;

        case 0x25: // READ CAPACITY

            cmdReadCapacity();
            break;

        case 0x28: // READ(10)

            cmdRead(R32BE(cdb + 2), R16BE(cdb + 7));
            break;

        case 0x2A: // WRITE(10)

            cmdWrite(R32BE(cdb + 2), R16BE(cdb + 7));
            break;

        case 0x2F: // VERIFY(10)

            cmdVerify(R32BE(cdb + 2), R16BE(cdb + 7));
            break;

        default:

            logmsg(LOG_SDM, "ID %ld: Unsupported command %02x\n", long(objid), op);
            checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_INVALID_OPCODE);
    }
}

void
ScsiDisk::cmdInquiry()
{
    // Vital product data pages are not supported
    if (cdb[1] & 1) {

        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_INVALID_FIELD);
        return;
    }

    auto &hdc = *amiga.hdcon[objid];
    if (hdc.getHdcState() == HdcState::UNDETECTED) hdc.changeHdcState(HdcState::INITIALIZING);

    u8 data[36] = {};

    data[0] = 0x00;     // Direct-access device
    data[2] = 0x02;     // SCSI-2
    data[3] = 0x02;     // Response data format
    data[4] = 31;       // Additional length

    auto copy = [&](isize offset, isize len, const string &s) {
        for (isize i = 0; i < len; i++) data[offset + i] = i < isize(s.size()) ? s[i] : ' ';
    };
    copy(8, 8, drive().getDiskVendor());
    copy(16, 16, drive().getDiskProduct());
    copy(32, 4, drive().getDiskRevision());

    sendData(data, sizeof(data), cdb[4]);
}

void
ScsiDisk::cmdRequestSense()
{
    if (unitAttention) {

        unitAttention = false;
        senseKey = SCSI_SENSE_UNIT_ATTENTION;
        asc = SCSI_ASC_POWER_ON_RESET;
        ascq = 0;
        senseValid = false;
    }

    u8 data[18];
    senseData(data);

    // The sense data is cleared once it has been reported
    senseKey = asc = ascq = 0;
    senseInfo = 0;
    senseValid = false;

    // An allocation length of 0 requests four bytes (SCSI-2, 8.2.14)
    sendData(data, sizeof(data), cdb[4] ? cdb[4] : 4);
}

void
ScsiDisk::cmdModeSense()
{
    auto &l = getLayout();
    bool dbd = cdb[1] & 0x08;
    auto pc = cdb[2] >> 6;
    auto page = cdb[2] & 0x3F;

    // Saved values are not supported
    if (pc == 3) {

        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, 0x39);
        return;
    }
    // Page 0 returns the header and the block descriptor only
    if (page != 0x00 && page != 0x03 && page != 0x04 && page != 0x3F) {

        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_INVALID_FIELD);
        return;
    }

    u8 data[4 + 8 + 24 + 24] = {};
    isize len = 4;

    // Header
    data[2] = drive().hasProtectedDisk() ? 0x80 : 0x00;
    data[3] = dbd ? 0 : 8;

    // Block descriptor
    if (!dbd) {

        auto blocks = u32(std::min(l.blocks, i64(0xFFFFFF)));
        W32BE(data + len, blocks);
        data[len] = 0;
        W32BE(data + len + 4, 512);
        len += 8;
    }

    // Page 3: Format device
    if (page == 0x03 || page == 0x3F) {

        auto p = data + len;
        p[0] = 0x03;
        p[1] = 0x16;
        if (pc != 1) {
            W16BE(p + 2, u16(l.heads));
            W16BE(p + 10, u16(l.sectors));
            W16BE(p + 12, 512);
            W16BE(p + 14, 1);
            p[20] = 0x40;
        }
        len += 24;
    }

    // Page 4: Rigid disk geometry
    if (page == 0x04 || page == 0x3F) {

        auto p = data + len;
        p[0] = 0x04;
        p[1] = 0x16;
        if (pc != 1) {
            auto cyls = u32(l.cylinders);
            p[2] = u8(cyls >> 16); p[3] = u8(cyls >> 8); p[4] = u8(cyls);
            p[5] = u8(l.heads);
            p[6] = u8(cyls >> 16); p[7] = u8(cyls >> 8); p[8] = u8(cyls);
            p[9] = u8(cyls >> 16); p[10] = u8(cyls >> 8); p[11] = u8(cyls);
            p[14] = u8(cyls >> 16); p[15] = u8(cyls >> 8); p[16] = u8(cyls);
            W16BE(p + 20, 3600);
        }
        len += 24;
    }

    data[0] = u8(len - 1);
    sendData(data, len, cdb[4]);
}

void
ScsiDisk::cmdReadCapacity()
{
    auto blocks = getLayout().blocks;

    u8 data[8];
    W32BE(data, u32(std::min(blocks - 1, i64(0xFFFFFFFF))));
    W32BE(data + 4, 512);

    sendData(data, sizeof(data), sizeof(data));
}

bool
ScsiDisk::inRange(i64 lba, isize count) const
{
    return lba >= 0 && lba + count <= getLayout().blocks;
}

void
ScsiDisk::cmdRead(i64 lba, isize count)
{
    if (!inRange(lba, count)) {

        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_LBA_OUT_OF_RANGE);
        return;
    }
    if (count == 0) { good(); return; }

    // Reading beyond the RDB area means that the drive has been mounted
    if (lba >= 16) amiga.hdcon[objid]->changeHdcState(HdcState::READY);

    block = lba;
    remaining = count;
    fillBuffer();
}

void
ScsiDisk::cmdWrite(i64 lba, isize count)
{
    if (!inRange(lba, count)) {

        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_LBA_OUT_OF_RANGE);
        return;
    }
    if (count == 0) { good(); return; }

    // The virtual RDB and write-protected disks are read-only
    if (lba < getLayout().rdbBlocks() || drive().hasProtectedDisk()) {

        logmsg(LOG_SDM, "ID %ld: Write refused (block %lld)\n", long(objid), (long long)lba);
        checkCondition(SCSI_SENSE_DATA_PROTECT, SCSI_ASC_WRITE_PROTECTED);
        return;
    }

    block = lba;
    remaining = count;
    bufLen = std::min(remaining, bufferBlocks) * 512;
    bufPos = 0;
    phase = ScsiPhase::DATA_OUT;
}

void
ScsiDisk::cmdVerify(i64 lba, isize count)
{
    if (!inRange(lba, count)) {

        checkCondition(SCSI_SENSE_ILLEGAL_REQUEST, SCSI_ASC_LBA_OUT_OF_RANGE);
        return;
    }

    // With BYTCHK, the data to compare is received and accepted as is
    if (cdb[1] & 0x02) receiveData(count * 512); else good();
}

void
ScsiDisk::fillBuffer()
{
    auto count = std::min(remaining, bufferBlocks);

    if (getLayout().read(drive(), block, count, buffer) != NativeLayout::Result::OK) {

        checkCondition(SCSI_SENSE_MEDIUM_ERROR, SCSI_ASC_READ_ERROR, u32(block), true);
        return;
    }

    bufLen = count * 512;
    bufPos = 0;
    block += count;
    remaining -= count;
    phase = ScsiPhase::DATA_IN;
}

void
ScsiDisk::flushBuffer()
{
    auto count = bufLen / 512;

    switch (getLayout().write(drive(), block, count, buffer)) {

        case NativeLayout::Result::PROTECTED:

            checkCondition(SCSI_SENSE_DATA_PROTECT, SCSI_ASC_WRITE_PROTECTED, u32(block), true);
            return;

        case NativeLayout::Result::IO_ERROR:

            checkCondition(SCSI_SENSE_MEDIUM_ERROR, SCSI_ASC_WRITE_ERROR, u32(block), true);
            return;

        default:
            break;
    }

    block += count;
    remaining -= count;

    if (remaining) {

        bufLen = std::min(remaining, bufferBlocks) * 512;
        bufPos = 0;

    } else {

        good();
    }
}

void
ScsiDisk::sendData(const u8 *data, isize len, isize allocation)
{
    auto count = std::min(len, allocation);

    if (count == 0) { good(); return; }

    std::memcpy(buffer, data, count);
    bufLen = count;
    bufPos = 0;
    remaining = 0;
    phase = ScsiPhase::DATA_IN;
}

void
ScsiDisk::receiveData(isize len)
{
    if (len == 0) { good(); return; }

    bufLen = len;
    bufPos = 0;
    remaining = 0;
    discard = true;
    phase = ScsiPhase::DATA_OUT;
}

void
ScsiDisk::good()
{
    status = SCSI_STATUS_GOOD;
    phase = ScsiPhase::STATUS;
}

void
ScsiDisk::checkCondition(u8 key, u8 code, u32 info, bool valid)
{
    logmsg(LOG_SDM, "ID %ld: CHECK CONDITION (key %02x, ASC %02x)\n", long(objid), key, code);

    senseKey = key;
    asc = code;
    ascq = 0;
    senseInfo = info;
    senseValid = valid;

    remaining = 0;
    status = SCSI_STATUS_CHECK_CONDITION;
    phase = ScsiPhase::STATUS;
}

void
ScsiDisk::senseData(u8 *dst) const
{
    std::memset(dst, 0, 18);

    dst[0] = senseValid ? 0xF0 : 0x70;
    dst[2] = senseKey;
    W32BE(dst + 3, senseInfo);
    dst[7] = 10;
    dst[12] = asc;
    dst[13] = ascq;
}

}
