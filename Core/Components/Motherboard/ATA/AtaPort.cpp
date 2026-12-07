// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "AtaPort.h"
#include "Amiga.h"
#include "Images/HDF/HDFLayout.h"
#include "utl/io.h"
#include <numeric>

namespace vamiga {

// Time a device stays busy before it starts executing a command
static constexpr Cycle cmdDelay = USEC(100);

// Time a device needs to transfer a block between the medium and its buffer
static constexpr Cycle blockDelay = USEC(100);

// Time a device needs to recover from a software reset
static constexpr Cycle resetDelay = USEC(1000);

void
AtaPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State || category == Category::Registers) {

        os << tab("Selected device");
        os << dec(selected()) << std::endl;
        os << tab("Interrupt line");
        os << bol(irqLine()) << std::endl;
        os << tab("Feature");
        os << hex(feature) << std::endl;
        os << tab("Sector count");
        os << hex(count) << std::endl;
        os << tab("Sector number");
        os << hex(sector) << std::endl;
        os << tab("Cylinder low");
        os << hex(cylLo) << std::endl;
        os << tab("Cylinder high");
        os << hex(cylHi) << std::endl;
        os << tab("Device / Head");
        os << hex(devHead) << std::endl;
        os << tab("Device control");
        os << hex(devCtrl) << std::endl;

        for (isize i = 0; i < 2; i++) {

            auto &d = dev[i];
            os << std::endl;
            os << tab("Device " + std::to_string(i));

            if (!isPresent(i)) { os << "Not connected" << std::endl; continue; }

            auto &l = getLayout(i);
            os << "Hard drive hd" << i << std::endl;
            os << tab("Geometry");
            os << dec(l.cylinders) << " - " << dec(l.heads) << " - " << dec(l.sectors) << std::endl;
            os << tab("Capacity");
            os << dec(l.blocks) << " blocks" << std::endl;
            os << tab("Virtual RDB");
            if (l.rdbBlocks()) os << dec(l.rdbBlocks()) << " blocks" << std::endl;
            else os << "-" << std::endl;
            os << tab("Translation");
            os << dec(d.heads) << " heads, " << dec(d.sectors) << " sectors" << std::endl;
            os << tab("Multiple");
            os << dec(d.multiple) << std::endl;
            os << tab("Status");
            os << hex(d.status) << std::endl;
            os << tab("Error");
            os << hex(d.error) << std::endl;
            os << tab("Command");
            os << hex(d.command) << std::endl;
            os << tab("Phase");
            os << AtaPhaseEnum::key(d.phase) << std::endl;
            os << tab("Interrupt request");
            os << bol(d.intrq) << std::endl;
        }
    }

    if (category == Category::Stats) {

        for (isize i = 0; i < 256; i++) {

            if (cmdCount[i]) {

                os << tab("Command " + hexstr<2>(u8(i)));
                os << dec(cmdCount[i]) << std::endl;
            }
        }
    }
}

void
AtaPort::_didReset(bool hard)
{
    // The reset line of the Amiga resets the drives, too
    devCtrl = 0;
    feature = 0;
    signature();

    for (isize i = 0; i < 2; i++) {

        dev[i] = Device();

        if (isPresent(i)) {

            auto &l = getLayout(i);
            dev[i].status = ATA_STATUS_DRDY | ATA_STATUS_DSC;
            dev[i].error = 0x01;
            dev[i].heads = l.heads;
            dev[i].sectors = l.sectors;
        }
    }

    if (hard) for (auto &c : cmdCount) c = 0;
}

HardDrive &
AtaPort::drive(isize nr) const
{
    assert(nr == 0 || nr == 1);
    return *hd[nr];
}

bool
AtaPort::isPresent(isize nr) const
{
    if (nr != 0 && nr != 1) return false;

    auto &d = drive(nr);

    return
    amiga.hdcon[nr]->isNative() &&
    d.isConnected() &&
    d.hasDisk() &&
    getLayout(nr).blocks > 0;
}

