// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class MyController: NSWindowController, MessageListener {
    
    var pref: Preferences { return myAppDelegate.pref }
    
    // Reference to the connected document
    var mydocument: MyDocument!
    var initialized: Bool { return mydocument != nil }
    
    // File panels
    let myOpenPanel = MyOpenPanel()
    let mySavePanel = MySavePanel()
    
    // Emulator proxy (bridge between the Swift frontend and the C++ backend)
    var emu: EmulatorProxy? { return mydocument.emu }
    
    // Media manager (handles the import and export of media files)
    var mm: MediaManager { return mydocument.mm }
    
    // Auxiliary windows of this emulator instance
    var inspectors: [Inspector] = []
    var dashboards: [Dashboard] = []
    
    // Settings panel
    var settings: SettingsWindowController? { myAppDelegate.settingsController }
    
    // Snapshot and screenshot browsers
    var snapshotBrowser: SnapshotViewer?
    var screenshotBrowser: ScreenshotViewer?
    
    // The current emulator configuration
    var config: Configuration!
    
    // Audio Engine
    var macAudio: MacAudio!
    
    // Game pad manager
    var gamePadManager: GamePadManager!
    var gamePad1: GamePad? { return gamePadManager.gamePads[config.gameDevice1] }
    var gamePad2: GamePad? { return gamePadManager.gamePads[config.gameDevice2] }
    
    // Keyboard controller
    var keyboard: KeyboardController!
    
    // Virtual keyboard
    var virtualKeyboard: VirtualKeyboardController?

    // Remote control (CDTV)
    var remoteControl: RemoteController?
    
    // Speedometer to measure clock frequence and frames per second
    var speedometer = Speedometer()
    
    // Indicates if the CPU is halted
    var jammed: Bool { emu?.cpu.info.halt ?? false }
    
    // Remembers if audio is muted
    var muted = false
    
    // Indicates if a status bar is shown
    var statusBar = true
    
    // Information message shown in the status bar
    var infoText: String?
    var infoText2: String?
    
    // Pictograms for being used in NSMenuItems (MOVE TO AppDelegate)
    var smallDisk = Symbol.get(.floppy35, size: 16)
    var smallDisc = Symbol.get(.cdrom, size: 16)
    var smallHdr = Symbol.get(.harddrive, size: 16)
    
    // Serial input and output
    var serialIn = ""
    var serialOut = ""
    
    // Remembers the running state for the pauseInBackground feature
    var pauseInBackgroundSavedState = false
    
    //
    // Outlets
    //
    
    // Main screen
    @IBOutlet weak var metal: MetalView!
    
    var renderer: Renderer!
    
    // Status bar
    @IBOutlet weak var powerLED: NSButton!
    @IBOutlet weak var ledSlot0: NSButton!
    @IBOutlet weak var ledSlot1: NSButton!
    @IBOutlet weak var letSlot2: NSButton!
    @IBOutlet weak var ledSlot3: NSButton!
    @IBOutlet weak var cylSlot0: NSTextField!
    @IBOutlet weak var cylSlot1: NSTextField!
    @IBOutlet weak var cylSlot2: NSTextField!
    @IBOutlet weak var cylSlot3: NSTextField!
    @IBOutlet weak var iconSlot0: NSButton!
    @IBOutlet weak var iconSlot1: NSButton!
    @IBOutlet weak var iconSlot2: NSButton!
    @IBOutlet weak var iconSlot3: NSButton!
    
    @IBOutlet weak var haltIcon: NSButton!
    @IBOutlet weak var trackIcon: NSButton!
    @IBOutlet weak var serverIcon: NSButton!
    @IBOutlet weak var muteIcon: NSButton!
    @IBOutlet weak var amigaKeyIcon: NSButton!
    
    @IBOutlet weak var warpIcon: NSButton!
    @IBOutlet weak var activityType: NSPopUpButton!
    @IBOutlet weak var activityInfo: NSTextField!
    @IBOutlet weak var activityBar: NSLevelIndicator!
    @IBOutlet weak var speedStepper: NSStepper!
    
    // Toolbar
    var toolbar: MyToolbar { (window?.toolbar as? MyToolbar)! }
    
    // Quick-access references
    var ledSlot: [NSButton]!
    var cylSlot: [NSTextField]!
    var iconSlot: [NSButton]!
    
    // Slot assignments
    var drv: [Int?] = Array(repeating: nil, count: 9)
    var drvLED: [NSButton?] = Array(repeating: nil, count: 9)
    var drvCyl: [NSTextField?] = Array(repeating: nil, count: 9)
    var drvIcon: [NSButton?] = Array(repeating: nil, count: 9)
    
    // Refresh status
    var statusBarIsDirty = true
    var settingsAreDirty = false
}

