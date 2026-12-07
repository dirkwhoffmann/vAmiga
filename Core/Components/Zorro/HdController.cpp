// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "HdController.h"
#include "HdControllerRom.h"
#include "Amiga.h"
#include "HDFFile.h"
#include "FloppyDrive.h"
#include "OSDebugger.h"
#include "OSDescriptors.h"
#include "utl/io.h"

namespace vamiga {

HdController::HdController(Amiga& ref, HardDrive& hdr) : ZorroBoard(ref, hdr.objid), drive(hdr)
{
    info.bind([this] { return cacheInfo(); } );
    metrics.bind([this] { return cacheMetrics(); } );
}

void
HdController::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    ZorroBoard::_dump(category, os);
    
    if (category == Category::Config) {
        
        dumpConfig(os);
    }
    
    if (category == Category::Stats) {

        auto stats = metrics.current();

        for (const auto &i : IoCommandEnum::elements()) {
            
            os << tab(IoCommandEnum::key(i));
            os << stats.cmdCount[long(i)] << std::endl;
        }
    }
}

HdcInfo
HdController::cacheInfo() const
{
    HdcInfo info;

    info.nr        = objid;
    info.pluggedIn = pluggedIn();
    info.native    = isNative();
    info.state     = getHdcState();

    return info;
}

HdcMetrics
HdController::cacheMetrics() const
{
    return _metrics;
}

void
HdController::_didReset(bool hard)
{    
    if (hard) {
        
        // Burn Expansion Rom
        rom.init(exprom, EXPROM_SIZE);
        
        // Make the device name unique
        char dosName[] = "hrddrive?.device"; dosName[8] = char('0' + objid);
        rom.patch("virtualhd.device", dosName);

        // Patch Kickstart Rom (1.2 only)
        mem.patchExpansionLib();

        // Set initial state
        state = pluggedIn() ? BoardState::AUTOCONF : BoardState::SHUTUP;
        resetHdcState();
        
        // Wipe out previously recorded usage information
        _metrics = {};
    }
}

i64
HdController::getOption(Opt option) const
{
    switch (option) {
            
        case Opt::HDC_CONNECT:       return (i64)config.connected;
        case Opt::HDC_MB_LIMIT:      return (i64)config.mbLimit;
        case Opt::HDC_TYPE:          return (i64)config.type;
        case Opt::HDC_RDB_EMULATION: return (i64)config.rdbEmulation;

        default:
            fatalError;
    }
}

void
HdController::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::HDC_CONNECT:
            return;

        case Opt::HDC_MB_LIMIT:

            if (value < 1 || value > 16384) {
                throw CoreError(CoreError::OPT_INV_ARG, "1...16384");
            }
            return;

        case Opt::HDC_TYPE:

            if (!HdcTypeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, HdcTypeEnum::keyList());
            }
            if (HdcType(value) == HdcType::NATIVE && objid > 1) {
                throw CoreError(CoreError::OPT_INV_ARG, "The IDE port connects hd0 and hd1 only");
            }
            if (HdcType(value) != config.type && !isPoweredOff()) {
                throw CoreError(CoreError::OPT_LOCKED);
            }
            return;

        case Opt::HDC_RDB_EMULATION:

            if (bool(value) != config.rdbEmulation && !isPoweredOff()) {
                throw CoreError(CoreError::OPT_LOCKED);
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
HdController::setOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::HDC_CONNECT:

            if (bool(value) != config.connected) {

                if (value) {

                    /* The drive is left as it is. Connecting a controller
                     * used to furnish an empty slot with a blank 10 MB disk
                     * and format it, which put a disk nobody asked for in
                     * front of whatever was about to be attached. An empty
                     * connected drive is a state the controller already
                     * handles (see isConnected() below, which asks for a disk
                     * as well).
                     */
                    config.connected = true;
                    msgQueue.put(Msg::HDC_CONNECT, DriveMsg { i16(objid), true, 0, 0 } );

                } else {

                    config.connected = false;
                    drive.disconnect();
                    msgQueue.put(Msg::HDC_CONNECT, DriveMsg { i16(objid), false, 0, 0 } );
                }
            }
            return;

        case Opt::HDC_MB_LIMIT:

            config.mbLimit = isize(value);
            return;

        case Opt::HDC_TYPE:

            config.type = HdcType(value);
            return;

        case Opt::HDC_RDB_EMULATION:

            config.rdbEmulation = bool(value);
            return;

        default:
            fatalError;
    }
}

