// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "AmigaTypes.h"
#include "MsgQueue.h"
#include "Thread.h"

// Components
#include "Agnus.h"
#include "CIA.h"
#include "CPU.h"
#include "Defaults.h"
#include "Denise.h"
#include "Memory.h"
#include "Paula.h"
#include "Motherboard.h"
#include "RTC.h"

// Ports
#include "AudioPort.h"
#include "ControlPort.h"
#include "VideoPort.h"
#include "ZorroManager.h"

// Peripherals
#include "FloppyDrive.h"
#include "HardDrive.h"
#include "Keyboard.h"
#include "Monitor.h"
#include "ShaderSettings.h"

// Misc
#include "GdbServer.h"
#include "Host.h"
#include "LogicAnalyzer.h"
#include "OSDebugger.h"
#include "RegressionTester.h"
#include "RemoteManager.h"
#include "RetroShell.h"
#include "RshServer.h"
#include "SerialPort.h"
#include "MidiManager.h"
#include "Snapshot.h"

// Utilities
#include "utl/types/UUID.h"
#include "utl/wrappers.h"

namespace retro::vault { class RVMFile; }

namespace vamiga {

class Amiga final : public ConfigurableComponent {

    friend class Emulator;

    Descriptions descriptions = {
        {
            .type           = Class::Amiga,
            .name           = "Amiga",
            .description    = "Commodore Amiga",
            .shell          = "amiga"
        },
        {
            .type           = Class::Amiga,
            .name           = "Amiga",
            .description    = "Commodore Amiga",
            .shell          = ""
        }
    };

    Options options = {

        Opt::AMIGA_VIDEO_FORMAT,
        Opt::AMIGA_WARP_BOOT,
        Opt::AMIGA_WARP_MODE,
        Opt::AMIGA_VSYNC,
        Opt::AMIGA_SPEED_BOOST,
        Opt::AMIGA_RUN_AHEAD,
    };
    
    // The current configuration
    AmigaConfig config = {};

public:
    
    // Result of the latest inspection
    utl::Backed<AmigaInfo> info;


    //
    // Subcomponents
    //

public:

    // Host system information
    Host host = Host(*this);

    // Components
    CPU cpu = CPU(*this);
    CIAA ciaA = CIAA(*this);
    CIAB ciaB = CIAB(*this);
    Memory mem = Memory(*this);
    Monitor monitor = Monitor(*this);
    Agnus agnus = Agnus(*this);
    Denise denise = Denise(*this);
    Paula paula = Paula(*this);
    RTC rtc = RTC(*this);
    Motherboard motherboard = Motherboard(*this);

    // Ports
    AudioPort audioPort = AudioPort(*this);
    VideoPort videoPort = VideoPort(*this);
    ControlPort controlPort1 = ControlPort(*this, 0);
    ControlPort controlPort2 = ControlPort(*this, 1);
    SerialPort serialPort = SerialPort(*this);
    MidiManager midiManager = MidiManager(*this);
    ZorroManager zorro = ZorroManager(*this);

    // Floppy drives
    FloppyDrive df0 = FloppyDrive(*this, 0);
    FloppyDrive df1 = FloppyDrive(*this, 1);
    FloppyDrive df2 = FloppyDrive(*this, 2);
    FloppyDrive df3 = FloppyDrive(*this, 3);

    // Hard drives
    HardDrive hd0 = HardDrive(*this, 0);
    HardDrive hd1 = HardDrive(*this, 1);
    HardDrive hd2 = HardDrive(*this, 2);
    HardDrive hd3 = HardDrive(*this, 3);

    // Zorro boards
    HdController hd0con = HdController(*this, hd0);
    HdController hd1con = HdController(*this, hd1);
    HdController hd2con = HdController(*this, hd2);
    HdController hd3con = HdController(*this, hd3);
    RamExpansion ramExpansion = RamExpansion(*this);
    Z3RamExpansion z3RamExpansion = Z3RamExpansion(*this);
    DiagBoard diagBoard= DiagBoard(*this);

    // Other Peripherals
    Keyboard keyboard = Keyboard(*this);

    // Gateway to the GUI
    MsgQueue msgQueue = MsgQueue();