bool
AtaPort::irqLine() const
{
    if (devCtrl & ATA_DEVCTRL_NIEN) return false;

    auto s = selected();
    return dev[s].intrq && isPresent(s);
}

const AtaPort::Layout &
AtaPort::getLayout(isize nr) const
{
    auto &d = drive(nr);
    auto &l = layout[nr];

    // Rebuild the layout if it no longer matches the drive
    if (l.image != d.image.get() ||
        l.emulation != amiga.hdcon[nr]->getConfig().rdbEmulation ||
        l.geometry != d.geometry) {

        buildLayout(nr);
    }

    return l;
}

void
AtaPort::buildLayout(isize nr) const
{
    auto &d = drive(nr);
    auto &l = layout[nr];

    l = Layout();
    l.image = d.image.get();
    l.emulation = amiga.hdcon[nr]->getConfig().rdbEmulation;
    l.geometry = d.geometry;

    // The ATA interface transfers blocks of 512 bytes
    if (!d.image || d.geometry.bsize != 512 || d.ptable.empty()) return;

    auto &g = d.geometry;

    // Choose a CHS geometry within the limits of the ATA interface
    l.heads = g.heads;
    l.sectors = g.sectors;
    if (l.heads < 1 || l.heads > 16 || l.sectors < 1 || l.sectors > 63) {

        l.heads = 16;
        l.sectors = 63;
    }

    i64 rdbBlocks = 0;
    auto part = d.ptable[0];

    if (l.emulation && !d.image->hasRDB()) {

        /* The virtual RDB area spans whole cylinders, both in the geometry of
         * the drive and in the geometry of the partition. Hence, the
         * partition starts at a cylinder boundary on either side.
         */
        i64 driveCyl = l.heads * l.sectors;
        i64 partCyl = i64(part.heads) * i64(part.sectors);
        if (partCyl <= 0) partCyl = driveCyl;

        auto unit = std::lcm(driveCyl, partCyl);
        rdbBlocks = unit * ((2 + unit - 1) / unit);

        // Move the partition behind the RDB area
        part.lowCyl += u32(rdbBlocks / partCyl);
        part.highCyl += u32(rdbBlocks / partCyl);

        // Use the same settings as the Zorro controller (see processInit)
        part.numBuffers = std::max(part.numBuffers, u32(30));
        part.maxTransfer = 0x1FE00;
        part.mask = 0xFFFFFFFE;
        part.bootPri = 0;
        part.flags = (d.isBootable() && (part.flags & 1)) ? 1 : 0;

        // Take the DOS type from the boot block, as long as there is one
        auto bootBlock = d.image->byteView(0, 4);
        if (bootBlock[0]) part.dosType = R32BE(bootBlock.data());

        // Name the partition like the Zorro controller does
        isize first = 0;
        for (isize i = 0; i < nr; i++) first += hd[i]->numPartitions();
        auto name = "DH" + std::to_string(first);

        l.blocks = rdbBlocks + g.numBlocks();
        l.cylinders = std::clamp(isize(l.blocks / driveCyl), isize(1), isize(65535));

        GeometryDescriptor disk(l.cylinders, l.heads, l.sectors, 512);
        l.rdb = retro::vault::HDFLayout::makeRDB(disk, rdbBlocks, part, name,
                                                 { d.diskVendor, d.diskProduct, d.diskRevision });

        logmsg(LOG_IDE, "hd%ld: Virtual RDB with %lld blocks\n", long(nr), (long long)rdbBlocks);

    } else {

        l.blocks = g.numBlocks();
        l.cylinders = std::clamp(isize(l.blocks / (l.heads * l.sectors)), isize(1), isize(65535));
    }
}


//
// Accessing registers
//

isize
AtaPort::regNr(u32 offset)
{
    offset &= 0xFFFF;

    // Only the first 16 KB of the bank are decoded
    if (offset >= 0x4000) return -1;

    // Bit 12 selects the control block. Bits 2 to 4 select the register.
    auto nr = isize((offset >> 2) & 7);
    return (offset & 0x1000) ? 8 + nr : nr;
}

