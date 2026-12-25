// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Amiga.h"
#include "Codecs.h"
#include "Emulator.h"
#include "Option.h"
#include "Media.h"
#include "RVMFile.h"
#include "ImageError.h"
#include "RomFile.h"
#include "Roms/RomManager.h"
#include "utl/chrono.h"
#include "utl/gfx/Images.h"
#include "utl/io.h"
#include <algorithm>
#include <format>

namespace vamiga {

string
Amiga::version()
{
    string result;
    
    result = std::to_string(VER_MAJOR) + "." + std::to_string(VER_MINOR);
    if constexpr (VER_SUBMINOR > 0) result += "." + std::to_string(VER_SUBMINOR);
    if constexpr (VER_BETA > 0) result += 'b' + std::to_string(VER_BETA);
    
    return result;
}

string
Amiga::build()
{
    string db = debugBuild ? " [DEBUG BUILD]" : "";

    return version() + db + " (" + __DATE__ + " " + __TIME__ + ")";
}

string
Amiga::snapshotVersion()
{
    string result;

    result = std::to_string(SNP_MAJOR) + "." + std::to_string(SNP_MINOR);
    if constexpr (SNP_SUBMINOR > 0) result += "." + std::to_string(SNP_SUBMINOR);
    if constexpr (SNP_BETA > 0) result += 'b' + std::to_string(SNP_BETA);

    return result;
}

Amiga::Amiga(class Emulator& ref, isize id) : ConfigurableComponent(ref, id)
{
    subComponents = std::vector<CoreComponent *> {
        
        &host,
        &agnus,
        &audioPort,
        &videoPort,
        &rtc,
        &motherboard,
        &denise,
        &paula,
        &zorro,
        &controlPort1,
        &controlPort2,
        &serialPort,
        &monitor,
        &keyboard,
        &df0,
        &df1,
        &df2,
        &df3,
        &hd0,
        &hd1,
        &hd2,
        &hd3,
        &hd0con,
        &hd1con,
        &hd2con,
        &hd3con,
        &ramExpansion,
        &z3RamExpansion,
        &diagBoard,
        &ciaA,
        &ciaB,
        &mem,
        &cpu,
        &logicAnalyzer,
        &remoteManager,
        &retroShell,
        &rshShell,
        &rpcShell,
        &osDebugger,
        &regressionTester
    };

    info.bind([this] { return cacheInfo(); } );
}

Amiga::~Amiga()
{
    logmsg(LOG_RUN, "Destroying emulator instance\n");
}

string
Amiga::prefix(long level, const std::source_location &loc) const
{
    constexpr isize verbosity = 5;

    std::string result;
    result.reserve(256);

    if (level == LOG_TRACE && verbosity) {

        // Run-ahead prefix
        if (isRunAheadInstance()) {
            result += "[Run-ahead] ";
        }

        // verbosity >= 3: frame & position
        if constexpr (verbosity >= 3) {
            std::format_to(std::back_inserter(result),
                           "[{}] ({:3},{:3}) ",
                           agnus.pos.frame, agnus.pos.v, agnus.pos.h);
        }

        // verbosity >= 4: CPU PC, Copper, IPL
        if constexpr (verbosity >= 4) {
            std::format_to(std::back_inserter(result), "{:06X} ", cpu.getPC0());
            if (agnus.copper.servicing) {
                std::format_to(std::back_inserter(result), "[{:06X}] ", agnus.copper.getCopPC0());
            }
            std::format_to(std::back_inserter(result), "{:02X} ", cpu.getIPL());
        }

        // verbosity >= 5: DMACON, intena, intreq
        if constexpr (verbosity >= 5) {
            u16 dmacon = agnus.dmacon;
            bool dmaen = dmacon & DMAEN;

            // DMACON bitfield characters
            std::format_to(std::back_inserter(result),
                           "{}{}{}{}{}{} ",
                           (dmacon & BPLEN) ? (dmaen ? 'B' : 'b') : '-',
                           (dmacon & COPEN) ? (dmaen ? 'C' : 'c') : '-',
                           (dmacon & BLTEN) ? (dmaen ? 'B' : 'b') : '-',
                           (dmacon & SPREN) ? (dmaen ? 'S' : 's') : '-',
                           (dmacon & DSKEN) ? (dmaen ? 'D' : 'd') : '-',
                           (dmacon & AUDEN) ? (dmaen ? 'A' : 'a') : '-');

            std::format_to(std::back_inserter(result),
                           "{:04X} {:04X} ", paula.intena, paula.intreq);
        }

        return result;

    } else {
        return CoreObject::prefix(level, loc);
    }
}

void
Amiga::_willReset(bool hard)
{
    // If a disk change is in progress, finish it
    df0.serviceDiskChangeEvent <SLOT_DC0> ();
    df1.serviceDiskChangeEvent <SLOT_DC1> ();
    df2.serviceDiskChangeEvent <SLOT_DC2> ();
    df3.serviceDiskChangeEvent <SLOT_DC3> ();
}

void
Amiga::_didReset(bool hard)
{
    if (hard) {

        // On a real Amiga, the beam counters run freely while the CPU is held
        // in reset. When the CPU is released, the beam is therefore at an
        // arbitrary position relative to the CPU. The emulator, in contrast,
        // would always start the CPU at the same beam position, which makes
        // timing coincidences in software (e.g., the PAL/NTSC detection race
        // in Kickstart 1.3) either always or never occur for a given machine
        // configuration. To avoid hitting such a coincidence by default, we
        // let the CPU start a few cycles late.
        
        auto delay = cpu.getConfig().startDelay;
        agnus.execute(CPU_AS_DMA_CYCLES(delay));
        cpu.addWaitStates(CPU_CYCLES(delay));

        // Exclude this delay from the measured CIA activity
        ciaA.cacheMetrics();
        ciaB.cacheMetrics();
    }

    // Schedule initial events
    scheduleNextSnpEvent();
    
    // Clear all runloop flags
    flags = 0;
    
    // Inform the GUI
    if (hard) msgQueue.put(Msg::RESET);
}

i64
Amiga::getOption(Opt option) const
{
    switch (option) {
            
        case Opt::AMIGA_VIDEO_FORMAT:    return (i64)config.type;
        case Opt::AMIGA_WARP_BOOT:       return (i64)config.warpBoot;
        case Opt::AMIGA_WARP_MODE:       return (i64)config.warpMode;
        case Opt::AMIGA_VSYNC:           return (i64)config.vsync;
        case Opt::AMIGA_SPEED_BOOST:     return (i64)config.speedBoost;
        case Opt::AMIGA_RUN_AHEAD:       return (i64)config.runAhead;

        default:
            fatalError;
    }
}

void
Amiga::checkOption(Opt opt, i64 value)
{
    switch (opt) {
            
        case Opt::AMIGA_VIDEO_FORMAT:
            
            if (!TVEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, TVEnum::keyList());
            }
            return;

        case Opt::AMIGA_WARP_BOOT:
            
            return;
            
        case Opt::AMIGA_WARP_MODE:
            
            if (!WarpEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, WarpEnum::keyList());
            }
            return;
            
        case Opt::AMIGA_VSYNC:
            
            return;
            
        case Opt::AMIGA_SPEED_BOOST:
            
            if (value < 50 || value > 200) {
                throw CoreError(CoreError::OPT_INV_ARG, "50...200");
            }
            return;
            
        case Opt::AMIGA_RUN_AHEAD:
            