    /* Settings of the shaders in the GUI. This is not a subcomponent, because
     * each subcomponent adds a header to the snapshot format.
     */
    ShaderSettings shaderSettings = ShaderSettings(msgQueue);

    // Misc
    LogicAnalyzer logicAnalyzer = LogicAnalyzer(*this);
    RetroShell retroShell = RetroShell(*this, 0);
    RetroShell rshShell = RetroShell(*this, 1);
    RetroShell rpcShell = RetroShell(*this, 2);
    RemoteManager remoteManager = RemoteManager(*this);
    OSDebugger osDebugger = OSDebugger(*this);
    RegressionTester regressionTester = RegressionTester(*this);

    // Shortcuts
    FloppyDrive *df[4] = { &df0, &df1, &df2, &df3 };
    HardDrive *hd[4] = { &hd0, &hd1, &hd2, &hd3 };
    HdController *hdcon[4] = { &hd0con, &hd1con, &hd2con, &hd3con };


    //
    // Emulator thread
    //

private:

    /* Run loop flags. This variable is checked at the end of each runloop
     * iteration. Most of the time, the variable is 0 which causes the runloop
     * to repeat. A value greater than 0 means that one or more runloop control
     * flags are set. These flags are flags processed and the loop either
     * repeats or terminates depending on the provided flags.
     */
    RunLoopFlags flags = 0;


    //
    // Storage
    //

private:

    typedef struct { Cycle trigger; i64 payload; } Alarm;
    std::vector<Alarm> alarms;

    // The RVM the machine is stored in (see loadVm and saveVmAs)
    std::unique_ptr<retro::vault::RVMFile> rvm;

public:

    // The number of snapshots an RVM keeps by default
    static constexpr isize defaultSnapshotLimit = 16;

private:

    // The number of snapshots an RVM keeps (the oldest ones go first)
    isize snapshotLimit = defaultSnapshotLimit;

    // Indicates that the snapshot being taken is stored inside the RVM (see snapshotPath)
    bool snapshotIntoRVM = false;


    //
    // Static methods
    //

public:

    // Returns a version string for this release
    static string version();

    // Returns a build number string for this release
    static string build();

    // Returns a version string for the snapshot file format
    static string snapshotVersion();

    // Converts a time span to the (approximate) number of master cycles
    static Cycle usec(i64 delay) { return Cycle(delay * 28LL); }
    static Cycle msec(i64 delay) { return Cycle(delay * 28000LL); }
    static Cycle sec(double delay) { return Cycle(delay * 28000000LL); }

    // Converts a number of master cycles to the (approximate) time span
    static i64 asUsec(Cycle count) { return count / 28LL; }
    static i64 asMsec(Cycle count) { return count / 28000LL; }
    static double asSec(Cycle count) { return double(count) / 28000000.0; }


    //
    // Initializing
    //

public:

    Amiga(class Emulator& ref, isize id);
    ~Amiga();

    bool isRunAheadInstance() const { return objid == 1; }

    
    //
    // Operators
    //

public:

    Amiga& operator= (const Amiga& other) {

        CLONE(host)
        CLONE(agnus)
        CLONE(audioPort)
        CLONE(videoPort)
        CLONE(rtc)
        CLONE(motherboard)
        CLONE(denise)
        CLONE(paula)
        CLONE(zorro)
        CLONE(controlPort1)
        CLONE(controlPort2)
        CLONE(serialPort)
        CLONE(keyboard)
        CLONE(df0)
        CLONE(df1)
        CLONE(df2)
        CLONE(df3)
        CLONE(hd0)
        CLONE(hd1)
        CLONE(hd2)
        CLONE(hd3)
        CLONE(hd0con)
        CLONE(hd1con)
        CLONE(hd2con)
        CLONE(hd3con)
        CLONE(ramExpansion)
        CLONE(z3RamExpansion)
        CLONE(diagBoard)
        CLONE(ciaA)
        CLONE(ciaB)
        CLONE(mem)
        CLONE(cpu)
        CLONE(remoteManager)
        CLONE(retroShell)
        CLONE(rshShell)
        CLONE(rpcShell)
        CLONE(osDebugger)
        CLONE(regressionTester)

        CLONE(flags)
        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

    template <class T>
    void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << config.type
        << config.warpMode
        << config.warpBoot
        << config.vsync
        << config.speedBoost;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }
    string prefix(long, const std::source_location &) const override;
    void report(std::ostream &os, isize category) const override;

private:

    void _dump(Category category, std::ostream &os) const override;

    void _willReset(bool hard) override;
    void _didReset(bool hard) override;
    void _powerOn() override;
    void _powerOff() override;
    void _run() override;
    void _pause() override;
    void _halt() override;
    void _warpOn() override;
    void _warpOff() override;
    void _trackOn() override;
    void _trackOff() override;


    //
    // Analyzing
    //

public:

    AmigaInfo cacheInfo() const;

    u64 getAutoInspectionMask() const;
    void setAutoInspectionMask(u64 mask);


    //
    // Methods from Configurable
    //

public:

    const AmigaConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }

    i64 getOption(Opt option) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt option, i64 value) override;

    // These functions also take care of the shader settings
    void resetConfigItems(const class Defaults &defaults, isize objid = 0) override;
    using ConfigurableComponent::exportConfig;
    void exportConfig(std::ostream &ss, bool diff = false, std::vector<Class> exclude = {}) const override;


    //
    // Main API for configuring the emulator
    //

public:

    // Queries an option
    i64 get(Opt opt, isize id = 0) const;

    // Checks an option
    void check(Opt opt, i64 value, const std::vector<isize> objids = { });

    // Sets an option
    void set(Opt opt, i64 value, const std::vector<isize> objids = { });

    // Convenience wrappers
    void set(Opt opt, const string &value, const std::vector<isize> objids = { });
    void set(const string &opt, const string &value, const std::vector<isize> objids = { });

    /* Configures the emulator to match a specific Amiga model. Besides the
     * hardware options, the Kickstart is changed: the first Rom the model
     * shipped with that the Rom manager has located on disk is installed. If
     * none is available, the installed Rom is removed, leaving it to the
     * caller to provide one (e.g., the Aros Kickstart replacement).
     */
    void set(ModelPreset model);

    // Configures the monitor to match a specific monitor type
    void set(MonitorPreset monitor);

    // Configures the emulator for a specific usage profile
    void set(ProfilePreset profile);

    // Returns the options that are set by a preset
    static OptionList presetOptions(ModelPreset model);
    static OptionList presetOptions(MonitorPreset monitor);
    static OptionList presetOptions(ProfilePreset profile);

    // Returns the CRC32 checksums of the Roms a model shipped with, in order
    // of preference
    static std::vector<u32> shippedRoms(ModelPreset model);

private:

    // Installs the first available Rom a model shipped with (see set(ModelPreset))
    void installShippedRom(ModelPreset model);

    // Installs the first extension Rom the Rom manager has located
    void installExtRom(const std::vector<u32> &crcs);


    // Sets a list of options
    void set(const OptionList &options);

public:

    // Returns the target component for an option
    Configurable *routeOption(Opt opt, isize objid);
    const Configurable *routeOption(Opt opt, isize objid) const;


    //
    // Analyzing
    //

public:

    // Returns the native refresh rate of the emulated Amiga (50Hz or 60Hz)
    double nativeRefreshRate() const;

    // Returns the native master clock frequency
    i64 nativeMasterClockFrequency() const;

    // Returns the emulated refresh rate
    double refreshRate() const;

    // Returns the master clock frequency based on the emulated refresh rate
    i64 masterClockFrequency() const;


    //
    // Emulating
    //

public:

    // Called by the Emulator class in it's own update function
    void update(CmdQueue &queue);

    // Emulates a frame
    void computeFrame();

    // Fast-forward the run-ahead instance
    void fastForward(isize frames);


    //
    // Controlling the run loop
    //

public:

    /* Sets or clears a flag for controlling the run loop. The functions are
     * thread-safe and can be called safely from outside the emulator thread.
     */
    void setFlag(u32 flags);
    void clearFlag(u32 flags);

    // Convenience wrappers
    void signalStop() { setFlag(RL::STOP); }
 
    
    //
    // Owning an RVM
    //