extension MyController {

    //
    // Initializing
    //
    
    override open func windowDidLoad() {
        
        if !initialized { commonInit() }
    }
    
    func commonInit() {
        
        loginfo(.lifetime)
        assert(!initialized, "Double-initialization of MyController")
        
        mydocument = document as? MyDocument
        config = Configuration(with: self)
        macAudio = MacAudio(with: self)
        
        ledSlot = [ ledSlot0, ledSlot1, letSlot2, ledSlot3 ]
        cylSlot = [ cylSlot0, cylSlot1, cylSlot2, cylSlot3 ]
        iconSlot = [ iconSlot0, iconSlot1, iconSlot2, iconSlot3 ]
        
        // Create toolbar
        window?.toolbar = MyToolbar(controller: self)
        
        // Create keyboard controller
        keyboard = KeyboardController(parent: self)
        assert(keyboard != nil, "Failed to create keyboard controller")
        
        // Create game pad manager
        gamePadManager = GamePadManager(parent: self)
        assert(gamePadManager != nil, "Failed to create game pad manager")
        
        // Setup renderer
        renderer = Renderer(view: metal,
                            device: MTLCreateSystemDefaultDevice()!,
                            controller: self)
        
        // Setup window
        configureWindow()
        
        // Launch the emulator
        launch()
        
        // Load the shared preferences on the very first document window
        if !myAppDelegate.prefsLoaded {
            
            pref.applyUserDefaults()
            myAppDelegate.prefsLoaded = true
        }

        // Apply all instance-specific user defaults
        config.applyUserDefaults()

        // Start receiving game pad events
        gamePadManager.registerWithBackend()
        
        do {
            
            // Press the virtual power switch
            emu?.powerOnAsync()
            
            // Start emulation
            try emu?.runAsync()
            
        } catch {
            
            // Switch off
            emu?.powerOffAsync()
        }
        
        // Update toolbar
        toolbar.validateVisibleItems()
        
        // Update status bar
        // refreshStatusBar()
    }
    
    func configureWindow() {
        
        // Add status bar
        window?.autorecalculatesContentBorderThickness(for: .minY)
        window?.setContentBorderThickness(32.0, for: .minY)
        statusBar = true
        
        // Adjust size
        // autoResizeWindow(self)
        adjustWindowSize()
        window?.windowController?.shouldCascadeWindows = false // true ?!
        
        // Enable auto-save for window coordinates
        // let name = NSWindow.FrameAutosaveName("dirkwhoffmann.de.vAmiga.window")
        // window?.setFrameAutosaveName(name)
        
        // Enable fullscreen mode
        window?.collectionBehavior = .fullScreenPrimary
    }
    
    func launch() {
        
        do {
            
            if BuildSettings.msgCallback {
                
                // Messages arrive on the main thread, through processMessage
                try emu?.launch(listener: self)
                
            } else {
                
                try emu?.launch()
            }

            // Keep the saved games of the CD32 in a file
            if let url = UserDefaults.nvramUrl { emu?.mem.setNvramPath(url) }

            // Keep the bookmarks and preferences of the CDTV in a file
            if let url = UserDefaults.batteryRamUrl { emu?.mem.setBatteryRamPath(url) }

        } catch {
            
            // Something terrible happened
            mydocument.showLaunchAlert(error: error)
        }
    }
    
    //
    // Timer and message processing
    //
    
    func update(frames: Int64) {
        
        // Process pending game pad events
        myAppDelegate.gamepads.poll()

        guard let emu = emu else { return }
        
        // Refresh the settings if the configuration has changed (once per frame)
        if settingsAreDirty {
            settingsAreDirty = false
            settings?.refresh()
        }
        
        if frames % 5 == 0 {
            
            // Animate the inspectors
            for inspector in inspectors { inspector.continuousRefresh() }
            
            // Animate the dashboards
            for dashboard in dashboards { dashboard.continuousRefresh() }
        }
        
        // Do less times...
        if frames % 16 == 0 {
            
            updateSpeedometer()
        }
        
        // Do less times...
        if frames % 32 == 0 {
            
            // Disks are written without a message. Saving clears the flags.
            if emu.df0.getFlag(.MODIFIED) ||
                emu.df1.getFlag(.MODIFIED) ||
                emu.df2.getFlag(.MODIFIED) ||
                emu.df3.getFlag(.MODIFIED) ||
                emu.hd0.getFlag(.MODIFIED) ||
                emu.hd1.getFlag(.MODIFIED) ||
                emu.hd2.getFlag(.MODIFIED) ||
                emu.hd3.getFlag(.MODIFIED) {
                mydocument.noteChange()
            }

            // Forget unsaved changes if the user opted out of the "save changes?" sheet
            if pref.closeWithoutAsking && mydocument.isDocumentEdited {
                mydocument.updateChangeCount(.changeCleared)
            }
        }
        
        // Do lesser times...
        if frames % 256 == 0 {
            
            // Let the cursor disappear in fullscreen mode
            if renderer.fullscreen &&
                CGEventSource.secondsSinceLastEventType(.combinedSessionState,
                                                        eventType: .mouseMoved) > 1.0 {
                NSCursor.setHiddenUntilMouseMoves(true)
            }
        }
    }
    