            if (value < -RUN_BEHIND_FRAMES || value > RUN_AHEAD_FRAMES) {
                throw CoreError(CoreError::OPT_INV_ARG,
                                std::to_string(-RUN_BEHIND_FRAMES) + "..." + std::to_string(RUN_AHEAD_FRAMES));
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
Amiga::resetConfigItems(const Defaults &defaults, isize objid)
{
    ConfigurableComponent::resetConfigItems(defaults, objid);
    shaderSettings.reset();
}

void
Amiga::exportConfig(std::ostream &ss, bool diff, std::vector<Class> exclude) const
{
    ConfigurableComponent::exportConfig(ss, diff, exclude);
    shaderSettings.exportConfig(ss);
}

void
Amiga::setOption(Opt option, i64 value)
{
    switch (option) {
            
        case Opt::AMIGA_VIDEO_FORMAT:
            
            if (TV(value) != config.type) {
                
                config.type = TV(value);
                agnus.setVideoFormat(config.type);
            }
            return;

        case Opt::AMIGA_WARP_BOOT:
            
            config.warpBoot = isize(value);
            return;
            
        case Opt::AMIGA_WARP_MODE:
            
            config.warpMode = Warp(value);
            return;
            
        case Opt::AMIGA_VSYNC:
            
            config.vsync = bool(value);
            return;
            
        case Opt::AMIGA_SPEED_BOOST:
            
            config.speedBoost = isize(value);
            return;
            
        case Opt::AMIGA_RUN_AHEAD:
            
            config.runAhead = isize(value);
            return;

        default:
            fatalError;
    }
}

void
Amiga::loadVm(const fs::path &path, const utl::UUID &snapshot)
{
    using namespace retro::vault;

    // Check everything first, so nothing changes if this fails
    auto newRVM = std::make_unique<RVMFile>(RVMFile::Open, path);
    auto workspace = newRVM->root() / RVMFile::workspaceDir;
    auto &manifest = newRVM->getManifest();

    if (!manifest.isAmiga()) {
        throw Error(0, path.filename().string() + " does not contain an Amiga.");
    }
    if (snapshot && !manifest.lookupSnapshot(snapshot)) {
        throw Error(0, "The requested snapshot could not be found.");
    }

    // Restore the snapshot after the workspace has been loaded
    string epilogue;
    if (snapshot) epilogue = "vm restore " + snapshot.toString() + "\n";

    adoptRVM(std::move(newRVM), "load");
    loadWorkspace(workspace, epilogue);
}

void
Amiga::saveVm()
{
    hibernate(true, false);
}

void
Amiga::hibernate(bool workspace, bool snapshot)
{
    auto &rvm = requireRVM();

    // Move the drives before the snapshot is taken, which records their files
    if (workspace) { hibernateWorkspace(rvm); moveDrivesInto(rvm); }
    if (snapshot) storeSnapshot(rvm, Compressor::LZ4);

    // Inform the GUI
    msgQueue.put(Msg::HIBERNATED);
}

void
Amiga::saveVmAs(const fs::path &path)
{
    using namespace retro::vault;

    auto target = utl::ensureExtension(path, RVMFile::suffix);

    // Check if the target is the current VM
    std::error_code ec;
    if (rvm && fs::exists(target) && fs::equivalent(target, rvm->root(), ec)) {
        saveVm();
        return;
    }

    // Creating an RVM replaces what is stored under its name
    if (fs::exists(target)) throw retro::vault::ImageError(retro::vault::ImageError::VM_EXISTS, target);

    auto newRVM = std::make_unique<RVMFile>(RVMFile::Create, target);

    try {

        auto &manifest = newRVM->getManifest();
        manifest.name = target.stem().string();
        manifest.platform = Platform::AMIGA;

        // Take the media, snapshots and screenshots along
        if (rvm) {
            newRVM->copyMedia(*rvm);
            newRVM->copySnapshots(*rvm);
            newRVM->copyScreenshots(*rvm);
        }
        hibernateWorkspace(*newRVM);

    } catch (...) {

        // Don't leave a half-written RVM behind
        fs::remove_all(newRVM->root(), ec);
        throw;
    }

    // The new RVM is complete. The drives move into it, and it becomes the machine's RVM.
    moveDrivesInto(*newRVM);
    adoptRVM(std::move(newRVM), "saveAs");

    // Inform the GUI
    msgQueue.put(Msg::HIBERNATED);
}

void
Amiga::adoptRVM(std::unique_ptr<retro::vault::RVMFile> newRVM, const string &reason)
{
    rvm = std::move(newRVM);

    // Inform the Hub
    remoteManager.rpcServer.reportRVMSwitch(rvm->root(), rvm->getManifest().uuid.toString(), reason);

    // Inform the GUI
    msgQueue.put(Msg::RVM_CHANGED);
}

void
Amiga::moveDrivesInto(retro::vault::RVMFile &rvm)
{
    using namespace retro::vault;

    moveDiscInto(rvm);

    for (auto *drive : { &hd0, &hd1, &hd2, &hd3 }) {

        // Memory-backed drives have no file
        if (drive->getPath().empty()) continue;

        // The image writeWorkspace() has written (it skips drives it fails on)
        auto file = rvm.root() / RVMFile::workspaceDir / std::format("hd{}.hdf", drive->objid);
        if (!fs::exists(file)) continue;

        try {
            drive->switchTo(file);
        } catch (std::exception &e) {
            logmsg(LOG_HDR, "hd%ld stays on %s: %s\n",
                   long(drive->objid), drive->getPath().string().c_str(), e.what());
        }
    }
}

fs::path
Amiga::relativeTo(const retro::vault::RVMFile &rvm, const fs::path &path)
{
    std::error_code ec1, ec2;
    auto file = fs::weakly_canonical(path, ec1);
    auto root = fs::weakly_canonical(rvm.root(), ec2);
    if (path.empty() || ec1 || ec2) return {};

    auto result = file.lexically_relative(root);
    return result.empty() || *result.begin() == ".." ? fs::path() : result;
}

fs::path
Amiga::locateDisc(retro::vault::RVMFile &target)
{
    using namespace retro::vault;

    auto *disc = motherboard.getDisc();
    if (!disc) return {};

    // Check if the RVM contains the disc already
    auto path = disc->getPath();
    if (!relativeTo(target, path).empty()) return path;

    // If the RVM is a copy of the current one, it contains a copy of the disc
    if (rvm) {
        if (auto rel = relativeTo(*rvm, path); !rel.empty() && fs::exists(target.root() / rel)) {
            return target.root() / rel;
        }
    }

    try {

        target.requireWritable();
        return RVMFile::importDisc(path, target.root() / RVMFile::mediaDir);

    } catch (std::exception &e) {

        logmsg(LOG_WARN, "The disc stays on %s: %s\n", path.string().c_str(), e.what());
        return path;
    }
}

void
Amiga::moveDiscInto(retro::vault::RVMFile &rvm)
{
    auto path = locateDisc(rvm);
    if (path.empty() || path == motherboard.getDisc()->getPath()) return;

    try {
        motherboard.switchDisc(path);
    } catch (std::exception &e) {
        logmsg(LOG_WARN, "The disc can't be read from %s: %s\n", path.string().c_str(), e.what());
    }
}

string
Amiga::snapshotPath(const fs::path &path) const
{
    if (snapshotIntoRVM && rvm) {
        if (auto rel = relativeTo(*rvm, path); !rel.empty()) return rel.generic_string();
    }
    return path.string();
}

fs::path
Amiga::resolveSnapshotPath(const string &path) const
{
    auto result = fs::path(path);
    return result.is_relative() && !result.empty() && rvm ? rvm->root() / result : result;
}

retro::vault::RVMFile &
Amiga::requireRVM()
{
    if (!rvm) throw Error(0, "The machine has not been saved to a virtual machine file.");
    return *rvm;
}

void
Amiga::loadWorkspace(const fs::path &path, const string &epilogue)
{
    std::stringstream ss;
    
    // Set the search path to the workspace directoy
    host.setSearchPath(path);
    
    // Assemble the setup script
    try {
        
        // Power off the amiga to make it configurable
        ss << "\n";
        ss << "try { workspace init }";
        ss << "\n";
        
        // Read the config script
        if (fs::exists(path / "config.retrosh")) {
            
            Script script(path / "config.retrosh");
            script.writeToStream(ss);
        }
        
        // Power on the Amiga with the new configuration
        ss << "\n";
        ss << "try { workspace activate }";

        // Run the epilogue on the loaded machine
        if (!epilogue.empty()) ss << "\n" << epilogue;

    } catch(Error &exc) {
        
        printf("Error: %s\n", exc.what());
        throw;
    }

    /* Execute the setup script. If a shell command has loaded the workspace
     * (e.g., in a script), it runs next, before the remaining commands. These
     * then run on the loaded machine. Prepending reverses the order.
     */
    if (retroShell.isExecuting()) {

        retroShell.asyncExecScript(ss, false);
        retroShell.asyncExec("commander", false);

    } else {

        retroShell.asyncExec("commander");
        retroShell.asyncExecScript(ss);
    }
}

void
Amiga::saveSnapshot(Compressor compressor)
{
    storeSnapshot(requireRVM(), compressor);
}

void
Amiga::setSnapshotLimit(isize limit)
{
    if (limit < 1) throw Error(0, "The snapshot limit must be at least 1.");
    snapshotLimit = limit;
}

void
Amiga::removeSnapshot(const utl::UUID &uuid)
{
    auto &rvm = requireRVM();

    // Refuse before the manifest is touched
    rvm.requireWritable();

    // persist() deletes the files that are no longer referenced
    rvm.getManifest().removeSnapshot(uuid);
    rvm.persist();
    reportRVMChange(rvm, "snapshots");
}

void
Amiga::hibernateWorkspace(retro::vault::RVMFile &rvm)
{
    updateWorkspace(rvm);
    rvm.persist();
    reportRVMChange(rvm, "workspace");
}

utl::UUID
Amiga::storeSnapshot(retro::vault::RVMFile &rvm, Compressor compressor)
{
    auto uuid = updateSnapshot(rvm, compressor);
    rvm.persist();
    reportRVMChange(rvm, "snapshot", uuid);
    msgQueue.put(Msg::SNAPSHOT_SAVED);

    return uuid;
}

void
Amiga::updateWorkspace(retro::vault::RVMFile &rvm)
{
    using namespace retro::vault;

    // Refuse before old files are removed
    rvm.requireWritable();

    /* No need to clear the folder. writeWorkspace() removes old files itself,
     * but spares the images the hard drives are sitting on.
     */
    writeWorkspace(rvm);

    // The preview image has been written along with the workspace
    rvm.getManifest().screenshot = "preview.png";
}

utl::UUID
Amiga::updateSnapshot(retro::vault::RVMFile &rvm, Compressor compressor)
{
    using namespace retro::vault;

    // Refuse before files are written
    rvm.requireWritable();

    /* Bring the snapshot folder into being. Nothing else creates it, and the
     * first snapshot of an RVM is exactly the case where it is not there yet.
     */
    auto folder = rvm.root() / RVMFile::snapshotDir;
    fs::create_directories(folder);

    SnapshotInfo info {};
    info.version    = snapshotVersion();
    info.platform   = Platform::AMIGA;
    info.created    = time(nullptr);
    info.modified   = info.created;

    // Give the files a unique name
    const auto name = utl::UUID::v4().toString();
    info.screenshot = fs::path(name + ".png");
    info.binary     = fs::path(name + ".vasnap");
    info.uuid       = rvm.snapshotUUID(info.binary);

    // The snapshot refers to the disc. Make sure that it remains available.
    moveDiscInto(rvm);

    // Take the screenshot and the snapshot, both of the same moment
    savePreview(folder / info.screenshot);
    snapshotIntoRVM = true;
    try { Snapshot(*this, compressor).writeToFile(folder / info.binary); } catch (...) {

        snapshotIntoRVM = false;
        throw;
    }
    snapshotIntoRVM = false;

    // Make room by deleting the oldest snapshots (persist() removes their files)
    auto &manifest = rvm.getManifest();
    manifest.appendSnapshot(info);
    manifest.snapshots.shrink(snapshotLimit);

    return info.uuid;
}

void
Amiga::reloadManifest()
{
    if (!rvm) return;

    rvm->readManifest();

    // Inform the GUI (but not the Hub, which has asked for this)
    msgQueue.put(Msg::RVM_UPDATED);
}

void
Amiga::reportRVMChange(const retro::vault::RVMFile &changed,
                           const string &kind, const utl::UUID &uuid)
{
    if (&changed == rvm.get()) {
        remoteManager.rpcServer.reportRVMChange(kind, uuid ? uuid.toString() : "");
        msgQueue.put(Msg::RVM_UPDATED);
    }
}

utl::UUID
Amiga::saveScreenshot(const u8 *data, isize size, const string &extension)
{
    auto &rvm = requireRVM();

    auto info = rvm.addScreenshot(data, size, extension);
    reportRVMChange(rvm, "screenshot", info.uuid);

    return info.uuid;
}

void
Amiga::removeScreenshot(const utl::UUID &uuid)
{
    auto &rvm = requireRVM();

    rvm.removeScreenshot(uuid);
    reportRVMChange(rvm, "screenshot", uuid);
}

void
Amiga::savePreview(const fs::path &path)
{
    // Save the most recent frame, cropped to the largest visible area
    // (no HBLANK, no VBLANK)
    auto pal = agnus.isPAL();
    videoPort.saveTexture(path,
                          8 * HBLANK_CNT, 8 * HPOS_CNT,
                          pal ? PAL::VBLANK_CNT : NTSC::VBLANK_CNT,
                          (pal ? PAL::VPOS_CNT : NTSC::VPOS_CNT) - 1);
}

void
Amiga::writeWorkspace(retro::vault::RVMFile &rvm)
{
    const auto path = rvm.root() / retro::vault::RVMFile::workspaceDir;
    std::stringstream ss, df, hd;

    auto exportADF = [&](FloppyDrive& drive, string name) {
        
        if (drive.hasDisk()) {
            
            string file = name + ".adf";
            
            try {

                auto adf = Codec::makeADF(drive);
                adf->copy(path / file);
                drive.markDiskAsUnmodified();
                
                df << "try { " << name << " insert " << file << " }\n";
                df << "try { " << name << (drive.hasProtectedDisk() ? " protect }\n" : " unprotect }\n");
                
            } catch (...) { }

        } else {
            
            df << "try { " << name << " eject }\n";
        }
    };
    
    auto exportHDF = [&](HardDrive& drive, string name) {
        
        if (drive.hasDisk()) {

            string file = name + ".hdf";

            try {
                
                drive.writeToFile(path / file);
                drive.markDiskAsUnmodified();
                                
                hd << "try { " << name << " attach " << file << " }\n";
                hd << "try { " << name << (drive.hasProtectedDisk() ? " protect }\n" : " unprotect }\n");
                
            } catch (...) { }
            
        } else {
            
            hd << "try { " << name << " disconnect }\n";
        }
    };

    auto exportPreview = [&]() { savePreview(path / "preview.png"); };

    // The disc image is stored in the media folder. Older workspaces may contain it, too.
    std::vector<fs::path> discFiles;
    if (auto *disc = motherboard.getDisc()) {
        for (auto &file : disc->getFiles()) discFiles.push_back(fs::weakly_canonical(file));
    }

    // Checks whether a file belongs to the inserted disc or is a folder containing it
    auto isDiscFile = [&](const fs::path &file) {

        auto entry = fs::weakly_canonical(file);
        return std::any_of(discFiles.begin(), discFiles.end(), [&](const fs::path &disc) {
            return std::mismatch(entry.begin(), entry.end(), disc.begin(), disc.end()).first == entry.end();
        });
    };

    auto isLiveDriveImage = [&](const fs::path &file) {

        for (auto *drive : { &hd0, &hd1, &hd2, &hd3 }) {

            if (!drive->hasDisk()) continue;

            std::error_code ec;
            auto own = drive->getPath();
            if (!own.empty() && fs::equivalent(own, file, ec)) return true;
        }
        return false;
    };

    // If a file with the specified name exists, delete it
    if (fs::exists(path) && !fs::is_directory(path)) fs::remove(path);
    
    // Create the directory if necessary
    if (!fs::exists(path)) fs::create_directories(path);
        
    // Remove old files, except the images the hard drives and the disc are sitting on
    std::vector<fs::path> obsolete;
    for (const auto &entry : fs::directory_iterator(path)) {
        if (!isLiveDriveImage(entry.path()) && !isDiscFile(entry.path())) obsolete.push_back(entry.path());
    }
    for (const auto &entry : obsolete) fs::remove_all(entry);
        
    // Prepare the config script
    auto now = std::time(nullptr);
    auto local = utl::Time::local(now);
    ss << "# Workspace setup (" << std::put_time(&local, "%c") << ")\n";
    ss << "# Generated with vAmiga " << Amiga::build() << "\n";
    ss << "\n";

    // Dump the current config
    exportConfig(ss, false, workspaceExclusions);

    /* Export ROMs. They are stored under their checksum and installed by
     * checksum, which lets the config script name the Rom it needs. The Wom
     * is not a Rom: it is RAM the A1000 Boot Rom fills with a Kickstart.
     */
    auto exportRom = [&](u32 crc, const char *kind, auto save) {

        auto file = Memory::romFileName(crc);
        fs::create_directories(path / file.parent_path());
        save(path / file);
        ss << "try { mem load " << kind << " crc=" << std::format("{:08X}", crc) << " }\n";
    };

    ss << "\n# ROMs\n\n";
    if (mem.hasRom()) exportRom(mem.romFingerprint(), "rom", [&](const fs::path &p) { mem.saveRom(p); });
    if (mem.hasWom()) { mem.saveWom(path / "wom.bin"); ss << "try { mem load wom wom.bin }\n"; }
    if (mem.hasExt()) exportRom(mem.extFingerprint(), "ext", [&](const fs::path &p) { mem.saveExt(p); });

    // Export floppy disks
    exportADF(df0, "df0");
    exportADF(df1, "df1");
    exportADF(df2, "df2");
    exportADF(df3, "df3");
    
    if (!df.str().empty()) {
        ss << "\n# Floppy disks\n\n";
        ss << df.str();
    }
    
    // Export hard disks
    exportHDF(hd0, "hd0");
    exportHDF(hd1, "hd1");
    exportHDF(hd2, "hd2");
    exportHDF(hd3, "hd3");
    
    if (!hd.str().empty()) {
        ss << "\n# Hard drives\n\n";
        ss << hd.str();
    }

    // Store the location of the disc (relative to the workspace if it is part of the RVM)
    if (motherboard.getDisc()) {

        auto file = fs::weakly_canonical(locateDisc(rvm));
        if (!relativeTo(rvm, file).empty()) file = file.lexically_relative(fs::weakly_canonical(path));

        // A brace group is taken literally. Paths containing braces are quoted instead.
        auto arg = "{" + file.string() + "}";
        if (file.string().find_first_of("{}\\") != string::npos) {

            arg = "\"";
            for (auto c : file.string()) {
                if (c == '"' || c == '{' || c == '}') arg += '\\';
                arg += c;
            }
            arg += "\"";
        }

        ss << "\n# CD-ROM drive\n\n";
        ss << "try { cd0 insert " << arg << " }\n";
    }

    // Add a preview image to the workspace bundle
    try { exportPreview(); } catch (...) { }

    // Write the script into the workspace bundle
    std::ofstream file(path / "config.retrosh");
    file << ss.str();
}

bool
Amiga::isWorkspaceOption(Opt opt)
{
    bool result = false;

    configurableWalk([&](ConfigurableComponent *c) {
        for (auto &o : c->getOptions()) {
            if (o == opt && c->exportsConfig(workspaceExclusions)) result = true;
        }
    });
    return result;
}

void
Amiga::initWorkspace()
{
    /* This function is called at the beginning of a workspace script */

    /* Start from the factory configuration. A workspace script sets all
     * options, except those that did not exist when it was written. These
     * take the values that reproduce the machine of that time. The user's
     * defaults, or what the previous machine used, would not (#1047).
     */
    emulator.revertToFactoryConfig(workspaceExclusions);

    // The script only mentions the disc if there is one
    motherboard.ejectDisc();
}

void
Amiga::activateWorkspace()
{
    /* This function is called at the end of a workspace script */

    emulator.run();
    msgQueue.put(Msg::WORKSPACE_LOADED);
}

i64
Amiga::get(Opt opt, isize objid) const
{
    logmsg(LOG_CNF, "get(%s, %td)\n", OptEnum::key(opt), objid);

    auto target = routeOption(opt, objid);
    if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);
    return target->getOption(opt);
}

void
Amiga::check(Opt opt, i64 value, const std::vector<isize> objids)
{
    if (objids.empty()) {

        for (isize objid = 0;; objid++) {

            auto target = routeOption(opt, objid);
            if (target == nullptr) break;

            logmsg(LOG_CNF, "check(%s, %lld, %td)\n", OptEnum::key(opt), value, objid);
            target->checkOption(opt, value);
        }
    }
    for (auto &objid : objids) {

        logmsg(LOG_CNF, "check(%s, %lld, %td)\n", OptEnum::key(opt), value, objid);

        auto target = routeOption(opt, objid);
        if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);

        target->checkOption(opt, value);
    }
}