public:

    // Returns the RVM the machine is stored in, or nullptr
    const retro::vault::RVMFile *getRVM() const { return rvm.get(); }

    /* Opens an RVM and makes it the machine's RVM. Then loads its workspace.
     * If a snapshot is given, it is restored afterwards. Nothing changes if
     * the RVM cannot be opened or has no such snapshot.
     */
    void loadVm(const fs::path &path, const utl::UUID &snapshot = {});

    /* Saves the workspace into the machine's RVM ("Save"). This is the same
     * as hibernate(true, false).
     */
    void saveVm();

    /* Saves the machine into the RVM at the given path, and makes it the
     * machine's RVM ("Save As"). Snapshots and screenshots of the current
     * RVM are taken along. If the path names the current RVM, this is the
     * same as saveVm(). Any other existing item is refused (VM_EXISTS):
     * creating an RVM replaces what is stored under its name. The GUI is
     * told with a HIBERNATED message at the end.
     *
     * The new RVM becomes the machine's RVM, and file-backed hard drives move
     * into its workspace, as soon as its workspace is saved.
     */
    void saveVmAs(const fs::path &path);

    /* Saves the workspace and/or a snapshot (including a screenshot) into the
     * machine's RVM and updates its manifest. The GUI is told with a
     * SNAPSHOT_SAVED message as soon as the snapshot is saved, and with a
     * HIBERNATED message at the end, even if nothing was requested. Throws
     * if the machine has no RVM yet. Once the workspace is saved, file-backed
     * hard drives continue on top of their images in the workspace (see
     * moveDrivesInto), before the snapshot records their files.
     */
    void hibernate(bool workspace, bool snapshot);

    // Returns the machine's RVM, or throws if the machine has none
    retro::vault::RVMFile &requireRVM();

private:

    /* Makes an RVM the machine's RVM and informs the GUI (RVM_CHANGED) and
     * the RPC client (Silicium's Hub). 'reason' is "load" or "saveAs".
     */
    void adoptRVM(std::unique_ptr<retro::vault::RVMFile> newRVM, const string &reason);

    /* Lets the file-backed hard drives continue on top of the images that
     * have just been written into the workspace of an RVM. Without this, a
     * drive would go on writing to the file it was attached from, e.g., the
     * workspace of the previous RVM, or a file outside of any RVM.
     * Memory-backed drives stay in memory.
     */
    void moveDrivesInto(retro::vault::RVMFile &rvm);

    /* Returns the location of the inserted disc inside an RVM. The disc is
     * copied into the media folder if the RVM doesn't contain it yet. If that
     * isn't possible, the location of the original is returned.
     */
    fs::path locateDisc(retro::vault::RVMFile &rvm);

    // Lets the CD drive continue on top of the image inside an RVM (see locateDisc)
    void moveDiscInto(retro::vault::RVMFile &rvm);

    // Checks whether a file is part of an RVM. Returns the path relative to the RVM or an empty path.
    static fs::path relativeTo(const retro::vault::RVMFile &rvm, const fs::path &path);

public:

    /* Re-reads the manifest of the machine's RVM. Called when another
     * process (Silicium's Hub) has rewritten it. Only the manifest is re-read,
     * as the Hub changes bookkeeping only. Files the manifest no longer
     * mentions are swept by the next persist().
     */
    void reloadManifest();

private:

    /* Tells the RPC client (Silicium's Hub) and the GUI (RVM_UPDATED) that
     * an RVM has been written, provided it is the machine's RVM. The UUID
     * names the added snapshot or the added or removed screenshot.
     */
    void reportRVMChange(const retro::vault::RVMFile &rvm,
                             const string &kind, const utl::UUID &uuid = {});


    //
    // Handling workspaces
    //
    
public:
    
    /* Loads a workspace from a folder. The epilogue, if given, is a script
     * that runs on the loaded machine.
     */
    void loadWorkspace(const fs::path &path, const string &epilogue = "");