u8
AtaPort::spypeek8(isize nr) const
{
    // An empty bus (see IDEController)
    if (!isPresent()) return nr == REG_STATUS || nr == REG_ALTSTAT ? 0x7F : 0xFF;

    auto s = selected();
    auto present = isPresent(s);
    auto &d = dev[s];

    switch (nr) {

        case REG_DATA:      return HI_BYTE(spypeek16(REG_DATA));
        case REG_ERROR:     return present ? d.error : 0;
        case REG_COUNT:     return count;
        case REG_SECTOR:    return sector;
        case REG_CYL_LO:    return cylLo;
        case REG_CYL_HI:    return cylHi;
        case REG_DEVHEAD:   return devHead;
        case REG_STATUS:
        case REG_ALTSTAT:   return present ? d.status : 0;

        default:
            return 0xFF;
    }
}

u16
AtaPort::spypeek16(isize nr) const
{
    if (nr == REG_DATA) {

        if (!isPresent()) return 0xFFFF;

        auto &d = dev[selected()];
        if (d.phase != AtaPhase::DATA_IN || d.index >= d.length) return 0;

        return HI_LO(d.buffer[d.index], d.buffer[d.index + 1]);
    }

    auto value = spypeek8(nr);
    return HI_LO(value, value);
}

u8
AtaPort::peek8(isize nr)
{
    auto result = spypeek8(nr);

    // Reading the status register acknowledges the interrupt
    if (nr == REG_STATUS && isPresent(selected())) setIntrq(selected(), false);

    return result;
}

u16
AtaPort::peek16(isize nr)
{
    if (nr != REG_DATA) {

        auto value = peek8(nr);
        return HI_LO(value, value);
    }

    auto result = spypeek16(nr);
    auto s = selected();
    auto &d = dev[s];

    if (isPresent(s) && d.phase == AtaPhase::DATA_IN) {

        d.index += 2;

        // Check if the host has read the whole block
        if (d.index >= d.length) {

            if (d.remaining) {

                // Fetch the next block
                d.phase = AtaPhase::READING;
                d.status = ATA_STATUS_BSY | ATA_STATUS_DSC;
                schedule(s, blockDelay * std::min(d.blockSize, d.remaining));

            } else {

                // The command is complete
                d.phase = AtaPhase::IDLE;
                d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC;
            }
        }
    }

    return result;
}

void
AtaPort::poke8(isize nr, u8 value)
{
    logmsg(LOG_IDE, "poke8(%ld, %02x)\n", long(nr), value);

    // The device control register is always writable
    if (nr == REG_ALTSTAT) { pokeDevCtrl(value); return; }

    // While the selected device is busy, the command block is not writable
    auto s = selected();
    if (isPresent(s) && (dev[s].status & ATA_STATUS_BSY)) return;

    switch (nr) {

        case REG_ERROR:     feature = value; break;
        case REG_COUNT:     count = value; break;
        case REG_SECTOR:    sector = value; break;
        case REG_CYL_LO:    cylLo = value; break;
        case REG_CYL_HI:    cylHi = value; break;
        case REG_STATUS:    pokeCommand(value); break;

        case REG_DEVHEAD:

            devHead = value;

            // Selecting another device may change the interrupt line
            motherboard.updateAtaIrq();
            break;

        default:
            break;
    }
}

void
AtaPort::poke16(isize nr, u16 value)
{
    if (nr != REG_DATA) { poke8(nr, HI_BYTE(value)); return; }

    auto s = selected();
    auto &d = dev[s];

    if (isPresent(s) && d.phase == AtaPhase::DATA_OUT) {

        d.buffer[d.index] = HI_BYTE(value);
        d.buffer[d.index + 1] = LO_BYTE(value);
        d.index += 2;

        // Check if the host has written the whole block
        if (d.index >= d.length) {

            d.phase = AtaPhase::WRITING;
            d.status = ATA_STATUS_BSY | ATA_STATUS_DSC;
            schedule(s, blockDelay * (d.length / 512));
        }
    }
}