void
Amiga::set(Opt opt, i64 value, const std::vector<isize> objids)
{
    /* Validate first: either all targets accept the value or none of them is
     * changed. A rejected value is reported by throwing; for a queued command,
     * the exception is caught in update() and sent to the GUI (Msg::CONFIG with the exception attached).
     */
    check(opt, value, objids);

    if (objids.empty()) {

        for (isize objid = 0;; objid++) {

            auto target = routeOption(opt, objid);
            if (target == nullptr) break;

            logmsg(LOG_CNF, "set(%s, %lld, %td)\n", OptEnum::key(opt), value, objid);
            target->setOption(opt, value);
        }
    }
    for (auto &objid : objids) {

        logmsg(LOG_CNF, "set(%s, %lld, %td)\n", OptEnum::key(opt), value, objid);

        auto target = routeOption(opt, objid);
        if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);

        target->setOption(opt, value);
    }
}

void
Amiga::set(Opt opt, const string &value, const std::vector<isize> objids)
{
    set(opt, OptionParser::parse(opt, value), objids);
}

void
Amiga::set(const string &opt, const string &value, const std::vector<isize> objids)
{
    set(Opt(utl::parseEnum<OptEnum>(opt)), value, objids);
}

OptionList
Amiga::presetOptions(ModelPreset model)
{
    ModelPresetEnum::validate(model);

    /* A model preset sets all options of the Hardware and the Peripherals
     * panel. It leaves all other options untouched, especially the ones owned
     * by the monitor and the profile presets.
     */
    OptionList result = {

        // Memory (the CD32 pulls the unmapped areas to zero)
        { Opt::MEM_RAM_INIT_PATTERN,    (i64)RamInitPattern::ALL_ZEROES },
        { Opt::MEM_UNMAPPING_TYPE,      (i64)(model == ModelPreset::CD32 ?
                                              UnmappedMemory::ALL_ZEROES :
                                              UnmappedMemory::FLOATING) },

        // The CDTV has the Extended Rom at a different location
        { Opt::MEM_EXT_START,           model == ModelPreset::CDTV ? 0xF0 : 0xE0 }
    };

    switch (model) {

        case ModelPreset::A500:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68000 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    0 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::OCS },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::OCS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::NONE },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A500 },
                { Opt::MEM_CHIP_RAM,        512 },
                { Opt::MEM_SLOW_RAM,        512 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::A1000:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68000 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    0 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::OCS_OLD },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::OCS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::NONE },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A1000 },
                { Opt::MEM_CHIP_RAM,        512 },
                { Opt::MEM_SLOW_RAM,        512 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::A2000:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68000 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    0 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::ECS_1MB },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::OCS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::OKI },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A2000B },
                { Opt::MEM_CHIP_RAM,        512 },
                { Opt::MEM_SLOW_RAM,        512 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::A500P:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68000 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    0 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::ECS_2MB },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::ECS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::OKI },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A500P },
                { Opt::MEM_CHIP_RAM,        1024 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::A600:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68000 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    0 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::ECS_2MB },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::ECS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_PLCC },
                { Opt::RTC_MODEL,           (i64)RTCRevision::NONE },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A600 },
                { Opt::MEM_CHIP_RAM,        1024 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::A1200:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68EC020 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    2 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::AGA },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::AGA },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_PLCC },
                { Opt::RTC_MODEL,           (i64)RTCRevision::NONE },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A1200 },
                { Opt::MEM_CHIP_RAM,        2048 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::A3000:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68030 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::M68882 },
                { Opt::CPU_OVERCLOCKING,    4 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::ECS_2MB },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::ECS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::RICOH },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A3000 },
                { Opt::MEM_CHIP_RAM,        1024 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        1024 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   true }
            });
            break;

        case ModelPreset::A4000:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68EC030 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::M68882 },
                { Opt::CPU_OVERCLOCKING,    4 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::AGA },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::AGA },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::RICOH },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::A4000 },
                { Opt::MEM_CHIP_RAM,        2048 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        2048 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::CD32:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68EC020 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    2 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::AGA },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::AGA },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_PLCC },
                { Opt::RTC_MODEL,           (i64)RTCRevision::NONE },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::CD32 },
                { Opt::MEM_CHIP_RAM,        2048 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        case ModelPreset::CDTV:

            result.insert(result.end(), {

                { Opt::CPU_REVISION,        (i64)CPURev::M68000 },
                { Opt::CPU_COPROCESSOR,     (i64)Copro::NONE },
                { Opt::CPU_OVERCLOCKING,    0 },
                { Opt::AGNUS_REVISION,      (i64)AgnusRevision::ECS_1MB },
                { Opt::DENISE_REVISION,     (i64)DeniseRev::OCS },
                { Opt::AMIGA_VIDEO_FORMAT,  (i64)TV::PAL },
                { Opt::CIA_REVISION,        (i64)CIARev::MOS_8520_DIP },
                { Opt::RTC_MODEL,           (i64)RTCRevision::OKI },
                { Opt::MOBO_MODEL,          (i64)MotherboardModel::CDTV },
                { Opt::MEM_CHIP_RAM,        1024 },
                { Opt::MEM_SLOW_RAM,        0 },
                { Opt::MEM_FAST_RAM,        0 },
                { Opt::MEM_MOBO_RAM,        0 },
                { Opt::MEM_Z3_RAM,          0 },
                { Opt::MON_FLICKER_FIXER,   false }
            });
            break;

        default:
            fatalError;
    }

    // Peripherals
    auto floppies =
    model == ModelPreset::CD32 || model == ModelPreset::CDTV ? 0 :
    model == ModelPreset::A500 || model == ModelPreset::A1000 ? 1 : 2;
    auto hardDrives =
    model == ModelPreset::A600 ||
    model == ModelPreset::A3000 ||
    model == ModelPreset::A4000 ? 1 : 0;

    // Connect the hard drives to the built-in port, as long as there is one
    auto hdcType = [model](isize i) {

        switch (model) {

            case ModelPreset::A600:
            case ModelPreset::A1200:
            case ModelPreset::A4000:    return i < 2 ? HdcType::IDE : HdcType::ZORRO;
            case ModelPreset::A3000:    return HdcType::SCSI;

            default:
                return HdcType::ZORRO;
        }
    };

    for (isize i = 0; i < 4; i++) {

        result.insert(result.end(), {

            { Opt::DRIVE_CONNECT,   i < floppies,                   i },
            { Opt::DRIVE_TYPE,      (i64)FloppyDriveType::DD_35,    i },
            { Opt::DRIVE_RPM,       300,                            i },
            { Opt::HDC_CONNECT,     i < hardDrives,                 i },
            { Opt::HDC_TYPE,        (i64)hdcType(i),                i },
            { Opt::HDR_TYPE,        (i64)HardDriveType::GENERIC,    i }
        });
    }
    result.push_back({ Opt::SER_DEVICE, (i64)SerialPortDevice::NONE });

    // The CD32 is shipped with a game pad
    result.push_back({ Opt::JOY_TYPE, (i64)(model == ModelPreset::CD32 ?
                                            JoystickType::CD32_PAD :
                                            JoystickType::STANDARD) });

    return result;
}