bool
HdController::pluggedIn() const
{
    // A drive connected to the IDE port leaves the Zorro board unplugged
    return drive.isConnected() && drive.hasDisk() && !isNative();
}

bool
HdController::isNative() const
{
    return config.type == HdcType::NATIVE && motherboard.hasAta();
}

void
HdController::updateMemSrcTables()
{
    // Only proceed if this board has been configured
    if (baseAddr == 0) return;
    
    // Map in this device
    mem.cpuMemSrc[firstPage()] = MemSrc::ZOR2;
}

bool
HdController::isCompatible(u32 crc32) const
{
    switch (crc32) {
            
        case CRC32_KICK13_34_005_A500:
        case CRC32_KICK13_34_005_A3000:
            
        case CRC32_KICK20_36_028:
        case CRC32_KICK202_36_207_A3000:
        case CRC32_KICK204_37_175_A500:
        case CRC32_KICK204_37_175_A3000:
        case CRC32_KICK205_37_299_A600:
        case CRC32_KICK205_37_300_A600HD:
        case CRC32_KICK205_37_350_A600HD:
            
        case CRC32_KICK30_39_106_A1200:
        case CRC32_KICK30_39_106_A4000:
        case CRC32_KICK31_40_063_A500:
        case CRC32_KICK31_40_068_A1200:
        case CRC32_KICK31_40_068_A3000:
        case CRC32_KICK31_40_068_A4000:
        case CRC32_KICK31_40_070_A4000:
        case CRC32_KICK31_40_070_A4000T:
            return true;
            
        default:
            return false;
    }
}

bool
HdController::isCompatible() const
{
    return isCompatible(mem.romFingerprint());
}

void
HdController::resetHdcState()
{
    hdcState = HdcState::UNDETECTED;
    msgQueue.put(Msg::HDC_STATE, HdcMsg { i16(objid), hdcState });
}

void
HdController::changeHdcState(HdcState newState)
{
    if (hdcState != newState) {
        
        logmsg(LOG_HDR, "Changing state to %s\n", HdcStateEnum::key(newState));
        
        hdcState = newState;
        msgQueue.put(Msg::HDC_STATE, HdcMsg { i16(objid), hdcState });
    }
}

u8
HdController::peek8(u32 addr)
{
    auto result = spypeek8(addr);

    logmsg(LOG_ZOR, "peek8(%06x) = %02x\n", addr, result);
    return result;
}

u16
HdController::peek16(u32 addr)
{
    auto result = spypeek16(addr);

    logmsg(LOG_ZOR, "peek16(%06x) = %04x\n", addr, result);
    return result;
}

namespace {

/* The commands this device understands, as NSCMD_DEVICEQUERY reports them.
 *
 * Zero terminated, and to be kept in step with processCmd: a command listed
 * here must not answer IOERR_NOCMD. The 64-bit commands appear in their NSD
 * form only, which is what a caller that got here through the query expects;
 * the TD64 numbers work just as well, but are not advertised.
 */
const u16 nsdCommandList[] = {

    u16(IoCommand::NSD_DEVICEQUERY),
    u16(IoCommand::RESET),
    u16(IoCommand::READ),
    u16(IoCommand::WRITE),
    u16(IoCommand::UPDATE),
    u16(IoCommand::CLEAR),
    u16(IoCommand::STOP),
    u16(IoCommand::START),
    u16(IoCommand::FLUSH),
    u16(IoCommand::TD_MOTOR),
    u16(IoCommand::TD_SEEK),
    u16(IoCommand::TD_FORMAT),
    u16(IoCommand::TD_REMOVE),
    u16(IoCommand::TD_CHANGENUM),
    u16(IoCommand::TD_CHANGESTATE),
    u16(IoCommand::TD_PROTSTATUS),
    u16(IoCommand::TD_GETDRIVETYPE),
    u16(IoCommand::TD_GETGEOMETRY),
    u16(IoCommand::TD_ADDCHANGEINT),
    u16(IoCommand::TD_REMCHANGEINT),
    u16(IoCommand::NSD_TD_READ64),
    u16(IoCommand::NSD_TD_WRITE64),
    u16(IoCommand::NSD_TD_SEEK64),
    u16(IoCommand::NSD_TD_FORMAT64),
    0
};

}

const u16 *
HdController::nsdCommands()
{
    return nsdCommandList;
}

