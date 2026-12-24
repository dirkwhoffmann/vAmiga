// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Console.h"
#include "Emulator.h"
#include "Option.h"
#include "RSError.h"
#include "RVMFile.h"
#include "utl/chrono.h"
#include <iomanip>

namespace vamiga {

string
Console::commanderPrompt()
{
    return "vAmiga% ";
}

/*
void
Console::commanderDidActivate()
{
    if (!welcomed) {

        *this << "RetroShell " << Amiga::build() << '\n';
        *this << '\n';
        *this << "Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de" << '\n';
        *this << "https://github.com/dirkwhoffmann/vamiga" << '\n';
        *this << '\n';
    }

    welcomed = true;
}
*/

/*
void
Console::commanderSummary()
{
    std::stringstream ss;
    
    // ss << "RetroShell Commander" << std::endl << std::endl;
    
    ss << "Model   Chip    Slow    Fast    Agnus   Denise  ROM" << std::endl;
    ss << std::setw(8) << std::left << MotherboardModelEnum::key(MotherboardModel(amiga.get(Opt::MOBO_MODEL)));
    ss << std::setw(8) << std::left << (std::to_string(amiga.get(Opt::MEM_CHIP_RAM)) + " MB");
    ss << std::setw(8) << std::left << (std::to_string(amiga.get(Opt::MEM_SLOW_RAM)) + " MB");
    ss << std::setw(8) << std::left << (std::to_string(amiga.get(Opt::MEM_FAST_RAM)) + " MB");
    ss << std::setw(8) << std::left << (agnus.isECS() ? "ECS" : "OCS");
    ss << std::setw(8) << std::left << (denise.isECS() ? "ECS" : "OCS");
    ss << mem.getRomTraits().title << std::endl;
    
    *this << vspace{1};
    string line;
    while(std::getline(ss, line)) { *this << "    " << line << '\n'; }
    // *this << ss;
    *this << vspace{1};
}
*/

void
Console::initCommanderCommands(RSCommand &root)
{
    //
    // Empty command
    //

    root.add({

        .tokens = { "return" },
        .chelp  = { "Print status information" },
        .flags  = rs::hidden,
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            os << "Model   Chip    Slow    Fast    Agnus   Denise  ROM" << std::endl;
            os << std::setw(8) << std::left << MotherboardModelEnum::key(MotherboardModel(amiga.get(Opt::MOBO_MODEL)));
            os << std::setw(8) << std::left << (std::to_string(amiga.get(Opt::MEM_CHIP_RAM)) + " MB");
            os << std::setw(8) << std::left << (std::to_string(amiga.get(Opt::MEM_SLOW_RAM)) + " MB");
            os << std::setw(8) << std::left << (std::to_string(amiga.get(Opt::MEM_FAST_RAM)) + " MB");
            os << std::setw(8) << std::left << (agnus.isECS() ? "ECS" : "OCS");
            os << std::setw(8) << std::left << (denise.isECS() ? "ECS" : "OCS");
            os << mem.getRomTraits().title << std::endl;
        }
    });


    //
    // Workspace management
    //
    
    root.add({
        
        .tokens = { "workspace" },
        .ghelp  = { "Workspace management" },
        .flags  = releaseBuild ? rs::hidden : 0
    });
    