OptionList
Amiga::presetOptions(MonitorPreset monitor)
{
    MonitorPresetEnum::validate(monitor);

    /* A monitor preset changes the image options. It leaves the geometry
     * (centering, zoom) untouched, because it reflects the user's personal
     * preference rather than the monitor type. The flicker fixer is owned by
     * the model preset.
     */
    auto crt = monitor == MonitorPreset::CRT;

    return {

        { Opt::MON_PALETTE,             (i64)Palette::COLOR },
        { Opt::MON_GAMMA_IN,            280 },
        { Opt::MON_GAMMA_OUT,           220 },
        { Opt::MON_BRIGHTNESS,          crt ? 60 : 50 },
        { Opt::MON_CONTRAST,            100 },
        { Opt::MON_SATURATION,          50 },
        { Opt::MON_UPSCALER,            (i64)Upscaler::NONE },
        { Opt::MON_ENHANCER,            (i64)Upscaler::NONE },
        { Opt::MON_BLUR,                true },
        { Opt::MON_BLUR_RADIUS,         crt ? 1 : 0 },
        { Opt::MON_BLOOM,               crt },
        { Opt::MON_BLOOM_RADIUS,        200 },
        { Opt::MON_BLOOM_BRIGHTNESS,    200 },
        { Opt::MON_BLOOM_WEIGHT,        100 },
        { Opt::MON_DOTMASK,             (i64)(crt ? Dotmask::BISECTED : Dotmask::NONE) },
        { Opt::MON_DOTMASK_BRIGHTNESS,  550 },
        { Opt::MON_SCANLINES,           (i64)(crt ? Scanlines::SUPERIMPOSE : Scanlines::NONE) },
        { Opt::MON_SCANLINE_BRIGHTNESS, 550 },
        { Opt::MON_SCANLINE_WEIGHT,     110 },
        { Opt::MON_DISALIGNMENT,        0 }
    };
}