isize
HdController::nsdCommandCount()
{
    return isize(sizeof(nsdCommandList) / sizeof(u16));
}

isize
HdController::nsdCommandOffset()
{
    // Behind the Rom and the four magic registers (see spypeek16)
    return EXPROM_SIZE + 8;
}

u32
HdController::nsdCommandAddr() const
{
    return baseAddr + initDiagVec() + u32(nsdCommandOffset());
}

u8
HdController::spypeek8(u32 addr) const
{
    isize offset = (isize)(addr & 0xFFFF) - (isize)initDiagVec();
    isize index = offset - nsdCommandOffset();

    // Serve the NSD command list (see nsdCommands)
    if (index >= 0 && index < 2 * nsdCommandCount()) {

        auto entry = nsdCommands()[index / 2];
        return u8(index & 1 ? entry : entry >> 8);
    }

    return offset < rom.size ? rom[offset] : 0;
}

u16
HdController::spypeek16(u32 addr) const
{
    isize offset = (isize)(addr & 0xFFFF) - (isize)initDiagVec();
    
    switch (offset) {
            
        case EXPROM_SIZE:
            
            // Return the number of partitions
            logmsg(LOG_HDR, "Partitions: %td\n", drive.numPartitions());
            return u16(drive.numPartitions());
            
        case EXPROM_SIZE + 2:
            
            // Number of filesystem drivers to add
            logmsg(LOG_HDR, "Filesystem drivers: %td\n", drive.numDrivers());
            return u16(drive.numDrivers());
            
        case EXPROM_SIZE + 4:
            
            // Should auto boot be disabled?
            if (df0.hasDisk() || !drive.isBootable()) {

                logmsg(LOG_HDR, "Disabling auto boot\n");
                return u16(true);
            }
            
            return u16(false);

        case EXPROM_SIZE + 6:
            
            // Number of shared folders (not supported yet)
            logmsg(LOG_HDR, "Shared folders: 0\n");
            return 0;
            
        default:

            // Serve the NSD command list (see nsdCommands)
            if (auto index = offset - nsdCommandOffset();
                index >= 0 && index < 2 * nsdCommandCount()) {

                return nsdCommands()[index / 2];
            }

            // Return Rom code
            return offset < rom.size ? HI_LO(rom[offset], rom[offset + 1]) : 0;
    }
}

void
HdController::poke8(u32 addr, u8 value)
{
    logmsg(LOG_ZOR, "poke8(%06x,%02x)\n", addr, value);
}

void
HdController::poke16(u32 addr, u16 value)
{
    logmsg(LOG_ZOR, "poke16(%06x,%04x)\n", addr, value);
    
    isize offset = (isize)(addr & 0xFFFF) - (isize)initDiagVec();

    switch (offset) {
            
        case EXPROM_SIZE:
            
            pointer = REPLACE_HI_WORD(pointer, value);
            break;
            
        case EXPROM_SIZE + 2:

            pointer = REPLACE_LO_WORD(pointer, value);
            break;

        case EXPROM_SIZE + 4:

            switch (value) {
                    
                case 0xfede: processCmd(pointer); break;
                case 0xfedf: processInit(pointer); break;
                case 0xfee0: processResource(pointer); break;
                case 0xfee1: processInfoReq(pointer); break;
                case 0xfee2: processInitSeg(pointer); break;
                    
                default:
                    logmsg(LOG_WARN, "Invalid value: %x\n", value);
                    break;
            }
            break;

        default:

            logmsg(LOG_WARN, "Invalid addr: %x\n", addr);
            break;
    }
}