void
AtaPort::pokeCommand(u8 value)
{
    auto s = selected();

    // Commands for a missing device are ignored
    if (!isPresent(s)) return;

    logmsg(LOG_IDE, "Device %ld: Command %02x\n", long(s), value);

    auto &d = dev[s];

    if (d.phase == AtaPhase::RESET) return;

    cmdCount[value]++;

    d.command = value;
    d.error = 0;
    d.index = 0;
    d.length = 0;
    d.phase = AtaPhase::COMMAND;
    d.status = ATA_STATUS_BSY | ATA_STATUS_DSC;
    setIntrq(s, false);

    schedule(s, cmdDelay);
}

void
AtaPort::pokeDevCtrl(u8 value)
{
    auto oldValue = devCtrl;
    devCtrl = value;

    // Entering a software reset
    if (!(oldValue & ATA_DEVCTRL_SRST) && (value & ATA_DEVCTRL_SRST)) {

        for (isize i = 0; i < 2; i++) {

            if (!isPresent(i)) continue;

            dev[i].phase = AtaPhase::RESET;
            dev[i].status = ATA_STATUS_BSY;
            dev[i].intrq = false;
        }
    }

    // Leaving a software reset
    if ((oldValue & ATA_DEVCTRL_SRST) && !(value & ATA_DEVCTRL_SRST)) {

        for (isize i = 0; i < 2; i++) {

            if (isPresent(i) && dev[i].phase == AtaPhase::RESET) schedule(i, resetDelay);
        }
    }

    // nIEN may have changed
    motherboard.updateAtaIrq();
}


//
// Executing commands
//

void
AtaPort::serviceEvent(isize nr)
{
    if (isPresent(nr)) {

        switch (dev[nr].phase) {

            case AtaPhase::COMMAND:     execute(nr); break;
            case AtaPhase::READING:     fetchBlock(nr); break;
            case AtaPhase::WRITING:     storeBlock(nr); break;
            case AtaPhase::RESET:       completeReset(nr); break;

            default:
                break;
        }
    }

    // Let the drive go idle unless something else is pending
    auto pending = nr == 0 ? agnus.hasEvent<SLOT_HD0>() : agnus.hasEvent<SLOT_HD1>();
    if (!pending) drive(nr).scheduleIdleEvent();
}

void
AtaPort::execute(isize nr)
{
    auto &d = dev[nr];
    auto cmd = d.command;

    switch (cmd) {

        case ATA_CMD_IDENTIFY:

            identify(nr);
            return;

        case ATA_CMD_READ:
        case ATA_CMD_READ_NR:
        case ATA_CMD_READ_MULTIPLE:

            startRead(nr);
            return;

        case ATA_CMD_WRITE:
        case ATA_CMD_WRITE_NR:
        case ATA_CMD_WRITE_MULTIPLE:

            startWrite(nr);
            return;

        case ATA_CMD_VERIFY:
        case ATA_CMD_VERIFY_NR:
        {
            auto block = taskBlock(nr);
            auto num = taskCount();

            if (!block || *block + num > getLayout(nr).blocks) {

                abort(nr, ATA_ERROR_IDNF);
                return;
            }
            setTaskBlock(nr, *block + num - 1);
            count = 0;
            complete(nr);
            return;
        }
        case ATA_CMD_INIT_PARAMS:

            if (count == 0) { abort(nr, ATA_ERROR_ABRT); return; }

            d.heads = (devHead & 0x0F) + 1;
            d.sectors = count;
            complete(nr);
            return;

        case ATA_CMD_SET_MULTIPLE:

            if (count > maxMultiple || (count & (count - 1))) {

                abort(nr, ATA_ERROR_ABRT);
                return;
            }
            d.multiple = count;
            complete(nr);
            return;

        case ATA_CMD_DIAGNOSTIC:

            for (isize i = 0; i < 2; i++) {

                if (!isPresent(i)) continue;
                dev[i].error = 0x01;
                dev[i].status = ATA_STATUS_DRDY | ATA_STATUS_DSC;
                dev[i].phase = AtaPhase::IDLE;
            }
            signature();
            setIntrq(nr, true);
            return;

        case ATA_CMD_CHECK_POWER:

            // The drive is always spinning
            count = 0xFF;
            complete(nr);
            return;

        case ATA_CMD_SET_FEATURES:
        case ATA_CMD_FLUSH_CACHE:
        case 0x94: case 0x95: case 0x96: case 0x97: case 0x98: case 0x99:
        case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE6:

            // Accepted without effect
            complete(nr);
            return;

        default:

            // Recalibrate ($1x) and seek ($7x)
            if ((cmd & 0xF0) == ATA_CMD_RECALIBRATE) {

                cylLo = cylHi = 0;
                complete(nr);
                return;
            }
            if ((cmd & 0xF0) == ATA_CMD_SEEK) {

                auto block = taskBlock(nr);
                if (!block || *block >= getLayout(nr).blocks) {

                    abort(nr, ATA_ERROR_IDNF);
                    return;
                }
                complete(nr);
                return;
            }

            logmsg(LOG_IDE, "Device %ld: Unsupported command %02x\n", long(nr), cmd);
            abort(nr, ATA_ERROR_ABRT);
            return;
    }
}