OptionList
Amiga::presetOptions(ProfilePreset profile)
{
    ProfilePresetEnum::validate(profile);

    /* A profile preset changes how the emulator behaves. It sets all options
     * of the Compatibility panel, using the accurate settings for gaming, the
     * standard settings by default, and the accelerated settings for
     * productivity. It leaves the hardware untouched.
     */
    auto gaming = profile == ProfilePreset::GAMING;
    auto productivity = profile == ProfilePreset::PRODUCTIVITY;
    auto warp = profile == ProfilePreset::DEFAULT ? Warp::NEVER : Warp::AUTO;
    auto mechanics = productivity ? DriveMechanics::NONE : DriveMechanics::A1010;

    return {

        // Performance
        { Opt::AMIGA_WARP_BOOT,         productivity ? 10 : 0 },
        { Opt::AMIGA_WARP_MODE,         (i64)warp },
        { Opt::AMIGA_VSYNC,             gaming },
        { Opt::AMIGA_SPEED_BOOST,       100 },
        { Opt::AMIGA_RUN_AHEAD,         gaming ? 3 : 0 },
        { Opt::DENISE_FRAME_SKIPPING,   16 },

        // Compatibility
        { Opt::BLITTER_ACCURACY,        productivity ? 0 : 2 },
        { Opt::AGNUS_PTR_DROPS,         true },
        { Opt::CIA_TODBUG,              true },
        { Opt::CIA_ECLOCK_SYNCING,      !productivity },
        { Opt::DC_SPEED,                productivity ? -1 : 1 },
        { Opt::DC_LOCK_DSKSYNC,         false },
        { Opt::DC_AUTO_DSKSYNC,         false },
        { Opt::DRIVE_MECHANICS,         (i64)mechanics },
        { Opt::KBD_ACCURACY,            !productivity },
        { Opt::DENISE_CLX_SPR_SPR,      gaming },
        { Opt::DENISE_CLX_SPR_PLF,      gaming },
        { Opt::DENISE_CLX_PLF_PLF,      gaming },
        { Opt::MEM_SLOW_RAM_DELAY,      true },
        { Opt::MEM_SLOW_RAM_MIRROR,     true },

        // Joystick
        { Opt::JOY_AUTOFIRE,            false },
        { Opt::JOY_AUTOFIRE_BURSTS,     false },
        { Opt::JOY_AUTOFIRE_BULLETS,    3 },
        { Opt::JOY_AUTOFIRE_DELAY,      5 }
    };
}

void
Amiga::set(const OptionList &options)
{
    for (auto &o : options) {

        if (o.id < 0) {
            set(o.option, o.value);
        } else {
            set(o.option, o.value, { o.id });
        }
    }
}

void
Amiga::set(ModelPreset model)
{
    auto options = presetOptions(model);

    // Hardware options can only be changed in power-off state
    emulator.powerOff();
    set(options);
    installShippedRom(model);
    emulator.hardReset();
}

std::vector<u32>
Amiga::shippedRoms(ModelPreset model)
{
    ModelPresetEnum::validate(model);

    // The CDTV and the A500 share the same Kickstart
    if (model == ModelPreset::CDTV) model = ModelPreset::A500;

    // The table lives in RetroVault, so that apps without a core can use it, too
    auto result = retro::vault::RomManager::shippedAmigaRoms(ModelPresetEnum::key(model));
    assert(!result.empty());

    return result;
}

void
Amiga::installShippedRom(ModelPreset model)
{
    auto &manager = retro::vault::RomManager::shared();

    for (auto crc : shippedRoms(model)) {

        auto path = manager.getRomCRC32(crc);
        if (!path) continue;

        try {

            // Loading also removes the extension Rom and sets up the Wom
            RomFile file(*path);
            mem.loadRom(file);

            // Some models need an extension Rom, too
            if (model == ModelPreset::CD32) {
                installExtRom({ CRC32_CD32_EXT_ROM_40_060 });
            }
            if (model == ModelPreset::CDTV) {
                installExtRom({ CRC32_CDTV_EXT_ROM_1_0, CRC32_CDTV_EXT_ROM_2_3, CRC32_CDTV_EXT_ROM_2_7 });
            }
            return;

        } catch (...) {

            // The file is unreadable or has changed since the scan. Try the next one.
        }
    }

    // No Rom is available. Remove the installed one, which belongs to another model.
    mem.deleteRom();
    mem.deleteWom();
    mem.deleteExt();
}

void
Amiga::installExtRom(const std::vector<u32> &crcs)
{
    auto &manager = retro::vault::RomManager::shared();

    for (auto crc : crcs) {

        auto path = manager.getRomCRC32(crc);
        if (!path) continue;

        try {

            RomFile file(*path);
            mem.loadExt(file);
            return;

        } catch (...) {

            // The file is unreadable or has changed since the scan. Try the next one.
        }
    }
}

void
Amiga::set(MonitorPreset monitor)
{
    set(presetOptions(monitor));
}

void
Amiga::set(ProfilePreset profile)
{
    set(presetOptions(profile));
}

Configurable *
Amiga::routeOption(Opt opt, isize objid)
{
    return ConfigurableComponent::routeOption(opt, objid);
}

const Configurable *
Amiga::routeOption(Opt opt, isize objid) const
{
    auto result = const_cast<Amiga *>(this)->routeOption(opt, objid);
    return const_cast<const Configurable *>(result);
}

u64
Amiga::getAutoInspectionMask() const
{
    return agnus.data[SLOT_INS];
}

void 
Amiga::setAutoInspectionMask(u64 mask)
{
    if (mask) {

        agnus.data[SLOT_INS] = mask;
        agnus.serviceINSEvent();

    } else {

        agnus.data[SLOT_INS] = 0;
        agnus.cancel<SLOT_INS>();
    }
}

double
Amiga::nativeRefreshRate() const
{
    switch (config.type) {

        case TV::PAL:   return 50.0;
        case TV::NTSC:  return 60.0;

        default:
            fatalError;
    }
}

i64
Amiga::nativeMasterClockFrequency() const
{
    switch (config.type) {

        case TV::PAL:   return PAL::CLK_FREQUENCY;
        case TV::NTSC:  return NTSC::CLK_FREQUENCY;

        default:
            fatalError;
    }
}

double
Amiga::refreshRate() const
{
    if (config.vsync) {

        return double(host.getOption(Opt::HOST_REFRESH_RATE));

    } else {

        auto boost = config.speedBoost ? config.speedBoost : 100;
        return nativeRefreshRate() * double(boost) / 100.0;
    }
}

i64
Amiga::masterClockFrequency() const
{
    auto boost = config.speedBoost ? config.speedBoost : 100;
    return nativeMasterClockFrequency() * boost / 100;
}