void
HdController::processCmd(u32 ptr)
{
    u8 error = 0;
    u32 actual = 0;
    
    // Read the IOStdReq struct from memory
    os::IOStdReq stdReq;
    osDebugger.read(ptr, &stdReq);
    
    // Extract information
    auto cmd = IoCommand(stdReq.io_Command);
    auto offset = i64(stdReq.io_Offset);
    auto length = i64(stdReq.io_Length);
    auto addr = u32(stdReq.io_Data);

    /* The 64-bit commands carry the high half of the offset in io_Actual,
     * which is an output field for every other command. This is the only way
     * a drive beyond 4 GB can be addressed, and TD64 and NSD both do it this
     * way (see IoCommand).
     */
    switch (cmd) {

        case IoCommand::TD_READ64:
        case IoCommand::TD_WRITE64:
        case IoCommand::TD_SEEK64:
        case IoCommand::TD_FORMAT64:
        case IoCommand::NSD_TD_READ64:
        case IoCommand::NSD_TD_WRITE64:
        case IoCommand::NSD_TD_SEEK64:
        case IoCommand::NSD_TD_FORMAT64:

            offset |= i64(stdReq.io_Actual) << 32;
            break;

        default:
            break;
    }
    
    if CONSTEXPR (LOG_HDR != LOG_OFF) {

        [[maybe_unused]] auto unit = mem.spypeek32 <Accessor::CPU> (stdReq.io_Unit + 0x2A);
        [[maybe_unused]] auto blck = offset / 512;
        
        logmsg(LOG_HDR, "%d.%lld: %s\n", unit, (long long)blck, IoCommandEnum::key(cmd));
    }
    
    // Update the usage profile
    if (IoCommandEnum::isValid(cmd)) _metrics.cmdCount[long(cmd)]++;
    
    switch (cmd) {
            
        case IoCommand::READ:
        case IoCommand::TD_READ64:
        case IoCommand::NSD_TD_READ64:

            if (offset) changeHdcState(HdcState::READY);
            
            error = drive.read(offset, length, addr);
            actual = u32(length);
            break;

        case IoCommand::WRITE:
        case IoCommand::TD_FORMAT:
        case IoCommand::TD_WRITE64:
        case IoCommand::TD_FORMAT64:
        case IoCommand::NSD_TD_WRITE64:
        case IoCommand::NSD_TD_FORMAT64:

            error = drive.write(offset, length, addr);
            actual = u32(length);
            break;

        case IoCommand::TD_PROTSTATUS:

            // -1 means protected, 0 means writable
            actual = drive.hasProtectedDisk() ? u32(-1) : 0;
            break;

        case IoCommand::TD_GETDRIVETYPE:

            /* Announce that this device understands the NSD commands. A
             * caller asks this before it trusts the query below.
             */
            actual = DRIVE_NEWSTYLE;
            break;

        case IoCommand::TD_GETGEOMETRY:

            // Describe the drive the way trackdisk.device does
            if (!mem.inRam(addr) || !mem.inRam(u32(addr + DG_SIZE - 1))) {

                logmsg(LOG_HDR, "Invalid RAM location\n");
                error = u8(IOERR_BADADDRESS);

            } else {

                auto &geo = drive.getGeometry();

                /* dg_TotalSectors is a 32-bit field. It cannot describe a
                 * drive of more than 2 TB, which is far beyond what a
                 * geometry can express anyway (see checkCompatibility).
                 */
                auto sectors = std::min(i64(geo.numBlocks()), i64(0xFFFFFFFF));

                mem.patch(addr +  0, u32(geo.bsize));               // dg_SectorSize
                mem.patch(addr +  4, u32(sectors));                 // dg_TotalSectors
                mem.patch(addr +  8, u32(geo.cylinders));           // dg_Cylinders
                mem.patch(addr + 12, u32(geo.heads * geo.sectors)); // dg_CylSectors
                mem.patch(addr + 16, u32(geo.heads));               // dg_Heads
                mem.patch(addr + 20, u32(geo.sectors));             // dg_TrackSectors
                mem.patch(addr + 24, u32(0));                       // dg_BufMemType
                mem.patch(addr + 28, u8(DG_DIRECT_ACCESS));         // dg_DeviceType
                mem.patch(addr + 29, u8(0));                        // dg_Flags
                mem.patch(addr + 30, u16(0));                       // dg_Reserved
                actual = DG_SIZE;
            }
            break;

        case IoCommand::NSD_DEVICEQUERY:

            // Describe the device and point the caller at the command list
            if (!mem.inRam(addr) || !mem.inRam(u32(addr + NSD_QUERY_SIZE - 1))) {

                logmsg(LOG_HDR, "Invalid RAM location\n");
                error = u8(IOERR_BADADDRESS);

            } else {

                mem.patch(addr + 0, u32(0));                        // DevQueryFormat
                mem.patch(addr + 4, NSD_QUERY_SIZE);                // SizeAvailable
                mem.patch(addr + 8, u16(NSDEVTYPE_TRACKDISK));      // DeviceType
                mem.patch(addr + 10, u16(0));                       // DeviceSubType
                mem.patch(addr + 12, nsdCommandAddr());             // SupportedCommands
                actual = NSD_QUERY_SIZE;
            }
            break;

        case IoCommand::RESET:
        case IoCommand::UPDATE:
        case IoCommand::CLEAR:
        case IoCommand::STOP:
        case IoCommand::START:
        case IoCommand::FLUSH:
        case IoCommand::TD_MOTOR:
        case IoCommand::TD_SEEK:
        case IoCommand::TD_SEEK64:
        case IoCommand::NSD_TD_SEEK64:
        case IoCommand::TD_REMOVE:
        case IoCommand::TD_CHANGENUM:
        case IoCommand::TD_CHANGESTATE:
        case IoCommand::TD_ADDCHANGEINT:
        case IoCommand::TD_REMCHANGEINT:
            
            break;
            
        default:
            
            logmsg(LOG_HDR, "Unsupported cmd: %ld (%s)\n", long(cmd), IoCommandEnum::key(cmd));
            error = u8(IOERR_NOCMD);
    }
    
    // Write back the return code
    mem.patch(ptr + IO_ERROR, error);
    
    // On success, report the number of processed bytes
    if (!error) mem.patch(ptr + IO_ACTUAL, actual);
}