    root.add({
        
        .tokens = { "workspace init" },
        .chelp  = { "First command of a workspace script" },
        .flags  = releaseBuild ? rs::hidden : 0,
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            amiga.initWorkspace();
        }
    });
    
    root.add({
        
        .tokens = { "workspace activate" },
        .chelp  = { "Last command of a workspace script" },
        .flags  = releaseBuild ? rs::hidden : 0,
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            amiga.activateWorkspace();
        }
    });


    //
    // Virtual machines
    //

    RSCommand::currentGroup = "Virtual machines";

    // Looks up a snapshot by number ("0" is the latest one), by UUID, or as "latest"
    auto lookupSnapshot = [](const retro::vault::Manifest &manifest, const string &key) {

        const retro::vault::SnapshotInfo *info = nullptr;
        bool isNumber = !key.empty() && key.size() <= 4 && std::all_of(key.begin(), key.end(), ::isdigit);

        if (key == "latest") {
            info = manifest.lookupLatestSnapshot();
        } else if (isNumber) {
            info = manifest.lookupSnapshot(isize(std::stol(key)));
        } else {
            try { info = manifest.lookupSnapshot(utl::UUID(key)); } catch (...) { }
        }
        if (!info) throw RSError(RSError::GENERIC, "No such snapshot: " + key);
        return info->uuid;
    };

    /* Resolves a path given to a vm command. Relative paths start next to the
     * current RVM. They must not end up inside its workspace, which is where
     * the search path points after loading.
     */
    auto vmPath = [this](const string &arg) -> fs::path {

        auto path = fs::path(arg);
        if (auto *rvm = amiga.getRVM(); rvm && path.is_relative()) return rvm->root().parent_path() / path;
        return host.makeAbsolute(path);
    };

    auto timeString = [](time_t t) {

        std::stringstream ss;
        auto local = utl::Time::local(t);
        ss << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    };

    root.add({

        .tokens = { "vm" },
        .ghelp  = { "Virtual machine management" },
    });

    root.add({

        .tokens = { "vm", "info" },
        .chelp  = { "Display information about the virtual machine file" },
        .func   = [this, timeString] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            auto *rvm = amiga.getRVM();
            if (!rvm) { os << "The machine has not been saved to a virtual machine file." << std::endl; return; }

            auto &manifest = rvm->getManifest();
            os << utl::tab("Path") << rvm->root().string() << std::endl;
            os << utl::tab("Name") << manifest.name << std::endl;
            os << utl::tab("Read-only") << (rvm->isReadOnly() ? "yes" : "no") << std::endl;
            os << utl::tab("Created") << timeString(manifest.created) << std::endl;
            os << utl::tab("Modified") << timeString(manifest.modified) << std::endl;
            os << utl::tab("Snapshots") << manifest.numSnapshots() << std::endl;
            os << utl::tab("Screenshots") << manifest.screenshots.size() << std::endl;
        }
    });

    root.add({

        .tokens = { "vm", "load" },
        .chelp  = { "Load a virtual machine file" },
        .args   = {
            { .name = { "path", "Virtual machine file (relative to the current one)" } },
            { .name = { "snapshot", "Snapshot to restore (number, UUID, or 'latest')" }, .flags = rs::keyval | rs::opt }
        },
        .func   = [this, lookupSnapshot, vmPath] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            auto path = vmPath(args.at("path"));

            // Look up the snapshot first, so a bad argument leaves everything as it is
            utl::UUID uuid;
            if (args.contains("snapshot")) {

                retro::vault::RVMFile rvm(retro::vault::RVMFile::Open, path);
                uuid = lookupSnapshot(rvm.getManifest(), args.at("snapshot"));
            }
            amiga.loadVm(path, uuid);
        }
    });

    root.add({

        .tokens = { "vm", "save" },
        .chelp  = { "Save the virtual machine, or save it to a new file" },
        .args   = {
            { .name = { "path", "New virtual machine file (relative to the current one)" }, .flags = rs::opt }
        },
        .func   = [this, vmPath] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            if (args.contains("path")) {
                amiga.saveVmAs(vmPath(args.at("path")));
            } else {
                amiga.saveVm();
            }
        }
    });

    root.add({

        .tokens = { "vm", "hibernate" },
        .chelp  = { "Save the workspace and/or a snapshot into the virtual machine file" },
        .args   = {
            { .name = { "workspace", "Save the workspace (default: true)" }, .flags = rs::keyval | rs::opt },
            { .name = { "snapshot", "Add a snapshot (default: true)" }, .flags = rs::keyval | rs::opt }
        },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            amiga.hibernate(parseBool(args, "workspace", true), parseBool(args, "snapshot", true));
        }
    });

    root.add({

        .tokens = { "vm", "snapshots" },
        .chelp  = { "List the snapshots of the virtual machine file" },
        .func   = [this, timeString] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            auto *rvm = amiga.getRVM();
            if (!rvm) throw RSError(RSError::GENERIC, "The machine has not been saved to a virtual machine file.");

            auto &manifest = rvm->getManifest();
            if (manifest.numSnapshots() == 0) { os << "No snapshots." << std::endl; return; }

            for (isize i = 0; i < manifest.numSnapshots(); i++) {

                auto *info = manifest.lookupSnapshot(i);
                os << std::setw(4) << std::right << i << "  " << timeString(info->created);
                os << "  " << info->uuid.toString() << std::endl;
            }
        }
    });

    root.add({

        .tokens = { "vm", "restore" },
        .chelp  = { "Restore a snapshot of the virtual machine file" },
        .args   = {
            { .name = { "snapshot", "Number (0 is the latest), UUID, or 'latest'" } }
        },
        .func   = [this, lookupSnapshot] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            auto *rvm = amiga.getRVM();
            if (!rvm) throw RSError(RSError::GENERIC, "The machine has not been saved to a virtual machine file.");

            amiga.loadSnapshot(lookupSnapshot(rvm->getManifest(), args.at("snapshot")));
        }
    });


    //
    // Regression tester
    //
    
    RSCommand::currentGroup = "Regression testing";

    auto cmd = registerComponent(amiga.regressionTester, releaseBuild ? rs::hidden : 0);

    root.add({
        
        .tokens = { "regression", "setup" },
        .ghelp  = { "Initializes the test environment" },
    });
    
    for (auto &it : RegressionSchemeEnum::elements()) {
 
        root.add({
            
            .tokens = { "regression", "setup", RegressionSchemeEnum::key(it) },
            .chelp  = { RegressionSchemeEnum::help(it) },
            .args   = {
                { .name = { "rom", "ROM file" }, .flags = rs::opt },
                { .name = { "ext", "Extension ROM file" }, .flags = rs::opt }
            },
                .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                    
                    auto rom = args.contains("rom") ? host.makeAbsolute(args.at("rom")) : "";
                    auto ext = args.contains("ext") ? host.makeAbsolute(args.at("ext")) : "";
                    
                    amiga.regressionTester.prepare(RegressionScheme(values[0]), rom, ext);
                }, .payload = { isize(it) }
        });
        
        /*
        root.add({
            
            .tokens = { "regression", "setup", RegressionSchemeEnum::key(it) },
            .chelp  = { RegressionSchemeEnum::help(it) },
            .args   = {
                { .name = { "rom", "ROM file" }, .flags = rs::keyval | rs::opt },
                { .name = { "ext", "Extension ROM file" }, .flags = rs::keyval | rs::opt }
            },
                .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                    
                    auto rom = args.contains("rom") ? host.makeAbsolute(args.at("rom")) : "";
                    auto ext = args.contains("ext") ? host.makeAbsolute(args.at("ext")) : "";
                    
                    amiga.regressionTester.prepare(RegressionScheme(values[0]), rom, ext);
                }, .payload = { isize(it) }
        });
        */
    }
    
    root.add({
        
        .tokens = { "regression", "run" },
        .chelp  = { "Launches a regression test" },
        .args   = { { .name = { "path", "Regression test script" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto path = host.makeAbsolute(args.at("path"));
            amiga.regressionTester.run(path);
        }
    });
    
    root.add({
        
        .tokens = { "screenshot" },
        .ghelp  = { "Manages screenshots" },
        .flags  = releaseBuild ? rs::hidden : 0
    });
    
    root.add({
        
        .tokens = { "screenshot", "set" },
        .ghelp  = { "Configure the screenshot" }
    });
    
    root.add({
        
        .tokens = { "screenshot", "set", "filename" },
        .chelp  = { "Assign the screenshot filename" },
        .args   = { { .name = { "path", "File path" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto path = host.makeAbsolute(args.at("path"));
            amiga.regressionTester.dumpTexturePath = path;
        }
    });
    
    root.add({
        
        .tokens = { "screenshot", "set", "cutout" },
        .chelp  = { "Adjust the texture cutout" },
        .args   = {
            { .name = { "x1", "Left x coordinate" }, .flags = rs::keyval },
            { .name = { "x2", "Right x coordinate" }, .flags = rs::keyval },
            { .name = { "y1", "Lower y coordinate" }, .flags = rs::keyval },
            { .name = { "y2", "Upper y coordinate" }, .flags = rs::keyval }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                isize x1 = parseNum(args.at("x1"));
                isize y1 = parseNum(args.at("y1"));
                isize x2 = parseNum(args.at("x2"));
                isize y2 = parseNum(args.at("y2"));
                
                amiga.regressionTester.x1 = x1;
                amiga.regressionTester.y1 = y1;
                amiga.regressionTester.x2 = x2;
                amiga.regressionTester.y2 = y2;
            }
    });
    
    root.add({
        
        .tokens = { "screenshot", "save" },
        .chelp  = { "Saves a screenshot and exits the emulator" },
        .args   = { { .name = { "path", "File path" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto path = host.makeAbsolute(args.at("path"));
            amiga.regressionTester.dumpTexture(amiga, path);
        }
    });
    
    
    //
    // Components
    //
    
    RSCommand::currentGroup = "Components";
    
    //
    // Components (Amiga)
    //
    
    cmd = registerComponent(amiga);
    
    root.add({
        
        .tokens = { cmd, "defaults" },
        .chelp  = { "Displays the user defaults storage" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            dump(os, emulator, Category::Defaults);
        }
    });
    
    root.add({
        
        .tokens = { cmd, "power" },
        .chelp  = { "Switches the Amiga on or off" },
        .args   = { { .name = { "onoff", "Power switch state" }, .key = "{ on | off }" } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            parseOnOff(args.at("onoff")) ? emulator.run() : emulator.powerOff();
        }
    });
    
    root.add({
        
        .tokens = { cmd, "reset" },
        .chelp  = { "Performs a hard reset" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            amiga.hardReset();
        }
    });
    
    root.add({
        
        .tokens = { cmd, "init" },
        .ghelp  = { "Initializes the Amiga to match a specific model" },
    });
    
    for (auto &it : ModelPresetEnum::elements()) {
        
        root.add({
            
            .tokens = { cmd, "init", ModelPresetEnum::key(it) },
            .chelp  = { ModelPresetEnum::help(it) },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                emulator.set(ModelPreset(values[0]));
            }, .payload = { isize(it) }
        });
    }

    root.add({
        
        .tokens = { cmd, "profile" },
        .ghelp  = { "Configures the emulator for a usage profile" },
    });
    
    for (auto &it : ProfilePresetEnum::elements()) {
        
        root.add({
            
            .tokens = { cmd, "profile", ProfilePresetEnum::key(it) },
            .chelp  = { ProfilePresetEnum::help(it) },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                emulator.set(ProfilePreset(values[0]));
            }, .payload = { isize(it) }
        });
    }
    
    
    //
    // Components (Memory)
    //
    
    cmd = registerComponent(mem);
    
    root.add({
        
        .tokens = { cmd, "load" },
        .ghelp  = { "Loads memory contents from a file" }
    });
    
    root.add({
        
        .tokens = { cmd, "load", "rom" },
        .chelp  = { "Installs a Kickstart Rom from a file or by checksum" },
        .args   = {
            { .name = { "path", "File path" }, .flags = rs::opt },
            { .name = { "crc", "CRC32 checksum (hex)" }, .flags = rs::keyval | rs::opt }
        },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            if (args.contains("crc")) {
                mem.loadRomCRC32(parseCRC32(args.at("crc")));
            } else if (args.contains("path")) {
                mem.loadRom(host.makeAbsolute(args.at("path")));
            } else {
                throw RSError(RSError::TOO_FEW_ARGUMENTS, "mem load rom");
            }
        }
    });
    
    root.add({
        
        .tokens = { cmd, "load", "ext" },
        .chelp  = { "Installs an extension Rom from a file or by checksum" },
        .args   = {
            { .name = { "path", "File path" }, .flags = rs::opt },
            { .name = { "crc", "CRC32 checksum (hex)" }, .flags = rs::keyval | rs::opt }
        },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            if (args.contains("crc")) {
                mem.loadExtCRC32(parseCRC32(args.at("crc")));
            } else if (args.contains("path")) {
                mem.loadExt(host.makeAbsolute(args.at("path")));
            } else {
                throw RSError(RSError::TOO_FEW_ARGUMENTS, "mem load ext");
            }
        }
    });
    
    root.add({
        
        .tokens = { cmd, "load", "bin" },
        .chelp  = { "Loads a chunk of memory" },
        .args   = {
            { .name = { "path", "File path" } },
            { .name = { "address", "Target memory address" } },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto path = host.makeAbsolute(args.at("path"));
                mem.debugger.load(path, parseAddr(args.at("address")));
            }
    });
    
    root.add({
        
        .tokens = { cmd, "save" },
        .chelp  = { "Save memory contents to a file" }
    });
    
    root.add({
        
        .tokens = { cmd, "save", "rom" },
        .chelp  = { "Saves the Kickstart Rom" },
        .args   = { { .name = { "path", "File path" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto path = host.makeAbsolute(args.at("path"));
            mem.saveRom(path);
        }
    });
    
    root.add({
        
        .tokens = { cmd, "save", "ext" },
        .chelp  = { "Saves the extension Rom" },
        .args   = { { .name = { "path", "File path" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto path = host.makeAbsolute(args.at("path"));
            mem.saveExt(path);
        }
    });
    
    root.add({
        
        .tokens = { cmd, "save", "bin" },
        .chelp  = { "Saves a chunk of memory" },
        .args   = {
            { .name = { "path", "File path" } },
            { .name = { "address", "Memory address" } },
            { .name = { "count", "Number of bytes" } },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                fs::path path(args.at("path"));
                mem.debugger.save(path, parseAddr(args.at("address")), parseNum(args.at("count")));
            }
    });
    
    
    //
    // Components (CPU)
    //
    
    cmd = registerComponent(cpu);
    
    
    //
    // Components (CIA)
    //
    
    cmd = registerComponent(ciaa);
    cmd = registerComponent(ciab);
    
    
    //
    // Components (Agnus)
    //
    
    cmd = registerComponent(agnus);
    
    
    //
    // Components (Blitter)
    //
    
    cmd = registerComponent(blitter);
    
    
    //
    // Components (Denise)
    //
    
    cmd = registerComponent(denise);
    
    
    //
    // Components (Paula)
    //
    
    cmd = registerComponent(paula);
    cmd = registerComponent(diskController);
    
    
    //
    // Components (RTC)
    //
    
    cmd = registerComponent(rtc);


    //
    // Components (Motherboard)
    //

    cmd = registerComponent(motherboard);
    
    
    //
    // Components (Hard-drive controller)
    //
    
    /*
     cmd = registerComponent(hd0con);
     cmd = registerComponent(hd1con);
     cmd = registerComponent(hd2con);
     cmd = registerComponent(hd3con);
     */
    
    
    //
    // Ports
    //
    
    RSCommand::currentGroup = "Ports";
    
    
    //
    // Ports (Audio port)
    //
    
    cmd = registerComponent(audioPort);
    cmd = registerComponent(audioPort.filter);
    
    
    //
    // Ports (Video port)
    //
    
    cmd = registerComponent(videoPort);
    
    
    //
    // Ports (Serial port)
    //
    
    cmd = registerComponent(serialPort);
    
    root.add({
        
        .tokens = { cmd, "send" },
        .chelp  = { "Sends a text to the serial port" },
        .args   = { { .name = { "text", "Text message" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            amiga.serialPort << args.at("text");
        }
    });
    
    
    //
    // Peripherals
    //
    
    RSCommand::currentGroup = "Peripherals";
    
    
    //
    // Peripherals (Monitor)
    //
    
    cmd = registerComponent(monitor);
    
    root.add({
        
        .tokens = { cmd, "init" },
        .ghelp  = { "Configures the monitor to match a monitor type" },
    });
    
    for (auto &it : MonitorPresetEnum::elements()) {
        
        root.add({
            
            .tokens = { cmd, "init", MonitorPresetEnum::key(it) },
            .chelp  = { MonitorPresetEnum::help(it) },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                emulator.set(MonitorPreset(values[0]));
            }, .payload = { isize(it) }
        });
    }
    
    
    //
    // Peripherals (Shader settings)
    //

    root.add({

        .tokens = { "shader" },
        .ghelp  = { "Shader settings of the GUI" },
        .chelp  = { "Displays the current settings" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            amiga.shaderSettings.dump(os);
        }
    });

    root.add({

        .tokens = { "shader", "set" },
        .chelp  = { "Changes a setting" },
        .args   = {
            { .name = { "name", "Name of the setting" } },
            { .name = { "value", "New value" } }
        },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            amiga.shaderSettings.set(args.at("name"), args.at("value"));
        }
    });

    root.add({

        .tokens = { "shader", "reset" },
        .chelp  = { "Reverts a setting, or all of them, to the default" },
        .args   = { { .name = { "name", "Name of the setting" }, .flags = rs::opt } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            if (args.contains("name")) {
                amiga.shaderSettings.reset(args.at("name"));
            } else {
                amiga.shaderSettings.reset();
            }
        }
    });


    //
    // Peripherals (Keyboard)
    //
    
    cmd = registerComponent(keyboard);
    
    root.add({
        
        .tokens = { cmd, "press" },
        .chelp  = { "Sends a keycode to the keyboard" },
        .args   = { { .name = { "keycode", "Numerical code of the Amiga key" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto code = KeyCode(parseNum(args.at("keycode")));
            emulator.put(Command(Cmd::KEY_PRESS, KeyCmd { .keycode = code, .delay = 0.0 }));
            emulator.put(Command(Cmd::KEY_RELEASE, KeyCmd { .keycode = code, .delay = 0.5 }));
        }
    });
    
    
    //
    // Peripherals (Joystick)
    //
    
    root.add({
        
        .tokens = { "joystick[n]" },
        .ghelp  = { "Joystick n" },
        .chelp  = { "Commands: joystick1, joystick2" }
    });
    
    for (isize i = 0; i <= 1; i++) {
        
        if (i == 0) cmd = registerComponent(controlPort1.joystick, rs::shadowed);
        if (i == 1) cmd = registerComponent(controlPort2.joystick, rs::shadowed);

        root.add({
            
            .tokens = { cmd, "press" },
            .chelp  = { "Presses a joystick button (CD32: red, blue, -, green, yellow, rewind, forward, play)" },
            .args   = { { .name = { "button", "Button number" } } },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                auto nr = parseNum(args.at("button"));
                
                switch (nr) {
                        
                    case 1: port.joystick.trigger(GamePadAction::PRESS_FIRE); break;
                    case 2: port.joystick.trigger(GamePadAction::PRESS_FIRE2); break;
                    case 3: port.joystick.trigger(GamePadAction::PRESS_FIRE3); break;
                    case 4: port.joystick.trigger(GamePadAction::PRESS_GREEN); break;
                    case 5: port.joystick.trigger(GamePadAction::PRESS_YELLOW); break;
                    case 6: port.joystick.trigger(GamePadAction::PRESS_REWIND); break;
                    case 7: port.joystick.trigger(GamePadAction::PRESS_FORWARD); break;
                    case 8: port.joystick.trigger(GamePadAction::PRESS_PLAY); break;
                        
                    default:
                        throw CoreError(CoreError::OPT_INV_ARG, "1...8");
                }
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "unpress" },
            .chelp  = { "Releases a joystick button" },
            .args   = { { .name = { "button", "Button number" } } },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                auto nr = parseNum(args.at("button"));
                
                switch (nr) {
                        
                    case 1: port.joystick.trigger(GamePadAction::RELEASE_FIRE); break;
                    case 2: port.joystick.trigger(GamePadAction::RELEASE_FIRE2); break;
                    case 3: port.joystick.trigger(GamePadAction::RELEASE_FIRE3); break;
                    case 4: port.joystick.trigger(GamePadAction::RELEASE_GREEN); break;
                    case 5: port.joystick.trigger(GamePadAction::RELEASE_YELLOW); break;
                    case 6: port.joystick.trigger(GamePadAction::RELEASE_REWIND); break;
                    case 7: port.joystick.trigger(GamePadAction::RELEASE_FORWARD); break;
                    case 8: port.joystick.trigger(GamePadAction::RELEASE_PLAY); break;
                        
                    default:
                        throw CoreError(CoreError::OPT_INV_ARG, "1...8");
                }
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "pull" },
            .ghelp  = { "Pulls the joystick" }
        });
        
        root.add({
            
            .tokens = { cmd, "pull", "left" },
            .chelp  = { "Pulls the joystick left" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.joystick.trigger(GamePadAction::PULL_LEFT);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "pull", "right" },
            .chelp  = { "Pulls the joystick right" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.joystick.trigger(GamePadAction::PULL_RIGHT);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "pull", "up" },
            .chelp  = { "Pulls the joystick up" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.joystick.trigger(GamePadAction::PULL_UP);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "pull", "down" },
            .chelp  = { "Pulls the joystick down" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.joystick.trigger(GamePadAction::PULL_DOWN);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "release" },
            .ghelp  = { "Release a joystick axis" }
        });
        
        root.add({
            
            .tokens = { cmd, "release", "x" },
            .chelp  = { "Releases the x-axis" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.joystick.trigger(GamePadAction::RELEASE_X);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "release", "y" },
            .chelp  = { "Releases the y-axis" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.joystick.trigger(GamePadAction::RELEASE_Y);
                
            }, .payload = {i}
        });
    }
    
    
    //
    // Peripherals (Mouse)
    //
    
    root.add({
        
        .tokens = { "mouse[n]" },
        .ghelp  = { "Mouse n" },
        .chelp  = { "Commands: mouse1, mouse2" }
    });
    
    for (isize i = 0; i <= 1; i++) {
        
        if (i == 0) cmd = registerComponent(controlPort1.mouse, rs::shadowed);
        if (i == 1) cmd = registerComponent(controlPort2.mouse, rs::shadowed);

        root.add({
            
            .tokens = { cmd, "press" },
            .ghelp  = { "Presses a mouse button" }
        });
        
        root.add({
            
            .tokens = { cmd, "press", "left" },
            .chelp  = { "Presses the left mouse button" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.mouse.pressAndReleaseLeft();
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "press", "middle" },
            .chelp  = { "Presses the middle mouse button" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.mouse.pressAndReleaseMiddle();
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "press", "right" },
            .chelp  = { "Presses the right mouse button" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                auto &port = (values[0] == 0) ? amiga.controlPort1 : amiga.controlPort2;
                port.mouse.pressAndReleaseRight();
                
            }, .payload = {i}
        });
    }
    
    
    //
    // Peripherals (Df0, Df1, Df2, Df3)
    //
    
    root.add({
        
        .tokens = { "df[n]" },
        .ghelp  = { "Floppy drive n" },
        .chelp  = { "Commands: df0, df1, df2, df3" }
    });
    
    for (isize i = 0; i <= 3; i++) {
        
        cmd = registerComponent(*df[i], rs::shadowed);

        if (i >= 1 && i <= 3) {
            
            root.add({
                
                .tokens = { cmd, "connect" },
                .chelp  = { "Connects the drive" },
                .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                    
                    emulator.set(Opt::DRIVE_CONNECT, true, values);
                    
                }, .payload = {i}
            });
            
            root.add({
                
                .tokens = { cmd, "disconnect" },
                .chelp  = { "Disconnects the drive" },
                .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                    
                    emulator.set(Opt::DRIVE_CONNECT, false, values);
                    
                }, .payload = {i}
            });
        }
        
        root.add({
            
            .tokens = { cmd, "eject" },
            .chelp  = { "Ejects a floppy disk" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                amiga.df[values[0]]->ejectDisk();
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "insert" },
            .chelp  = { "Inserts a floppy disk" },
            .args   = {
                { .name = { "path", "File path" } }
            },
                .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                    
                    auto path = host.makeAbsolute(args.at("path"));
                    amiga.df[values[0]]->swapDisk(path);
                    
                }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "protect" },
            .chelp  = { "Enables write protection" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                amiga.df[values[0]]->setFlag(DiskFlags::PROTECTED, true);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "unprotect" },
            .chelp  = { "Disables write protection" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                amiga.df[values[0]]->setFlag(DiskFlags::PROTECTED, false);
                
            }, .payload = {i}
        });
    }
    
    
    //
    // Peripherals (Cd0)
    //

    root.add({

        .tokens = { "cd0" },
        .ghelp  = { "CD-ROM drive (CD32, CDTV)" }
    });

    root.add({

        .tokens = { "cd0", "insert" },
        .chelp  = { "Inserts a disc" },
        .args   = {
            { .name = { "path", "Image file (ISO, BIN, or CUE)" } }
        },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            motherboard.insertDisc(host.makeAbsolute(args.at("path")));
        }
    });

    root.add({

        .tokens = { "cd0", "eject" },
        .chelp  = { "Ejects the disc" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            motherboard.ejectDisc();
        }
    });

    root.add({

        .tokens = { "cd0", "press" },
        .chelp  = { "Presses a media key (CDTV)" },
        .args   = {
            { .name = { "key", MediaKeyEnum::argList() } }
        },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            auto code = KeyCode(parseEnum<MediaKeyEnum>(args.at("key")));

            if (!motherboard.isCDTV()) {

                os << "Media keys are only available in the CDTV." << std::endl;
                return;
            }
            emulator.put(Command(Cmd::KEY_PRESS, KeyCmd { .keycode = code, .delay = 0.0 }));
            emulator.put(Command(Cmd::KEY_RELEASE, KeyCmd { .keycode = code, .delay = 0.5 }));
        }
    });


    //
    // Peripherals (Hd0, Hd1, Hd2, Hd3)
    //
    
    root.add({
        
        .tokens = { "hdcon[n]" },
        .ghelp  = { "Hard drive controller n" },
        .chelp  = { "Commands: hdcon0, hdcon1, hdcon2, hdcon3" }
    });
    
    for (isize i = 0; i <= 3; i++) {
        
        registerComponent(*amiga.hdcon[i], rs::shadowed);
    }
    
    root.add({
        
        .tokens = { "hd[n]" },
        .ghelp  = { "Hard drive n" },
        .chelp  = { "Commands: hd0, hd1, hd2, hd3" }
    });
    
    for (isize i = 0; i <= 3; i++) {
        
        cmd = registerComponent(*hd[i], rs::shadowed);

        root.add({
            
            .tokens = { cmd, "connect" },
            .chelp  = { "Connects the hard drive" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                emulator.set(Opt::HDC_CONNECT, true, values);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "disconnect" },
            .chelp  = { "Disconnects the hard drive" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                emulator.set(Opt::HDC_CONNECT, false, values);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "attach" },
            .chelp  = { "Attaches a hard drive image" },
            .args   = { { .name = { "path", "Hard drive image file" } } },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                // Make sure the hard-drive controller board is plugged in
                emulator.set(Opt::HDC_CONNECT, true, values);
                
                // Connect the drive
                auto path = host.makeAbsolute(args.at("path"));
                amiga.hd[values[0]]->init(path);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "geometry" },
            .chelp  = { "Changes the disk geometry" },
            .args   = {
                { .name = { "cylinders", "Number of cylinders" }, .flags = rs::keyval },
                { .name = { "heads", "Number of drive heads" }, .flags = rs::keyval },
                { .name = { "sectors", "Number of sectors per cylinder" }, .flags = rs::keyval },
            },
                .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                    
                    auto c = utl::parseNum(args.at("cylinders"));
                    auto h = utl::parseNum(args.at("heads"));
                    auto s = utl::parseNum(args.at("sectors"));
                    
                    amiga.hd[values[0]]->changeGeometry(c, h, s);
                    
                }, .payload = {i}
        });
        
        root.add({

            .tokens = { cmd, "persist" },
            .chelp  = { "Writes all changes back to the disk image" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                amiga.hd[values[0]]->persist();

            }, .payload = {i}
        });

        root.add({
            
            .tokens = { cmd, "protect" },
            .chelp  = { "Enables write protection" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                amiga.hd[values[0]]->setFlag(DiskFlags::PROTECTED, true);
                
            }, .payload = {i}
        });
        
        root.add({
            
            .tokens = { cmd, "unprotect" },
            .chelp  = { "Disables write protection" },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
                
                amiga.hd[values[0]]->setFlag(DiskFlags::PROTECTED, false);
                
            }, .payload = {i}
        });
    }
    
    
    //
    // Miscellaneous
    //
    
    RSCommand::currentGroup = "Miscellaneous";
    
    
    //
    // Miscellaneous (Config)
    //
    
    root.add({
        
        .tokens = { "config" },
        .ghelp  = { "Virtual machine configuration" },
        .chelp  = { "Displays the current configuration" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            amiga.exportConfig(os);
        }
    });
    
    root.add({
        
        .tokens = { "config", "diff" },
        .chelp  = { "Displays the difference to the default configuration" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            amiga.exportDiff(os);
        }
    });
    
    
    //
    // Miscellaneous (DMA Debugger)
    //
    
    cmd = registerComponent(xray);
    
    root.add({
        
        .tokens = { cmd, "open" },
        .chelp  = { "Opens the DMA debugger" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            emulator.set(Opt::XRAY_MODE, (i64)XRayMode::DMA);
        }
    });
    
    root.add({
        
        .tokens = { cmd, "close" },
        .chelp  = { "Closes the DMA debugger" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            emulator.set(Opt::XRAY_MODE, (i64)XRayMode::NONE);
        }
    });
    
    
    //
    // Miscellaneous (Logic Analyzer)
    //
    
    cmd = registerComponent(logicAnalyzer);
    
    
    //
    // Miscellaneous (Host)
    //
    
    cmd = registerComponent(host);
    
    root.add({
        
        .tokens = { cmd, "searchpath" },
        .chelp  = { "Sets the search path for media files" },
        .args   = { { .name = { "path", "File path" } } },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            auto path = fs::path(args.at("path"));
            host.setSearchPath(path);
        }
    });
    
    
    //
    // Miscellaneous (Remote server)
    //
    
    
    root.add({
        
        .tokens = { "server" },
        .ghelp  = { "Remote connections" },
        .chelp  = { "Displays a server status summary" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {
            
            dump(os, remoteManager, Category::State);
        }
    });
    
    cmd = registerComponent(remoteManager.rshServer);
    cmd = registerComponent(remoteManager.rpcServer);
    cmd = registerComponent(remoteManager.gdbServer);
    cmd = registerComponent(remoteManager.promServer);
    cmd = registerComponent(remoteManager.serServer);
    cmd = registerComponent(remoteManager.mcpServer);
}

}