void
Amiga::report(std::ostream &os, isize category) const
{
    _dump(Category(category), os);
}

void
Amiga::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {
        
        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("Refresh rate");
        os << dec(isize(refreshRate())) << " Fps" << std::endl;
        os << tab("Native master clock");
        os << flt(float(nativeMasterClockFrequency()) / float(1000000.0)) << " MHz" << std::endl;
        os << tab("Emulated master clock");
        os << flt(float(masterClockFrequency()) / float(1000000.0)) << " MHz" << std::endl;
        os << tab("Native refresh rate");
        os << flt(nativeRefreshRate()) << " Fps" << std::endl;
        os << tab("Emulated refresh rate");
        os << flt(refreshRate()) << " Fps" << std::endl;
        os << std::endl;

        os << tab("Frame");
        os << dec(agnus.pos.frame) << std::endl;
        os << tab("CPU progress");
        os << dec(cpu.getMasterClock()) << " Master cycles (";
        os << dec(cpu.getCpuClock()) << " CPU cycles)" << std::endl;
        os << tab("Agnus progress");
        os << dec(agnus.clock) << " Master cycles (";
        os << dec(AS_DMA_CYCLES(agnus.clock)) << " DMA cycles)" << std::endl;
        os << tab("CIA A progress");
        os << dec(ciaA.getClock()) << " Master cycles (";
        os << dec(AS_CIA_CYCLES(ciaA.getClock())) << " CIA cycles)" << std::endl;
        os << tab("CIA B progress");
        os << dec(ciaB.getClock()) << " Master cycles (";
        os << dec(AS_CIA_CYCLES(ciaA.getClock())) << " CIA cycles)" << std::endl;
        os << std::endl;
    }

    if (category == Category::Checksums) {

        for (auto &c : subComponents) {

            os << tab(c->objectName());
            os << hex(c->checksum(false))  << "  " << dec(c->size()) << " bytes";
            os << std::endl;

            for (auto &cc : c->subComponents) {

                os << tab(cc->objectName());
                os << hex(cc->checksum(true)) << "  " << dec(cc->size()) << " bytes";
                os << std::endl;
            }
        }
    }
    
    if (category == Category::Current) {

        auto dmacon = agnus.dmacon;
        bool dmaen = dmacon & DMAEN;
        auto intreq = paula.intreq;
        auto intena = (paula.intena & 0x8000) ? paula.intena : 0;
        auto fc = cpu.getFC();
        char empty = '.';

        auto sr = cpu.disass("%f", cpu.getPC0());

        os << std::setfill('0');
        os << "DMACON  INTREQ / INTENA  STATUS REGISTER  IPL FCP" << std::endl;

        os << ((dmacon & BPLEN) ? (dmaen ? 'B' : 'b') : empty);
        os << ((dmacon & COPEN) ? (dmaen ? 'C' : 'c') : empty);
        os << ((dmacon & BLTEN) ? (dmaen ? 'B' : 'b') : empty);
        os << ((dmacon & SPREN) ? (dmaen ? 'S' : 's') : empty);
        os << ((dmacon & DSKEN) ? (dmaen ? 'D' : 'd') : empty);
        os << ((dmacon & AUDEN) ? (dmaen ? 'A' : 'a') : empty);

        os << "  ";
        os << ((intena & 0x4000) ? '1' : '0');
        os << ((intreq & 0x2000) ? ((intena & 0x2000) ? 'E' : 'e') : empty);
        os << ((intreq & 0x1000) ? ((intena & 0x1000) ? 'D' : 'd') : empty);
        os << ((intreq & 0x0800) ? ((intena & 0x0800) ? 'R' : 'r') : empty);
        os << ((intreq & 0x0400) ? ((intena & 0x0400) ? 'A' : 'a') : empty);
        os << ((intreq & 0x0200) ? ((intena & 0x0200) ? 'A' : 'a') : empty);
        os << ((intreq & 0x0100) ? ((intena & 0x0100) ? 'A' : 'a') : empty);
        os << ((intreq & 0x0080) ? ((intena & 0x0080) ? 'A' : 'a') : empty);
        os << ((intreq & 0x0040) ? ((intena & 0x0040) ? 'D' : 'd') : empty);
        os << ((intreq & 0x0020) ? ((intena & 0x0020) ? 'V' : 'v') : empty);
        os << ((intreq & 0x0010) ? ((intena & 0x0010) ? 'C' : 'c') : empty);
        os << ((intreq & 0x0008) ? ((intena & 0x0008) ? 'P' : 'p') : empty);
        os << ((intreq & 0x0004) ? ((intena & 0x0004) ? 'S' : 's') : empty);
        os << ((intreq & 0x0002) ? ((intena & 0x0002) ? 'D' : 'd') : empty);
        os << ((intreq & 0x0001) ? ((intena & 0x0001) ? 'T' : 't') : empty);

        os << "  ";
        os << sr;

        os << " [";
        os << std::right << std::setw(1) << std::dec << isize(cpu.getIPL()) << "]";

        os << " ";
        os << ((fc & 0b100) ? '1' : '0');
        os << ((fc & 0b010) ? '1' : '0');
        os << ((fc & 0b001) ? '1' : '0');
        os << std::endl;
    }
    
    if (category == Category::Trace) {

        std::stringstream ss;
        string line;

        cpu.dumpLogBuffer(os, 8);
        os << "\n";
        dump(Category::Current, ss);
        while(std::getline(ss, line)) { os << "   " << line << '\n'; }
        os << "\n";
        cpu.disassembleRange(os, cpu.getPC0(), 8);
    }
}

void
Amiga::_powerOn()
{
    logmsg(LOG_RUN, "_powerOn\n");

    hardReset();
    msgQueue.put(Msg::POWER, 1);
    remoteManager.rpcServer.reportState();
}

void
Amiga::_powerOff()
{
    logmsg(LOG_RUN, "_powerOff\n");

    hardReset();
    msgQueue.put(Msg::POWER, 0);
    remoteManager.rpcServer.reportState();
}

void
Amiga::_run()
{
    logmsg(LOG_RUN, "_run\n");

    msgQueue.put(Msg::RUN);
    remoteManager.rpcServer.reportState();
}

void
Amiga::_pause()
{
    logmsg(LOG_RUN, "_pause\n");

    remoteManager.gdbServer.breakpointReached();
    msgQueue.put(Msg::PAUSE);
    remoteManager.rpcServer.reportState();
}

void
Amiga::_halt()
{
    logmsg(LOG_RUN, "_halt\n");

    msgQueue.put(Msg::SHUTDOWN);
    remoteManager.rpcServer.reportState();
}

void
Amiga::_warpOn()
{
    logmsg(LOG_RUN, "_warpOn\n");

    msgQueue.put(Msg::WARP, 1);
}

void
Amiga::_warpOff()
{
    logmsg(LOG_RUN, "_warpOff\n");

    msgQueue.put(Msg::WARP, 0);
}

void
Amiga::_trackOn()
{
    logmsg(LOG_RUN, "_trackOn\n");

    msgQueue.put(Msg::TRACK, 1);
}

void
Amiga::_trackOff()
{
    logmsg(LOG_RUN, "_trackOff\n");

    msgQueue.put(Msg::TRACK, 0);
}