void
HdController::processInit(u32 ptr)
{
    logmsg(LOG_HDR, "processInit(%x)\n", ptr);

    auto assignDosName = [&](isize partition) {

        if (objid >= 1) partition += amiga.hd0.numPartitions();
        if (objid >= 2) partition += amiga.hd1.numPartitions();
        if (objid >= 3) partition += amiga.hd2.numPartitions();

        return string("DH") + std::to_string(partition) + (char)0;
    };

    // Keep in check with exprom.asm
    constexpr u16 devn_dosName      = 0x00;  // APTR  Pointer to DOS file handler name
    constexpr u16 devn_unit         = 0x08;  // ULONG Unit number
    constexpr u16 devn_flags        = 0x0C;  // ULONG OpenDevice flags
    constexpr u16 devn_sizeBlock    = 0x14;  // ULONG # longwords in a block
    constexpr u16 devn_secOrg       = 0x18;  // ULONG sector origin -- unused
    constexpr u16 devn_numHeads     = 0x1C;  // ULONG number of surfaces
    constexpr u16 devn_secsPerBlk   = 0x20;  // ULONG secs per logical block
    constexpr u16 devn_blkTrack     = 0x24;  // ULONG secs per track
    constexpr u16 devn_resBlks      = 0x28;  // ULONG reserved blocks -- MUST be at least 1!
    constexpr u16 devn_interleave   = 0x30;  // ULONG interleave
    constexpr u16 devn_lowCyl       = 0x34;  // ULONG lower cylinder
    constexpr u16 devn_upperCyl     = 0x38;  // ULONG upper cylinder
    constexpr u16 devn_numBuffers   = 0x3C;  // ULONG number of buffers
    constexpr u16 devn_memBufType   = 0x40;  // ULONG Type of memory for AmigaDOS buffers
    constexpr u16 devn_transferSize = 0x44;  // LONG  largest transfer size (largest signed #)
    constexpr u16 devn_addMask      = 0x48;  // ULONG address mask
    constexpr u16 devn_bootPrio     = 0x4c;  // ULONG boot priority
    constexpr u16 devn_dName        = 0x50;  // char[4] DOS file handler name
    constexpr u16 devn_bootflags    = 0x54;  // boot flags (not part of DOS packet)
    constexpr u16 devn_segList      = 0x58;  // filesystem segment list (not part of DOS packet)
    
    u32 unit = mem.spypeek32 <Accessor::CPU> (ptr + devn_unit);
    
    if (unit < drive.ptable.size()) {

        logmsg(LOG_HDR, "Initializing partition %d\n", unit);
        changeHdcState(HdcState::INITIALIZING);
        
        // Collect hard drive information
        auto &geometry = drive.geometry;
        auto &part = drive.ptable[unit];
        auto dosName = assignDosName(unit);

        u32 name_ptr = mem.spypeek32 <Accessor::CPU> (ptr + devn_dosName);
        for (usize i = 0; i < dosName.length(); i++) {
            mem.patch(u32(name_ptr + i), u8(dosName[i]));
        }

        u32 segList = 0;
        for (auto &driver : drive.drivers) {
            if (driver.dosType == part.dosType) {
                segList = driver.segList;
                logmsg(LOG_HDR, "Using seglist at BPTR %x\n", segList);
            }
        }
        
        // Experimental (don't boot from empty drives such as the default drive)
        auto bootFlag = part.flags & 1;
        
        if (!drive.isBootable()) {
            
            logmsg(LOG_HDR, "Removing boot flag\n");
            bootFlag = 0;
        }
        
        mem.patch(ptr + devn_flags,         u32(part.flags));
        mem.patch(ptr + devn_sizeBlock,     u32(part.sizeBlock));
        mem.patch(ptr + devn_secOrg,        u32(0));
        mem.patch(ptr + devn_numHeads,      u32(geometry.heads));
        mem.patch(ptr + devn_secsPerBlk,    u32(1));
        mem.patch(ptr + devn_blkTrack,      u32(geometry.sectors));
        mem.patch(ptr + devn_interleave,    u32(0));
        mem.patch(ptr + devn_resBlks,       u32(part.reserved));
        mem.patch(ptr + devn_lowCyl,        u32(part.lowCyl));
        mem.patch(ptr + devn_upperCyl,      u32(part.highCyl));
        mem.patch(ptr + devn_numBuffers,    u32(30));
        mem.patch(ptr + devn_memBufType,    u32(0));
        mem.patch(ptr + devn_transferSize,  u32(0x7FFFFFFF));
        mem.patch(ptr + devn_addMask,       u32(0xFFFFFFFE));
        mem.patch(ptr + devn_bootPrio,      u32(0));
        mem.patch(ptr + devn_dName,         u32(part.dosType));
        mem.patch(ptr + devn_bootflags,     u32(bootFlag)); // u32(part.flags & 1));
        mem.patch(ptr + devn_segList,       u32(segList));
        
        if ((part.dosType & 0xFFFFFFF0) != 0x444f5300) {
            logmsg(LOG_HDR, "Unusual DOS type %x\n", part.dosType);
        }
        
        numPartitions = std::max(isize(unit), numPartitions);

    } else {

        logmsg(LOG_HDR, "Partition %d does not exist\n", unit);
    }
}