void
AtaPort::identify(isize nr)
{
    auto &d = dev[nr];
    auto &l = getLayout(nr);
    auto &hdr = drive(nr);

    std::memset(d.buffer, 0, 512);

    /* The buffer holds the bytes in the order of the ATA transfer: An even
     * byte is transferred on DD7-0, an odd byte on DD15-8. Hence, a word is
     * stored in little endian format, and the first character of a string
     * pair is stored second (see the comment on the data register).
     */
    auto put = [&](isize word, u16 value) {
        d.buffer[2 * word] = LO_BYTE(value);
        d.buffer[2 * word + 1] = HI_BYTE(value);
    };
    auto put32 = [&](isize word, u32 value) { put(word, LO_WORD(value)); put(word + 1, HI_WORD(value)); };
    auto putString = [&](isize word, isize words, const string &str) {
        for (isize i = 0; i < 2 * words; i++) {
            d.buffer[2 * word + (i ^ 1)] = i < isize(str.size()) ? u8(str[i]) : ' ';
        }
    };

    // Capacity in the current CHS translation
    auto cylinders = std::clamp(isize(l.blocks / std::max(isize(1), d.heads * d.sectors)), isize(0), isize(65535));

    put(0, 0x0040);                                 // Fixed device
    put(1, u16(l.cylinders));                       // Default cylinders
    put(3, u16(l.heads));                           // Default heads
    put(4, u16(512 * l.sectors));                   // Bytes per track (obsolete)
    put(5, 512);                                    // Bytes per sector (obsolete)
    put(6, u16(l.sectors));                         // Default sectors per track
    putString(10, 10, "VAMIGA000" + std::to_string(nr));
    put(20, 3);                                     // Buffer type
    put(21, 512);                                   // Buffer size
    put(22, 4);                                     // ECC bytes
    putString(23, 4, hdr.diskRevision);
    putString(27, 20, hdr.diskVendor + " " + hdr.diskProduct);
    put(47, u16(0x8000 | maxMultiple));             // READ/WRITE MULTIPLE
    put(49, 0x0200);                                // LBA supported
    put(51, 0x0200);                                // PIO timing mode 2
    put(53, 0x0001);                                // Words 54 to 58 are valid
    put(54, u16(cylinders));                        // Current cylinders
    put(55, u16(d.heads));                          // Current heads
    put(56, u16(d.sectors));                        // Current sectors per track
    put32(57, u32(cylinders * d.heads * d.sectors));// Current capacity
    put(59, u16(d.multiple ? 0x0100 | d.multiple : 0));
    put32(60, u32(l.blocks));                       // LBA capacity

    d.index = 0;
    d.length = 512;
    d.remaining = 0;
    d.phase = AtaPhase::DATA_IN;
    d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC | ATA_STATUS_DRQ;
    setIntrq(nr, true);

    // The operating system has detected the drive
    auto &hdc = *amiga.hdcon[nr];
    if (hdc.getHdcState() == HdcState::UNDETECTED) hdc.changeHdcState(HdcState::INITIALIZING);
}