private:

    // Saves the workspace into an RVM and persists the manifest
    void hibernateWorkspace(retro::vault::RVMFile &rvm);

    /* Adds a snapshot to an RVM, persists the manifest, and informs the GUI
     * (SNAPSHOT_SAVED). This is the only way snapshots get into an RVM.
     * Returns the UUID of the new snapshot.
     */
    utl::UUID storeSnapshot(retro::vault::RVMFile &rvm, Compressor compressor);

    // Writes the workspace into the workspace folder of an RVM
    void writeWorkspace(retro::vault::RVMFile &rvm);

    // Saves the most recent frame, cropped to the largest visible area
    void savePreview(const fs::path &path);

    // Replaces the workspace of an RVM and notes it in the manifest
    void updateWorkspace(retro::vault::RVMFile &rvm);

    /* Adds a snapshot, including a screenshot, to an RVM and notes it in
     * the manifest. The oldest snapshots are deleted beyond snapshotLimit.
     * Returns the UUID of the new snapshot.
     */
    utl::UUID updateSnapshot(retro::vault::RVMFile &rvm, Compressor compressor);

public:
    
    /* Components whose options are not part of a workspace. Workspace scripts
     * leave them out (see writeWorkspace), and loading a workspace leaves
     * them alone (see initWorkspace). The remote servers belong to the app
     * session rather than to a virtual machine.
     */
    inline static const std::vector<Class> workspaceExclusions = { Class::Host, Class::RemoteManager };

    // Checks whether an option is part of a workspace (see workspaceExclusions)
    bool isWorkspaceOption(Opt opt);

    // Called by (hidden) RetroShell 'workspace' commands
    void initWorkspace();
    void activateWorkspace();
    
    
    //
    // Handling snapshots
    //

public:

    // Takes a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor);

    /* Saves a snapshot into the machine's RVM after a delay (in seconds),
     * once or repeatedly (see serviceSnpEvent).
     */
    void scheduleSnapshot(Compressor compressor, isize delay, bool repeat);
    void cancelScheduledSnapshots();

    // Loads a snapshot from a file, or from the machine's RVM
    void loadSnapshot(const fs::path &path);
    void loadSnapshot(const Snapshot &file);
    void loadSnapshot(const utl::UUID &uuid);

    // Saves a snapshot to a file (without telling the GUI)
    void saveSnapshot(const fs::path &path, Compressor compressor);

    // Saves a snapshot into the machine's RVM (SNAPSHOT_SAVED)
    void saveSnapshot(Compressor compressor);

    // Deletes a snapshot from the machine's RVM
    void removeSnapshot(const utl::UUID &uuid);

    /* Gets or sets the number of snapshots an RVM keeps. A new limit takes
     * effect when the next snapshot is added.
     */
    isize getSnapshotLimit() const { return snapshotLimit; }

    /* Translates the location of an image file (hard drive or disc) into the
     * text stored in a snapshot. If the file and the snapshot belong to the same
     * RVM, the path is stored relative to the RVM. This way, the snapshot
     * remains valid if the RVM is moved, renamed, or copied.
     */
    string snapshotPath(const fs::path &path) const;
    fs::path resolveSnapshotPath(const string &path) const;
    void setSnapshotLimit(isize limit);

    // Services a snapshot event (saves a scheduled snapshot)
    void serviceSnpEvent(EventID id);

private:

    // Schedules the next snapshot event
    void scheduleNextSnpEvent();


    //
    // Handling screenshots
    //

public:

    /* Stores an encoded image (e.g., a PNG file) in the screenshots folder
     * of the machine's RVM and lists it in the manifest (see
     * RVMFile::addScreenshot). Returns the UUID of the new screenshot.
     */
    utl::UUID saveScreenshot(const u8 *data, isize size, const string &extension);

    // Deletes a screenshot from the machine's RVM
    void removeScreenshot(const utl::UUID &uuid);


    //
    // Managing commands and events
    //

public:

    // Processes a command from the command queue
    void processCommand(const Command &cmd);

    // Returns the guard list identified by an ID
    class GuardList &guardList(GuardType type);

    // End-of-line handler
    void eolHandler();

    /* Alarms are scheduled notifications set by the client (GUI). Once the
     * trigger cycle of an alarm has been reached, the emulator sends a
     * Msg::ALARM to the client.
     */
    void setAlarmAbs(Cycle trigger, i64 payload);
    void setAlarmRel(Cycle trigger, i64 payload);

    // Services an alarm event
    void serviceAlarmEvent();

private:

    // Schedules the next alarm event
    void scheduleNextAlarm();


    //
    // Miscellaneous
    //

public:

    // Translates the current clock cycle into pseudo-random number
    u32 random();

    // Translates seed into a pseudo-random number
    u32 random(u32 seed);
};

}