    // Receives the messages of the emulator (see MessageListener)
    func processMessage(_ msg: Message, attachment: String, exception: ExceptionWrapper?) {
        
        process(message: msg, attachment: attachment, exception: exception)
    }
    
    func process(message msg: Message, attachment attachedString: String, exception: ExceptionWrapper?) {
        
        MainActor.assertIsolated()
        
        guard let emu = emu else { return }
        var value: Int { return Int(msg.value) }
        var value2: Int { return Int(msg.value2) }
        // RetroShell messages carry the id of the emitting shell (0 = main shell)
        var isMainShell: Bool { return msg.value == 0 }
        var nr: Int { return Int(msg.drive.nr) }
        var cyl: Int { return Int(msg.drive.value) }
        var pc: Int { return Int(msg.cpu.pc) }
        var pcHex: String { return String(format: "%X", pc) }
        var vector: Int { return Int(msg.cpu.vector) }
        var volume: Int { return Int(msg.drive.volume) }
        var pan: Int { return Int(msg.drive.pan) }
        var acceleration: Double { return Double(msg.value == 0 ? 1 : msg.value) }
        var pos: String { return "(\(emu.amiga.info.vpos),\(emu.amiga.info.hpos))" }

        switch msg.type {
            
        case .CONFIG:
            
            // The settings are refreshed once per frame (see update(frames:))
            statusBarIsDirty = true
            settingsAreDirty = true

            // A different model may come with a CD-ROM drive
            if msg.config.option < 0 || msg.config.option == Option.MOBO_MODEL.rawValue {

                hideOrShowDriveMenus()
                assignSlots()
            }

            if let exception = exception {

                // This is an internal error, which only goes to the log
                let cfg = msg.config
                var item = "configuration scheme"
                if cfg.option >= 0 {
                    item = EmulatorProxy.key(forOption: Int(cfg.option)) + " = \(cfg.value)"
                    if cfg.id >= 0 { item += " (component \(cfg.id))" }
                }
                warn("Failed to change the configuration. \(item): \(exception.what)")

            } else if msg.config.option < 0 || emu.amiga.isWorkspaceOption(Int(msg.config.option)) {

                // A setting of the workspace has changed (a scheme changes several)
                mydocument.noteChange()
            }

        case .POWER:
            myAppDelegate.updateSleepPrevention()
            
            if value != 0 {

                // The setup is complete. From now on, changes need saving.
                mydocument.setupDidFinish()

                let delay = document?.fileURL != nil ? 1.5 : 1.5
                renderer.canvas.open(delay: delay)
                
                if let url = mydocument.launchURL {

                    if url.isRVM {
                        do { try mydocument.loadRVM() } catch {
                            showAlert(.cantOpen(url: url), error: error, async: true)
                        }
                    } else if url.isWorkspace {
                        do { try mydocument.importWorkspace(url: url) } catch {
                            showAlert(.cantOpen(url: url), error: error, async: true)
                        }
                    } else if url.isFloppyDiskImage || MediaArchive.isArchive(url) {
                        mm.open(df: 0, url: url, options: [.remember, .force])
                    } else if url.isDiscImage {
                        mm.open(disc: url)
                    } else if url.isHardDiskImage {
                        try? mm.mount(hd: 0, url: url, options: [.remember, .force])
                    }
                    mydocument.launchURL = nil
                }

                /* Run the --exec commands, in the first machine only. They are
                 * queued behind the workspace script (if any), so they apply on
                 * top of the loaded configuration.
                 */
                for command in myAppDelegate.takeLaunchCommands() {
                    emu.retroShell.execute(command)
                }
                
                virtualKeyboard = nil
                serialIn = ""
                serialOut = ""
            }
            
            clearInfo()
            settings?.refresh()
            
        case .RUN:
            myAppDelegate.updateSleepPrevention()
            toolbar.updateToolbar()
            statusBarIsDirty = true
            clearInfo()

        case .PAUSE:
            myAppDelegate.updateSleepPrevention()
            toolbar.updateToolbar()
            statusBarIsDirty = true

        case .STEP:
            clearInfo()

        case .RESET:
            clearInfo()

        case .RSH_CLOSE:
            if isMainShell { renderer.console.close(delay: 0.25) }
            
        case .RSH_UPDATE:
            if isMainShell { renderer.console.isDirty = true }

        case .RSH_SWITCH:
            break
            
        case .RSH_WAIT:
            if isMainShell { renderer.console.isDirty = true }
            
        case .RSH_ERROR:
            if isMainShell { NSSound.beep(); renderer.console.isDirty = true }
            
        case .RSH_DONE:
            break

        case .RSH_EXPORT:
            break;
            
        case .SHUTDOWN:
            shutDown()
            
        case .ABORT:
            loginfo(.shutdown, "Aborting with exit code \(value)")
            exit(Int32(value))
            
        case .MUTE:
            muted = value != 0
            statusBarIsDirty = true
            
        case .EASTER_EGG, .WARP, .TRACK:
            statusBarIsDirty = true
            
        case .POWER_LED_ON:
            powerLED.image = NSImage(named: "ledRed")
            
        case .POWER_LED_DIM:
            powerLED.image = NSImage(named: "ledBlack")
            
        case .POWER_LED_OFF:
            powerLED.image = NSImage(named: "ledGrey")
            
        case .XRAY:
            break
            
        case .VIDEO_FORMAT:
            renderer.canvas.updateTextureRect()
            
        case .OVERCLOCKING:
            speedometer.acceleration = acceleration
            activityBar.maxValue = 140.0 * acceleration
            activityBar.warningValue = 77.0 * acceleration
            activityBar.criticalValue = 105.0 * acceleration
            
        case .GUARD_UPDATED:
            break

        case .BREAKPOINT_REACHED:
            setInfo("Breakpoint reached", "Interrupted at address \(pcHex)")
            
        case .WATCHPOINT_REACHED:
            setInfo("Watchpoint reached", "Interrupted at address \(pcHex)")
            
        case .CATCHPOINT_REACHED:
            let name = emu.cpu.vectorName(vector)!
            setInfo("Exception vector catched", "Caught vector \(vector) (\(name))")
            
        case .COPPERBP_REACHED:
            setInfo("Copper breakpoint reached", "Interrupted at address \(pcHex)")
            
        case .COPPERWP_REACHED:
            setInfo("Copper watchpoint reached", "Interrupted at address \(pcHex)")
            
        case .SWTRAP_REACHED:
            setInfo("Software trap reached at address \(pc)", "Interrupted at address \(pcHex)")
            
        case .BEAMTRAP_REACHED:
            setInfo("Beamtrap reached", "Interrupted at location \(pos)")
            
        case .EOF_REACHED:
            setInfo("End of frame reached", "Interrupted at location \(pos)")
            
        case .EOL_REACHED:
            setInfo("End of line reached", "Interrupted at location \(pos)")
            
        case .CPU_HALT:
            statusBarIsDirty = true
            
        case .VIEWPORT:
            renderer.canvas.updateTextureRect(hstrt: Int(msg.viewport.hstrt),
                                              vstrt: Int(msg.viewport.vstrt),
                                              hstop: Int(msg.viewport.hstop),
                                              vstop: Int(msg.viewport.vstop))

        case .AUDBUF_OVERFLOW, .AUDBUF_UNDERFLOW, .MEM_LAYOUT:
                break

        case .DRIVE_CONNECT:
            
            if msg.value != 0 {
                
                hideOrShowDriveMenus()
                assignSlots()
                statusBarIsDirty = true
                
            } else {
                
                hideOrShowDriveMenus()
                assignSlots()
                statusBarIsDirty = true
            }
            
        case .DRIVE_SELECT:
            statusBarIsDirty = true
            
        case .DRIVE_READ:
            statusBarIsDirty = true
            
        case .DRIVE_WRITE:
            statusBarIsDirty = true
            
        case .DRIVE_LED:
            statusBarIsDirty = true
            
        case .DRIVE_MOTOR:
            statusBarIsDirty = true
            
        case .DRIVE_STEP:
            macAudio.playSound(MacAudio.Sounds.step, volume: volume, pan: pan)
            statusBarIsDirty = true
            
        case .DRIVE_POLL:
            macAudio.playSound(MacAudio.Sounds.step, volume: volume, pan: pan)
            statusBarIsDirty = true
            
        case .DISK_INSERT:
            macAudio.playSound(MacAudio.Sounds.insert, volume: volume, pan: pan)
            statusBarIsDirty = true
            if exception == nil { mydocument.noteChange() }

        case .DISK_EJECT:
            macAudio.playSound(MacAudio.Sounds.eject, volume: volume, pan: pan)
            statusBarIsDirty = true
            mydocument.noteChange()

        case .DISK_PROTECTED:
            statusBarIsDirty = true
            mydocument.noteChange()
            
        case .HDC_CONNECT:
            
            hideOrShowDriveMenus()
            assignSlots()
            statusBarIsDirty = true
            
            /*
            if msg.value != 0 {
                
                hideOrShowDriveMenus()
                assignSlots()
                statusBarIsDirty = true
                
            } else {
                
                hideOrShowDriveMenus()
                assignSlots()
                statusBarIsDirty = true
            }
            */
            
        case .HDC_STATE:
            statusBarIsDirty = true
            
        case .HDR_ATTACH, .HDR_DETACH:
            if exception == nil { mydocument.noteChange() }
            
        case .HDR_STEP:
            macAudio.playSound(MacAudio.Sounds.move, volume: volume, pan: pan)
            statusBarIsDirty = true
            
        case .HDR_IDLE, .HDR_READ:
            statusBarIsDirty = true
            
        case .HDR_WRITE:
            statusBarIsDirty = true
            
        case .CD_INSERT, .CD_EJECT:
            statusBarIsDirty = true
            mydocument.noteChange()

        case .CD_STATE:
            statusBarIsDirty = true

        case .MON_SETTING:
            renderer.process(message: msg)

        case .SHADER_SETTING:
            break // Only used by Silicium
            
        case .CTRL_AMIGA_AMIGA:
            resetAction(self)

        case .KB_PRESS, .KB_RELEASE:
            virtualKeyboard?.refreshIfVisible()

        case .KB_LOCK, .KB_UNLOCK:
            virtualKeyboard?.refreshIfVisible()
            statusBarIsDirty = true
            
        case .SER_IN:
            var c = emu.serialPort.readIncomingPrintableByte()
            while c != -1 {
                serialIn += String(UnicodeScalar(UInt8(c)))
                c = emu.serialPort.readIncomingPrintableByte()
            }
            
        case .SER_OUT:
            var c = emu.serialPort.readOutgoingPrintableByte()
            while c != -1 {
                serialOut += String(UnicodeScalar(UInt8(c)))
                c = emu.serialPort.readOutgoingPrintableByte()
            }
            
        case .SNAPSHOT_RESTORED:
            if exception == nil { mydocument.noteChange() }
            renderer.flash(steps: 40)
            hideOrShowDriveMenus()
            assignSlots()
            statusBarIsDirty = true
            
        case .SNAPSHOT_SAVED:
            mydocument.snapshotDidSave(error: exception.map { AppError($0) })

        case .HIBERNATED:
            mydocument.hibernateDidFinish(error: exception.map { AppError($0) })

        case .RVM_CHANGED:
            mydocument.rvmDidChange()

        case .RVM_UPDATED:
            mydocument.refreshRVM()

        case .WORKSPACE_LOADED:
            mydocument.workspaceDidLoad()
            
        case .SHAKING:
            if pref.releaseMouseByShaking {
                metal.releaseMouse()
            }
            
        case .SRV_STATE:
            statusBarIsDirty = true
            settings?.refresh()

        case .SRV_RECEIVE, .SRV_SEND:
            break
            
        case .ALARM:
            loginfo(.events, "Received Alarm \(msg.value)")
            
        case .ROM_LOADED:
            // A failure is reported to the caller of the load function
            statusBarIsDirty = true
            if exception == nil { mydocument.noteChange() }
            
        case .HDR_IMPORTED, .STOP:
            // Results of requests that this app does not send
            break
            
        case .QUEUE_FULL:
            warn("The command queue is full. Commands are dropped.")
            
        default:
            // A message that this app does not know must not bring it down
            warn("Unknown message: \(msg)")
        }
        
        // Pass message to all open auxiliary panels
        for inspector in inspectors { inspector.processMessage(msg) }
        for dashboard in dashboards { dashboard.processMessage(msg) }

        // print("=== AFTER process(message === \(Date())")
    }
    
    func setInfo(_ text: String?, _ text2: String? = nil) {
        
        infoText = text
        infoText2 = text2
        statusBarIsDirty = true
    }
    
    func clearInfo() {
        
        infoText = nil
        infoText2 = nil
    }
}