void
AtaPort::startRead(isize nr)
{
    auto &d = dev[nr];
    auto block = taskBlock(nr);
    auto num = taskCount();

    if (!block || *block + num > getLayout(nr).blocks) {

        abort(nr, ATA_ERROR_IDNF);
        return;
    }
    if (d.command == ATA_CMD_READ_MULTIPLE && d.multiple == 0) {

        abort(nr, ATA_ERROR_ABRT);
        return;
    }

    d.block = *block;
    d.remaining = num;
    d.blockSize = d.command == ATA_CMD_READ_MULTIPLE ? d.multiple : 1;

    /* The Rigid Disk Block lies within the first 16 blocks (RDB_LOCATION_LIMIT
     * in devices/hardblocks.h). A read beyond means that a file system has
     * taken over the drive.
     */
    if (d.block >= 16) amiga.hdcon[nr]->changeHdcState(HdcState::READY);

    fetchBlock(nr);
}

void
AtaPort::startWrite(isize nr)
{
    auto &d = dev[nr];
    auto block = taskBlock(nr);
    auto num = taskCount();

    if (!block || *block + num > getLayout(nr).blocks) {

        abort(nr, ATA_ERROR_IDNF);
        return;
    }
    if (d.command == ATA_CMD_WRITE_MULTIPLE && d.multiple == 0) {

        abort(nr, ATA_ERROR_ABRT);
        return;
    }

    d.block = *block;
    d.remaining = num;
    d.blockSize = d.command == ATA_CMD_WRITE_MULTIPLE ? d.multiple : 1;

    // Request the first block from the host (without an interrupt)
    d.index = 0;
    d.length = std::min(d.blockSize, d.remaining) * 512;
    d.phase = AtaPhase::DATA_OUT;
    d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC | ATA_STATUS_DRQ;
}

void
AtaPort::fetchBlock(isize nr)
{
    auto &d = dev[nr];
    auto num = std::min(d.blockSize, d.remaining);

    if (auto error = readBlocks(nr, d.block, num, d.buffer); error) {

        setTaskBlock(nr, d.block);
        abort(nr, error);
        return;
    }

    setTaskBlock(nr, d.block + num - 1);
    d.block += num;
    d.remaining -= num;
    count = u8(d.remaining);

    // Hand the block over to the host
    d.index = 0;
    d.length = num * 512;
    d.phase = AtaPhase::DATA_IN;
    d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC | ATA_STATUS_DRQ;
    setIntrq(nr, true);
}

void
AtaPort::storeBlock(isize nr)
{
    auto &d = dev[nr];
    auto num = d.length / 512;

    if (auto error = writeBlocks(nr, d.block, num, d.buffer); error) {

        setTaskBlock(nr, d.block);
        abort(nr, error);
        return;
    }

    setTaskBlock(nr, d.block + num - 1);
    d.block += num;
    d.remaining -= num;
    count = u8(d.remaining);

    if (d.remaining) {

        // Request the next block from the host
        d.index = 0;
        d.length = std::min(d.blockSize, d.remaining) * 512;
        d.phase = AtaPhase::DATA_OUT;
        d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC | ATA_STATUS_DRQ;
        setIntrq(nr, true);

    } else {

        complete(nr);
    }
}

void
AtaPort::completeReset(isize nr)
{
    // Wait until the host has released the reset bit
    if (devCtrl & ATA_DEVCTRL_SRST) return;

    auto &d = dev[nr];
    auto &l = getLayout(nr);

    d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC;
    d.error = 0x01;
    d.phase = AtaPhase::IDLE;
    d.multiple = 0;
    d.heads = l.heads;
    d.sectors = l.sectors;

    signature();
}