void 
Amiga::update(CmdQueue &queue)
{
    Command cmd;
    CmdQueue::Completion completion;

    auto dfn = [&]() -> FloppyDrive& { return *df[cmd.value]; };

    // Process all commands
    while (queue.poll(cmd, completion)) {

        std::exception_ptr error;

        // Every command may change the state, so the run-ahead instance is outdated
        emulator.markAsDirty();

        try {

            switch (cmd.type) {

                case Cmd::CONFIG:

                    set(cmd.config.option, cmd.config.value, { cmd.config.id });
                    break;

                case Cmd::CONFIG_ALL:

                    set(cmd.config.option, cmd.config.value, { });
                    break;

                case Cmd::CONFIG_MODEL:

                    set(ModelPreset(cmd.value));
                    break;

                case Cmd::CONFIG_MONITOR:

                    set(MonitorPreset(cmd.value));
                    break;

                case Cmd::CONFIG_PROFILE:

                    set(ProfilePreset(cmd.value));
                    break;

                case Cmd::NONE:

                    // Does nothing (used as a barrier, see VAmiga::sync())
                    break;

                case Cmd::HARD_RESET:
                case Cmd::SOFT_RESET:
                case Cmd::POWER_ON:
                case Cmd::POWER_OFF:
                case Cmd::RUN:
                case Cmd::PAUSE:
                case Cmd::WARP_ON:
                case Cmd::WARP_OFF:
                case Cmd::TRACK_ON:
                case Cmd::TRACK_OFF:
                case Cmd::STEP_INTO:
                case Cmd::STEP_OVER:
                case Cmd::FINISH_LINE:
                case Cmd::FINISH_FRAME:
                case Cmd::HALT:
                case Cmd::ALARM_ABS:
                case Cmd::ALARM_REL:
                case Cmd::INSPECTION_TARGET:
                case Cmd::HDR_IMPORT:

                    processCommand(cmd);
                    break;

                case Cmd::GUARD_SET_AT:
                case Cmd::GUARD_MOVE_NR:
                case Cmd::GUARD_IGNORE_NR:
                case Cmd::GUARD_REMOVE_NR:
                case Cmd::GUARD_REMOVE_AT:
                case Cmd::GUARD_REMOVE_ALL:
                case Cmd::GUARD_ENABLE_NR:
                case Cmd::GUARD_ENABLE_AT:
                case Cmd::GUARD_ENABLE_ALL:
                case Cmd::GUARD_DISABLE_NR:
                case Cmd::GUARD_DISABLE_AT:
                case Cmd::GUARD_DISABLE_ALL:
                case Cmd::GUARD_TOGGLE_NR:

                    guardList(cmd.guard.list).processCommand(cmd);
                    break;

                case Cmd::KEY_PRESS:
                case Cmd::KEY_RELEASE:
                case Cmd::KEY_RELEASE_ALL:
                case Cmd::KEY_TOGGLE:
                case Cmd::KEY_LOCK:
                case Cmd::KEY_UNLOCK:

                    keyboard.processCommand(cmd);
                    break;

                case Cmd::MOUSE_MOVE_ABS:
                case Cmd::MOUSE_MOVE_REL:
                {
                    auto &port = cmd.coord.port ? controlPort2 : controlPort1;
                    port.processCommand(cmd); break;
                    break;
                }
                case Cmd::MOUSE_BUTTON:
                case Cmd::JOY_EVENT:
                {
                    auto &port = cmd.action.port ? controlPort2 : controlPort1;
                    port.processCommand(cmd); break;
                    break;
                }
                case Cmd::JOY_STATE:
                {
                    auto &port = cmd.joyState.port ? controlPort2 : controlPort1;
                    port.processCommand(cmd);
                    break;
                }
                case Cmd::DSK_TOGGLE_WP:
                case Cmd::DSK_MODIFIED:
                case Cmd::DSK_UNMODIFIED:

                    dfn().processCommand(cmd);
                    break;

                case Cmd::DSK_INSERT:

                    dfn().swapDisk(cmd.str);
                    if (dfn().disk) dfn().disk->setWriteProtection(cmd.value2);
                    break;

                
                case Cmd::KEY_ABORT_TYPING:

                    keyboard.abortTyping();
                    break;

                case Cmd::RSH_PRESS_KEY:

                    retroShell.press(RSKey(cmd.value), cmd.value2);
                    break;

                case Cmd::RSH_PRESS_CHAR:

                    retroShell.press(char(cmd.value));
                    break;

                case Cmd::RSH_PRESS_TEXT:

                    retroShell.press(cmd.str);
                    break;

                case Cmd::CALL:

                    // The sender waits for the function (see Emulator::call)
                    (*reinterpret_cast<const std::function<void()> *>(cmd.value2))();
                    break;

                case Cmd::RSH_EXECUTE:

                    retroShell.exec();
                    rshShell.exec();
                    rpcShell.exec();
                    break;

                case Cmd::FOCUS:

                    cmd.value ? focus() : unfocus();
                    break;

                default:
                    logmsg(LOG_FATAL, "Unhandled command: %s\n", CmdEnum::key(cmd.type));
            }

        } catch (std::exception &e) {

            logmsg(LOG_WARN, "Command: %s Exception: %s\n", CmdEnum::key(cmd.type), e.what());
            error = std::current_exception();

        }

        // Tell the GUI about a configuration request (a sender that waits for
        // the outcome gets the exception from its completion handler instead)
        auto isPreset = cmd.type == Cmd::CONFIG_MODEL ||
                        cmd.type == Cmd::CONFIG_MONITOR ||
                        cmd.type == Cmd::CONFIG_PROFILE;

        if (cmd.type == Cmd::CONFIG || cmd.type == Cmd::CONFIG_ALL || isPreset) {

            ConfigMsg cfg = isPreset ?
                ConfigMsg { .option = -1, .id = -1, .value = cmd.value } :
                ConfigMsg { .option = i32(cmd.config.option),
                            .id = cmd.type == Cmd::CONFIG ? i32(cmd.config.id) : -1,
                            .value = cmd.config.value };

            msgQueue.put(Msg::CONFIG, cfg, "", completion ? nullptr : error);
        }

        // Tell the sender that the command has been carried out
        if (completion) { try { completion(error); } catch (...) { } completion = nullptr; }
    }

    // Inform the GUI about new RetroShell content
    if (retroShell.isDirty) { retroShell.isDirty = false; msgQueue.put(Msg::RSH_UPDATE, 0); }
    if (rshShell.isDirty)   { rshShell.isDirty = false;   msgQueue.put(Msg::RSH_UPDATE, 1); }
    if (rpcShell.isDirty)   { rpcShell.isDirty = false;   msgQueue.put(Msg::RSH_UPDATE, 2); }

    // Update subcomponents
    remoteManager.update();
}

void
Amiga::computeFrame()
{
    while (1) {

        // Emulate the next CPU instruction
        cpu.execute();

        // Check if special action needs to be taken
        if (flags) {

            enum Action { cont, pause, leave } action = cont;
                        
            // Are we requested to synchronize the thread?
            if (flags & RL::SYNC_THREAD) {

                action = leave;
            }

            // Did we reach a soft breakpoint?
            if (flags & RL::SOFTSTOP_REACHED) {

                msgQueue.put(Msg::STEP, "Step completed");
                action = pause;
            }

            // Shall we stop at the end of the current line?
            if (flags & RL::EOL_REACHED) {

                msgQueue.put(Msg::EOL_REACHED, "End of line reached");
                action = pause;
            }
  
            // Shall we stop at the end of the current frame?
            if (flags & RL::EOF_REACHED) {

                msgQueue.put(Msg::EOF_REACHED, "End of frame reached");
                action = pause;
            }

            // Did we reach a breakpoint?
            if (flags & RL::BREAKPOINT_REACHED) {

                auto addr = cpu.debugger.breakpoints.hit->addr;
                msgQueue.put(Msg::BREAKPOINT_REACHED, CpuMsg { addr, 0 },
                             std::format("Breakpoint reached at ${:06X}", addr));
                action = pause;
            }

            // Did we reach a watchpoint?
            if (flags & RL::WATCHPOINT_REACHED) {

                auto addr = cpu.debugger.watchpoints.hit->addr;
                msgQueue.put(Msg::WATCHPOINT_REACHED, CpuMsg { addr, 0 },
                             std::format("Watchpoint reached at ${:06X}", addr));
                action = pause;
            }

            // Did we reach a catchpoint?
            if (flags & RL::CATCHPOINT_REACHED) {

                auto vector = u8(cpu.debugger.catchpoints.hit->addr);
                auto pc = cpu.getPC0();
                msgQueue.put(Msg::CATCHPOINT_REACHED, CpuMsg { pc, vector },
                             std::format("Exception vector {} caught at ${:06X}", int(vector), pc));
                action = pause;
            }

            // Did we reach a software trap?
            if (flags & RL::SWTRAP_REACHED) {

                auto pc = cpu.getPC0();
                msgQueue.put(Msg::SWTRAP_REACHED, CpuMsg { pc, 0 },
                             std::format("Software trap reached at ${:06X}", pc));
                action = pause;
            }

            // Did we reach a beam trap?
            if (flags & RL::BEAMTRAP_REACHED) {

                auto v = agnus.debugger.beamtraps.hitV;
                auto h = agnus.debugger.beamtraps.hitH;
                msgQueue.put(Msg::BEAMTRAP_REACHED, BeamMsg { v, h },
                             std::format("Beam trap reached at ({},{})", v, h));
                action = pause;
            }

            // Did we reach a Copper breakpoint?
            if (flags & RL::COPPERBP_REACHED) {

                auto addr = agnus.copper.debugger.breakpoints.hit()->addr;
                msgQueue.put(Msg::COPPERBP_REACHED, CpuMsg { addr, 0 },
                             std::format("Copper breakpoint reached at ${:06X}", addr));
                action = pause;
            }

            // Did we reach a Copper watchpoint?
            if (flags & RL::COPPERWP_REACHED) {

                auto addr = agnus.copper.debugger.watchpoints.hit()->addr;
                msgQueue.put(Msg::COPPERWP_REACHED, CpuMsg { addr, 0 },
                             std::format("Copper watchpoint reached at ${:06X}", addr));
                action = pause;
            }

            // Are we requested to pause the emulator?
            if (flags & RL::STOP) {

                msgQueue.put(Msg::STOP, "Stopped by the debugger");
                action = pause;
            }
            
            flags = 0;
            
            if (action == pause) { throw StateChangeException(i64(ExecState::PAUSED)); }
            if (action == leave) { break; }
        }
    }
}