void
HdController::processResource(u32 ptr)
{
    logmsg(LOG_HDR, "processResource(%x)\n", ptr);

    // Read the file system resource
    os::FileSysResource fsResource;
    osDebugger.read(ptr, &fsResource);

    // Read file system entries
    std::vector <os::FileSysEntry> entries;
    osDebugger.read(fsResource.fsr_FileSysEntries.lh_Head, entries);

    auto &drivers = drive.drivers;
    
    for (const auto &fse : entries) {
        
        logmsg(LOG_HDR, "Providing %s %s\n",
              OSDebugger::dosTypeStr(fse.fse_DosType).c_str(),
              OSDebugger::dosVersionStr(fse.fse_Version).c_str());
        
        for (auto it = drivers.begin(); it != drivers.end(); ) {

            if CONSTEXPR (HDR_FS_LOAD_ALL) {

                it++;
                continue;
            }

            if (fse.fse_DosType == it->dosType && fse.fse_Version >= it->dosVersion) {
                
                logmsg(LOG_HDR, "Not needed: %s %s\n",
                      OSDebugger::dosTypeStr(it->dosType).c_str(),
                      OSDebugger::dosVersionStr(it->dosVersion).c_str());

                it = drivers.erase(it);

            } else {
                
                it++;
            }
        }
    }
    
    logmsg(LOG_HDR, "Remaining drivers: %zu\n", drivers.size());
}

void
HdController::processInfoReq(u32 ptr)
{
    logmsg(LOG_HDR, "processInfoReq(%x)\n", ptr);
    
    // Keep in sync with exprom.asm
    static constexpr u16 fsinfo_num = 0x00;
    static constexpr u16 fsinfo_dosType = 0x02;
    static constexpr u16 fsinfo_version = 0x06;
    static constexpr u16 fsinfo_numHunks = 0x0a;
    static constexpr u16 fsinfo_hunk = 0x0e;

    try {

        // Read driver number
        u16 num = mem.spypeek16 <Accessor::CPU> (ptr + fsinfo_num);
        logmsg(LOG_HDR, "Requested info for driver %d\n", num);

        if (num >= drive.drivers.size()) {
            throw CoreError(CoreError::HDC_INIT, "Invalid driver number: " + std::to_string(num));
        }
        auto &driver = drive.drivers[num];

        // Read driver
        Buffer<u8> code;
        drive.readDriver(num, code);
        ProgramUnitDescriptor descr(code);
        descr.dump(Category::Sections);
        
        // We accept up to three hunks
        auto numHunks = descr.numHunks();
        if (numHunks == 0 || numHunks > 3) {
            throw CoreError(CoreError::HUNK_CORRUPTED);
        }
        
        // Pass the hunk information back to the driver
        mem.patch(ptr + fsinfo_dosType, u32(driver.dosType));
        mem.patch(ptr + fsinfo_version, u32(driver.dosVersion));
        mem.patch(ptr + fsinfo_numHunks, u32(numHunks));
        for (isize i = 0; i < numHunks; i++) {
            mem.patch(u32(ptr + fsinfo_hunk + 4 * i), descr.hunks[i].memRaw);
        }

    } catch(Error &e) {

        logmsg(LOG_WARN, "processInfoReq: %s\n", e.what());
    }
}