void
AtaPort::complete(isize nr)
{
    auto &d = dev[nr];

    d.phase = AtaPhase::IDLE;
    d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC;
    setIntrq(nr, true);
}

void
AtaPort::abort(isize nr, u8 error)
{
    logmsg(LOG_IDE, "Device %ld: Command %02x failed (%02x)\n", long(nr), dev[nr].command, error);

    auto &d = dev[nr];

    d.error = error;
    d.phase = AtaPhase::IDLE;
    d.status = ATA_STATUS_DRDY | ATA_STATUS_DSC | ATA_STATUS_ERR;
    setIntrq(nr, true);
}

std::optional<i64>
AtaPort::taskBlock(isize nr) const
{
    if (devHead & ATA_DEVHEAD_LBA) {

        return i64(devHead & 0x0F) << 24 | i64(cylHi) << 16 | i64(cylLo) << 8 | i64(sector);
    }

    auto &d = dev[nr];
    auto c = i64(HI_LO(cylHi, cylLo));
    auto h = i64(devHead & 0x0F);
    auto s = i64(sector);

    if (s == 0 || s > d.sectors || h >= d.heads) return { };

    return (c * d.heads + h) * d.sectors + s - 1;
}

void
AtaPort::setTaskBlock(isize nr, i64 block)
{
    if (devHead & ATA_DEVHEAD_LBA) {

        sector = u8(block);
        cylLo = u8(block >> 8);
        cylHi = u8(block >> 16);
        devHead = u8((devHead & 0xF0) | ((block >> 24) & 0x0F));

    } else {

        auto &d = dev[nr];
        auto c = block / (d.heads * d.sectors);
        auto h = (block / d.sectors) % d.heads;
        auto s = block % d.sectors + 1;

        sector = u8(s);
        cylLo = u8(c);
        cylHi = u8(c >> 8);
        devHead = u8((devHead & 0xF0) | (h & 0x0F));
    }
}

u8
AtaPort::readBlocks(isize nr, i64 block, isize num, u8 *dst)
{
    auto &l = getLayout(nr);

    // Serve the blocks of the virtual RDB
    while (num && block < l.rdbBlocks()) {

        std::memcpy(dst, l.rdb.data() + block * 512, 512);
        block++; num--; dst += 512;
    }

    // Read the remaining blocks from the image
    if (num && drive(nr).loadBlocks(block - l.rdbBlocks(), num, dst)) {

        return ATA_ERROR_UNC;
    }

    return 0;
}

u8
AtaPort::writeBlocks(isize nr, i64 block, isize num, const u8 *src)
{
    auto &l = getLayout(nr);

    // The virtual RDB is read-only
    if (block < l.rdbBlocks()) {

        logmsg(LOG_IDE, "Device %ld: Write into the virtual RDB refused\n", long(nr));
        return ATA_ERROR_ABRT;
    }

    // Write the blocks into the image
    if (auto error = drive(nr).storeBlocks(block - l.rdbBlocks(), num, src); error) {

        return error == TDERR_WRITEPROT ? ATA_ERROR_ABRT : ATA_ERROR_UNC;
    }

    return 0;
}

void
AtaPort::signature()
{
    count = 0x01;
    sector = 0x01;
    cylLo = 0x00;
    cylHi = 0x00;
    devHead = 0x00;
}

void
AtaPort::setIntrq(isize nr, bool value)
{
    if (dev[nr].intrq != value) {

        dev[nr].intrq = value;
        motherboard.updateAtaIrq();
    }
}

void
AtaPort::schedule(isize nr, Cycle delay)
{
    switch (nr) {

        case 0: agnus.scheduleRel <SLOT_HD0> (delay, HDR_ATA); break;
        case 1: agnus.scheduleRel <SLOT_HD1> (delay, HDR_ATA); break;

        default:
            fatalError;
    }
}

}