void
Amiga::fastForward(isize frames)
{
    auto target = agnus.pos.frame + frames;

    // Execute until the target frame has been reached
    while (agnus.pos.frame < target) computeFrame();
}

/*
void
Amiga::cacheInfo(AmigaInfo &result) const
{
    result = cacheInfo();
}
*/

AmigaInfo
Amiga::cacheInfo() const
{
    AmigaInfo info;

    info.cpuClock = cpu.getMasterClock();
    info.dmaClock = agnus.clock;
    info.ciaAClock = ciaA.getClock();
    info.ciaBClock = ciaB.getClock();
    info.frame = agnus.pos.frame;
    info.vpos = agnus.pos.v;
    info.hpos = agnus.pos.h;

    return info;
}

void
Amiga::setFlag(u32 flag)
{
    assert(isEmulatorThread());
    flags |= flag;
}

void
Amiga::clearFlag(u32 flag)
{
    assert(isEmulatorThread());
    flags &= ~flag;
}

unique_ptr<Snapshot>
Amiga::takeSnapshot(Compressor compressor)
{
    // Take the snapshot
    auto result = make_unique<Snapshot>(*this);

    // Compress the snapshot if requested
    result->compress(compressor);

    return result;
}

void
Amiga::scheduleSnapshot(Compressor compressor, isize delay, bool repeat)
{
    // The payload has 16 bits for the delay
    delay = std::clamp(delay, isize(1), isize(0xFFFF));

    i64 payload = (i64)compressor << 24 | repeat << 16 | delay;
    agnus.scheduleRel<SLOT_SNP>(Amiga::sec(double(delay)), SNP_TAKE, payload);
}

void
Amiga::cancelScheduledSnapshots()
{
    agnus.cancel<SLOT_SNP>();
}

void
Amiga::serviceSnpEvent(EventID eventId)
{
    // Ignore the run-ahead instance
    if (objid != 0) { agnus.cancel<SLOT_SNP>(); return; }

    // Snapshots are saved into the machine's RVM. Without one, this one is skipped.
    if (rvm) {

        try {

            storeSnapshot(*rvm, Compressor(agnus.data[SLOT_SNP] >> 24));

        } catch (...) {

            // Stop here instead of failing again and again
            msgQueue.put(Msg::SNAPSHOT_SAVED, std::current_exception());
            cancelScheduledSnapshots();
            return;
        }
    }

    // Schedule the next event
    scheduleNextSnpEvent();
}

void
Amiga::scheduleNextSnpEvent()
{
    auto repeat = bool(agnus.data[SLOT_SNP] >> 16 & 0xFF);
    auto delay = double(agnus.data[SLOT_SNP] & 0xFFFF);

    if (repeat) {
        agnus.scheduleRel<SLOT_SNP>(Amiga::sec(delay), SNP_TAKE, agnus.data[SLOT_SNP]);
    } else {
        agnus.cancel<SLOT_SNP>();
    }
}

void
Amiga::loadSnapshot(const fs::path &path)
{
    try {

        loadSnapshot(Snapshot(path));

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::SNAPSHOT_RESTORED, std::current_exception());
        throw;
    }
}

void
Amiga::loadSnapshot(const utl::UUID &uuid)
{
    fs::path path;

    try {

        auto &rvm = requireRVM();

        auto *info = rvm.getManifest().lookupSnapshot(uuid);
        if (!info) throw Error(0, "The requested snapshot could not be found.");

        path = rvm.root() / retro::vault::RVMFile::snapshotDir / info->binary;

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::SNAPSHOT_RESTORED, std::current_exception());
        throw;
    }

    loadSnapshot(path);
}

void
Amiga::loadSnapshot(const Snapshot &snapshot)
{
    // Make a copy so we can modify the snapshot
    Snapshot snap(snapshot);
    
    // Uncompress the snapshot
    snap.uncompress();
    
    try {

        // Restore the saved state (may throw)
        loadState(snap.getData() + sizeof(SnapshotHeader));

    } catch (...) {

        /* If we reach this point, the emulator has been put into an
         * inconsistent state due to corrupted snapshot data. We cannot
         * continue emulation, because it would likely crash the
         * application. Because we cannot revert to the old state either,
         * we perform a hard reset to eliminate the inconsistency.
         */
        emulator.put(Command(Cmd::HARD_RESET));
        throw;
    }
    
    // Inform the GUI
    msgQueue.put(Msg::SNAPSHOT_RESTORED);
    msgQueue.put(Msg::VIDEO_FORMAT, agnus.isPAL() ? (i64)TV::PAL : (i64)TV::NTSC);
}

void
Amiga::saveSnapshot(const fs::path &path, Compressor compressor)
{
    Snapshot(*this, compressor).writeToFile(path);
}

GuardList &
Amiga::guardList(GuardType type)
{
    switch (type) {

        case GuardType::BREAKPOINT:      return cpu.breakpoints;
        case GuardType::WATCHPOINT:      return cpu.watchpoints;
        case GuardType::CATCHPOINT:      return cpu.catchpoints;
        case GuardType::COPPER_BREAKPOINT:   return agnus.copper.debugger.breakpoints;
        case GuardType::COPPER_WATCHPOINT:   return agnus.copper.debugger.watchpoints;
        case GuardType::BEAMTRAP:            return agnus.debugger.beamtraps;

        default:
            fatalError;
    }
}

void
Amiga::processCommand(const Command &cmd)
{
    switch (cmd.type) {

        case Cmd::ALARM_ABS:

            setAlarmAbs(cmd.alarm.cycle, cmd.alarm.value);
            break;

        case Cmd::ALARM_REL:

            setAlarmRel(cmd.alarm.cycle, cmd.alarm.value);
            break;

        case Cmd::INSPECTION_TARGET:

            setAutoInspectionMask(cmd.value);
            break;

        case Cmd::HDR_IMPORT:

            // Reports the result to the GUI, together with the drive's number
            try {
                hd[cmd.value]->importFolder(cmd.str);
                hd[cmd.value]->persist();
                msgQueue.put(Msg::HDR_IMPORTED, cmd.value);
            } catch (...) {
                msgQueue.put(Msg::HDR_IMPORTED, cmd.value, 0, "", std::current_exception());
            }
            break;

        case Cmd::HARD_RESET:
            
            emulator.hardReset();
            break;
            
        case Cmd::SOFT_RESET:
            
            emulator.softReset();
            break;
            
        case Cmd::POWER_ON:
            
            emulator.powerOn();
            break;
            
        case Cmd::POWER_OFF:
            
            emulator.powerOff();
            break;
            
        case Cmd::RUN:
            
            emulator.run();
            break;
            
        case Cmd::PAUSE:
            
            emulator.pause();
            break;
            
        case Cmd::WARP_ON:
            
            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.warpOn(isize(cmd.value));
            break;
            
        case Cmd::WARP_OFF:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.warpOff(isize(cmd.value));
            break;

        case Cmd::TRACK_ON:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.trackOn(isize(cmd.value));
            break;

        case Cmd::TRACK_OFF:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.trackOff(isize(cmd.value));
            break;

        case Cmd::STEP_INTO:

            emulator.stepInto();
            break;

        case Cmd::STEP_OVER:

            emulator.stepOver();
            break;

        case Cmd::FINISH_LINE:

            emulator.finishLine();
            break;

        case Cmd::FINISH_FRAME:

            emulator.finishFrame();
            break;

        case Cmd::HALT:

            emulator.halt();
            break;

        default:
            fatalError;
    }
}

void
Amiga::eolHandler()
{

}

void
Amiga::setAlarmAbs(Cycle trigger, i64 payload)
{
    alarms.push_back(Alarm { trigger, payload });
    scheduleNextAlarm();
}

void
Amiga::setAlarmRel(Cycle trigger, i64 payload)
{
    alarms.push_back(Alarm { agnus.clock + trigger, payload });
    scheduleNextAlarm();
}

void
Amiga::serviceAlarmEvent()
{
    for (auto it = alarms.begin(); it != alarms.end(); ) {

        if (it->trigger <= agnus.clock) {
            msgQueue.put(Msg::ALARM, it->payload);
            it = alarms.erase(it);
        } else {
            it++;
        }
    }
    scheduleNextAlarm();
}

void
Amiga::scheduleNextAlarm()
{
    Cycle trigger = INT64_MAX;

    agnus.cancel<SLOT_ALA>();

    for(Alarm alarm : alarms) {

        if (alarm.trigger < trigger) {
            agnus.scheduleAbs<SLOT_ALA>(alarm.trigger, ALA_TRIGGER);
            trigger = alarm.trigger;
        }
    }
}

u32
Amiga::random()
{
    return random(u32(agnus.clock));
}

u32
Amiga::random(u32 seed)
{
    // Parameters for the Linear Congruential Generator (LCG)
    u64 a = 1664525;
    u64 c = 1013904223;
    u64 m = 1LL << 32;

    // Apply the LCG formula
    return u32((a * seed + c) % m);
}

}