void
HdController::processInitSeg(u32 ptr)
{
    logmsg(LOG_HDR, "processInitSeg(%x)\n", ptr);
    
    static constexpr u16 fsinitseg_hunk = 0x00;
    static constexpr u16 fsinitseg_num = 0x0c;
    
    try {
        
        // Read driver number
        u32 num = mem.spypeek32 <Accessor::CPU> (ptr + fsinitseg_num);
        logmsg(LOG_HDR, "Processing driver %d\n", num);

        if (num >= drive.drivers.size()) {
            throw CoreError(CoreError::HDC_INIT, "Invalid driver number: " + std::to_string(num));
        }

        // Read driver
        Buffer<u8> code;
        drive.readDriver(num, code);
        ProgramUnitDescriptor descr(code);

        // We accept up to three hunks
        auto numHunks = descr.numHunks();
        if (numHunks == 0 || numHunks > 3) {
            throw CoreError(CoreError::HUNK_CORRUPTED);
        }
        
        // Extract pointers to the allocated memory
        std::vector<u32> segPtrs;
        for (isize i = 0; i < numHunks; i++) {
            
            auto segPtrAddr = u32(ptr + fsinitseg_hunk + 4 * i);
            auto segPtr = mem.spypeek32 <Accessor::CPU> (segPtrAddr);
            
            if (segPtr == 0) {
                throw CoreError(CoreError::HDC_INIT, "Memory allocation failed inside AmigaOS");
            }
            logmsg(LOG_HDR, "Allocated memory at %x\n", segPtr);
            segPtrs.push_back(segPtr);
        }
        
        // Build seglist
        for (isize i = 0; i < numHunks; i++) {

            bool last = (i == numHunks - 1);

            for (auto &s : descr.hunks[i].sections) {
                
                if (s.type == HUNK_CODE || s.type == HUNK_DATA) {
                    
                    // Write hunk size
                    mem.patch(segPtrs[i], u32(descr.hunks[i].memSize + 8));

                    // Add a BPTR to the next hunk in the list
                    mem.patch(segPtrs[i] + 4, last ? 0 : (segPtrs[i + 1] + 4) >> 2);

                    // Copy data
                    logmsg(LOG_HDR, "Copying %d bytes from %d\n", s.size, s.offset + 8);
                    mem.patch(segPtrs[i] + 8, code.ptr + s.offset + 8, s.size);
                }
            }
            
            // Apply relocations
            for (auto &s : descr.hunks[i].sections) {
                
                if (s.type == HUNK_RELOC32) {
                    
                    if (s.target >= numHunks) {
                        throw CoreError(CoreError::HDC_INIT, "Invalid relocation target");
                    }
                    logmsg(LOG_HDR, "Relocation target: %td\n", s.target);
                    
                    for (auto &offset : s.relocations) {
                        
                        auto addr = segPtrs[i] + 8 + offset;
                        auto value = mem.spypeek32 <Accessor::CPU> (addr);
                        logmsg(LOG_HDR, "%x: %x -> %x\n",
                              addr, value, value + segPtrs[s.target] + 8);
                        mem.patch(addr, value + segPtrs[s.target] + 8);
                    }
                }
            }
        }
        
        // Remember a BPTR to the seglist
        drive.drivers[num].segList = (segPtrs[0] + 4) >> 2;
        
    } catch(Error &e) {

        logmsg(LOG_WARN, "processInitSeg: %s\n", e.what());
    }
    
    logmsg(LOG_HDR, "processInitSeg completed\n");
}

}
