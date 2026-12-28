// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
extension MyController: NSMenuItemValidation {
    
    open func validateMenuItem(_ item: NSMenuItem) -> Bool {
        
        guard let emu = emu else { return true }

        let info = emu.info
        let powered = info.powered
        let running = info.running
        let paused = info.paused
        
        var dfn: FloppyDriveProxy { return emu.df(item.tag)! }
        var hdn: HardDriveProxy { return emu.hd(item.tag)! }
        
        func validateURLlist(_ list: [URL], image: NSImage) {
            
            let slot = item.tag & 0xFF
            
            if let url = MediaManager.getRecentlyUsedURL(slot, from: list) {
                item.title = url.lastPathComponent
                item.isHidden = false
                item.image = image
            } else {
                item.title = ""
                item.isHidden = true
                item.image = nil
            }
        }
        
        switch item.action {
            
            // Edit menu
        case #selector(MyController.grabMouseAction(_:)):
            // A disabled item ignores its hotkey
            item.keyEquivalent = pref.mouseHotkeyCharacter
            item.title = metal.gotMouse ? "Release Mouse" : "Capture Mouse"
            return metal.gotMouse ? pref.releaseMouseByPressing : pref.retainMouseByPressing
            
        case #selector(MyController.stopAndGoAction(_:)):
            item.title = running ? "Pause" : "Continue"
            return true
            
        case #selector(MyController.powerAction(_:)):
            item.title = powered ? "Power Off" : "Power On"
            return true
            
        case #selector(MyController.stepIntoAction(_:)),
            #selector(MyController.stepOverAction(_:)),
            #selector(MyController.stopAndGoAction(_:)):
            return paused
            
            // View menu
        case #selector(MyController.toggleStatusBarAction(_:)):
            item.title = statusBar ? "Hide Status Bar" : "Show Status Bar"
            return true
            
            // Keyboard menu
        case #selector(MyController.mapCapsLockWarpAction(_:)):
            item.state = myAppDelegate.mapCapsLockWarp ? .on : .off
            return true
            
            // Dfn menus
        case #selector(MyController.insertRecentDiskAction(_:)):
            validateURLlist(MediaManager.insertedFloppyDisks, image: smallDisk)
            return true
            
        case #selector(MyController.exportRecentDiskDummyAction(_:)):
            let empty = mm.getRecentlyExportedDiskURL(0, df: item.tag) == nil
            return dfn.info.hasDisk && !empty
            
        case #selector(MyController.exportRecentDiskAction(_:)):
            let urls = mm.getRecentlyExportedDiskURLs(df: item.tag >> 16)
            validateURLlist(urls, image: smallDisk)
            return true
            
        case #selector(MyController.ejectDiskAction(_:)),
            #selector(MyController.exportFloppyDiskAction(_:)):
            return dfn.info.hasDisk
            
        case #selector(MyController.writeProtectAction(_:)):
            item.state = dfn.info.hasProtectedDisk ? .on : .off
            return dfn.info.hasDisk
            
            // Cd0 menu
        case #selector(MyController.insertRecentDiscAction(_:)):
            validateURLlist(MediaManager.insertedDiscs, image: smallDisc)
            return true

        case #selector(MyController.ejectDiscAction(_:)):
            return emu.cd0.info.hasDisc

        case #selector(MyController.mediaKeyAction(_:)):
            return emu.running && isCDTV

        case #selector(MyController.remoteControlAction(_:)):
            return isCDTV

        case #selector(MyController.includedDisksDummyAction(_:)):
            return updateIncludedMedia(item, files: mediaFolder?.files(URL.diskSuffixes) ?? [], image: smallDisk,
                                       insert: #selector(MyController.insertIncludedDiskAction(_:)),
                                       add: #selector(MyController.addIncludedDisksAction(_:)))

        case #selector(MyController.includedDiscsDummyAction(_:)):
            return updateIncludedMedia(item, files: mediaFolder?.discs() ?? [], image: smallDisc,
                                       insert: #selector(MyController.insertIncludedDiscAction(_:)),
                                       add: #selector(MyController.addIncludedDiscsAction(_:)))

        case #selector(MyController.addIncludedDisksAction(_:)),
            #selector(MyController.addIncludedDiscsAction(_:)):
            return mydocument.rvm?.isReadOnly == false

            // Hdn menus
        case #selector(MyController.attachRecentHdrAction(_:)):
            validateURLlist(MediaManager.attachedHardDrives, image: smallHdr)
            return true
            
        case #selector(MyController.storageHdrDummyAction(_:)):
            // Everything below the separator is about the file (see below)
            item.submenu?.items.forEach {
                if $0.isSeparatorItem { $0.isHidden = hdn.url == nil }
            }
            return hdn.info.hasDisk
            
        case #selector(MyController.storageMemoryAction(_:)):
            item.state = hdn.url == nil ? .on : .off
            return hdn.info.hasDisk
            
        case #selector(MyController.storageFileAction(_:)):
            // A drive names its own file. One without a file is offered a new one.
            item.title = hdn.url?.lastPathComponent ?? "Image File..."
            item.image = hdn.url == nil ? nil : smallHdr
            item.state = hdn.url == nil ? .off : .on
            return hdn.info.hasDisk
            
        case #selector(MyController.persistHdrAction(_:)):
            item.isHidden = hdn.url == nil
            return hdn.info.dirty
            
        case #selector(MyController.writeProtectHdrAction(_:)):
            item.state = hdn.info.hasProtectedDisk ? .on : .off
            return hdn.info.hasDisk

        case #selector(MyController.bootableHdrAction(_:)):
            item.state = hdn.getFlag(.BOOTABLE) ? .on : .off
            return hdn.info.hasDisk

        case #selector(MyController.writeThroughHdrAction(_:)):
            item.isHidden = hdn.url == nil
            item.state = config.hdnWriteThrough(item.tag) != .NEVER ? .on : .off
            return hdn.url != nil
            
        default:
            // Don't return item.isEnabled. AppKit disables an item if nobody can handle its action
            // (e.g., if the settings window is in front). The item would stay disabled forever.
            return true
        }
    }
    
    // Indicates if the emulated machine has media keys
    var isCDTV: Bool { MotherboardModel(rawValue: config.motherboard) == .CDTV }

    func hideOrShowDriveMenus() {
        
        myAppDelegate.df0Menu.isHidden = !config.df0Connected
        myAppDelegate.df1Menu.isHidden = !config.df1Connected
        myAppDelegate.df2Menu.isHidden = !config.df2Connected
        myAppDelegate.df3Menu.isHidden = !config.df3Connected
        myAppDelegate.cd0Menu.isHidden = emu?.cd0.info.isConnected != true
        myAppDelegate.cd0Menu.submenu?.items.forEach {
            // The remote control, the media keys, and the separators are specific to the CDTV
            if $0.isSeparatorItem ||
                $0.action == #selector(MyController.mediaKeyAction(_:)) ||
                $0.action == #selector(MyController.remoteControlAction(_:)) {
                $0.isHidden = !isCDTV
            }
        }
        if !isCDTV { remoteControl?.closeIfOpen() }
        myAppDelegate.hd0Menu.isHidden = !config.hd0Connected
        myAppDelegate.hd1Menu.isHidden = !config.hd1Connected
        myAppDelegate.hd2Menu.isHidden = !config.hd2Connected
        myAppDelegate.hd3Menu.isHidden = !config.hd3Connected
    }
    
    //
    // Action methods (App menu)
    //
    
    @IBAction func settingsAction(_ sender: Any?) {
        
        if myAppDelegate.settingsController == nil {
            
            let sb = NSStoryboard(name: "Settings", bundle: nil)
            let id = "SettingsWindowController"
            
            myAppDelegate.settingsController =
            sb.instantiateController(withIdentifier: id) as? SettingsWindowController
        }
        
        if let sc = myAppDelegate.settingsController {
            
            sc.window?.level = .floating
            sc.showWindow(self)
            sc.window?.makeKeyAndOrderFront(nil)
            NSApp.activate(ignoringOtherApps: true)
        }
    }
    
    @IBAction func factorySettingsAction(_ sender: Any!) {
        
        let defaults = EmulatorProxy.defaults!
        
        // Power off the emulator if the user doesn't object
        if !askToPowerOff() { return }
        
        // Wipe out all settings
        defaults.removeAll()
        defaults.resetSearchPaths()
        defaults.save()
        
        // Apply new settings
        config.applyUserDefaults()
        pref.applyUserDefaults()
    }
    
    @IBAction func importScriptAction(_ sender: Any!) {
                
        myOpenPanel.configure(types: [ .retrosh ], prompt: "Import")
        myOpenPanel.open(for: window, { result in
            
            if result == .OK, let url = self.myOpenPanel.url {
                
                do {
                    // try self.mm.mount(url: url, allowedTypes: [.SCRIPT])
                    try self.mydocument.processScriptFile(url: url)
                } catch {
                    self.showAlert(.cantOpen(url: url), error: error, async: true)
                }
            }
        })
    }
    
    @IBAction func importWorkspaceAction(_ sender: Any!) {

        myOpenPanel.configure(types: [ .workspace ], prompt: "Import")
        myOpenPanel.open(for: window, { result in

            if result == .OK, let url = self.myOpenPanel.url {

                do {
                    try self.mydocument.importWorkspace(url: url)
                } catch {
                    self.showAlert(.cantOpen(url: url), error: error, async: true)
                }
            }
        })
    }

    //
    // Action methods (Machine menu)
    //
    
    @IBAction func inspectorAction(_ sender: Any!) {

        let tag = (sender as? NSMenuItem)?.tag ?? 0
        openInspector(panel: Inspector.Panel(rawValue: tag) ?? .cpu)
    }

    // Opens an inspector window or brings it to front if it is already open
    func openInspector(panel: Inspector.Panel) {

        if let inspector = inspectors.first(where: { $0.displayedPanel == panel }) {

            inspector.showWindow(self)
            return
        }

        if let inspector = panel.makeInspector(with: self) {

            inspectors.append(inspector)
            inspector.showAsWindow()
        }
    }
    
    func addDashboard(type: PanelType = .Combined) {
        
        let count = dashboards.count
        
        // Allow 24 dashboards at a time
        if count < 24 {
            
            let myStoryboard = NSStoryboard(name: "Dashboard", bundle: nil)
            
            if let newDashboard = myStoryboard.instantiateController(withIdentifier: "MyWindowController") as? Dashboard {
                
                dashboards.append(newDashboard)
                newDashboard.setController(self)
                newDashboard.showWindow(self)
                newDashboard.viewController?.type = type
                return
            }
        }
        
        NSSound.beep();
    }
    
    @IBAction func dashboardAction(_ sender: Any!) {
        
        if dashboards.isEmpty {
            addDashboard()
        } else {
            dashboards[0].showWindow(self)
        }
    }
    
    @IBAction func consoleAction(_ sender: Any!) {
        
        if renderer.console.isVisible {
            renderer.console.close(delay: 0.25)
        } else {
            renderer.console.open(delay: 0.25)
        }
    }
    
    @IBAction func takeSnapshotAction(_ sender: Any!) {
        
        // The flash comes when the snapshot has been saved (see snapshotDidSave)
        mydocument.takeSnapshot()
    }
    
    @IBAction func restoreSnapshotAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: false, for: "snapshots") else { return }

        do {
            try restoreLatestSnapshot()
        } catch {
            showAlert(.cantRestore, error: error)
        }
    }
    
    @IBAction func browseSnapshotsAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: false, for: "snapshots") else { return }

        if snapshotBrowser == nil {
            snapshotBrowser = SnapshotViewer(with: self, nibName: "SnapshotViewer")
        }
        snapshotBrowser?.showAsSheet()
    }
    
    @IBAction func loadSnapshotAction(_ sender: Any!) {
        
        myOpenPanel.configure(types: [ .snapshot ], prompt: "Restore")
        myOpenPanel.open(for: window, { result in
            
            if result == .OK, let url = self.myOpenPanel.url {
                
                do {
                    try self.emu?.amiga.loadSnapshot(url: url)
                } catch {
                    self.showAlert(.cantOpen(url: url), error: error, async: true)
                }
            }
        })
    }
    
    @IBAction func saveSnapshotAction(_ sender: Any!) {
        
        mySavePanel.configure(types: [ .snapshot ],
                              prompt: "Export",
                              title: "Export",
                              nameFieldLabel: "Export As:",
                              nameFieldStringValue: "workspace.vasnap")
        
        mySavePanel.open(for: window, { result in
            
            if result == .OK, let url = self.mySavePanel.url {
                
                do {
                    try self.emu?.amiga.saveSnapshot(url: url, compressor: self.pref.snapshotCompressor)
                } catch {
                    self.showAlert(.cantExport(url: url), error: error, async: true)
                }
            }
        })
    }
    
    @IBAction func takeScreenshotAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: true, for: "screenshots") else { return }

        // Take screenshot
        guard let screen = renderer.canvas.screenshot(source: pref.screenshotSource,
                                                      cutout: pref.screenshotCutout,
                                                      width: pref.screenshotWidth,
                                                      height: pref.screenshotHeight) else {
            
            warn("Failed to create screenshot")
            return
        }
        
        // Convert to Screenshot object
        let screenshot = Screenshot(screen: screen, format: pref.screenshotFormat)
        
        // Save into the RVM
        do {
            try mydocument.saveScreenshot(screenshot)
        } catch {
            showAlert(.cantSaveScreenshot, error: error)
        }
        
        // Create a visual effect
        // renderer.flash()
    }
    
    @IBAction func browseScreenshotsAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: false, for: "screenshots") else { return }

        if screenshotBrowser == nil {
            screenshotBrowser = ScreenshotViewer(with: self, nibName: "ScreenshotDialog")
        }
        screenshotBrowser?.showAsSheet()
    }
    
    
    //
    // Action methods (Edit menu)
    //
    
    @IBAction func paste(_ sender: Any!) {
        
        let pasteBoard = NSPasteboard.general
        guard let text = pasteBoard.string(forType: .string) else {
            
            warn("Cannot paste. No text in pasteboard")
            return
        }
        
        keyboard.autoType(text, max: 256)
    }
    
    @IBAction func grabMouseAction(_ sender: Any!) {
        
        metal.gotMouse ? metal.releaseMouse() : metal.retainMouse()
    }
    
    @IBAction func stopAndGoAction(_ sender: Any!) {
        
        if let emu = emu {
            if emu.running { emu.pauseAsync() } else { try? emu.runAsync() }
        }
    }
    
    @IBAction func stepIntoAction(_ sender: Any!) {
        
        emu?.stepInto()
    }
    
    @IBAction func stepOverAction(_ sender: Any!) {
        
        emu?.stepOver()
    }
    
    @IBAction func finishLineAction(_ sender: Any!) {
        
        emu?.finishLine()
    }
    
    @IBAction func finishFrameAction(_ sender: Any!) {
        
        emu?.finishFrame()
    }
    
    @IBAction func resetAction(_ sender: Any!) {
        
        emu?.hardResetAsync()
        try? emu?.runAsync()
    }
    
    @IBAction func powerAction(_ sender: Any!) {
        
        if emu?.poweredOn == true {
            
            emu?.powerOffAsync()
            
        } else {
            
            do {
                try emu?.runAsync()
            } catch {
                showAlert(.cantRun, error: error)
            }
        }
    }
    
    @IBAction func warpAction(_ sender: Any!) {
        
        switch Warp(rawValue: config.warpMode) {
            
        case .AUTO: config.warpMode = Warp.NEVER.rawValue
        case .NEVER: config.warpMode = Warp.ALWAYS.rawValue
        case .ALWAYS: config.warpMode = Warp.AUTO.rawValue
            
        default:
            fatalError()
        }
        
        statusBarIsDirty = true
        refreshStatusBar()
        myAppDelegate.settingsController?.refresh()
    }
    
    //
    // Action methods (View menu)
    //
    
    @IBAction
    func toggleStatusBarAction(_ sender: Any!) {
        
        showStatusBar(!statusBar)
    }
    
    //
    // Action methods (Keyboard menu)
    //
    
    @IBAction func stickyKeyboardAction(_ sender: Any!) {
        
        if virtualKeyboard == nil {
            virtualKeyboard = VirtualKeyboardController.make(parent: self)
        }
        if virtualKeyboard?.window?.isVisible == true {
            loginfo(.lifetime, "Virtual keyboard already open")
        } else {
            loginfo(.lifetime, "Opeining virtual keyboard as a window")
        }
        virtualKeyboard?.showAsWindow()
    }
    
    @IBAction func mapCapsLockWarpAction(_ sender: NSMenuItem!) {
        
        myAppDelegate.mapCapsLockWarp = !myAppDelegate.mapCapsLockWarp
        refreshStatusBar()
    }
    
    @IBAction func clearKeyboardMatrixAction(_ sender: Any!) {
        
        emu?.keyboard.releaseAll()
    }
    
    @IBAction func delKeyAction(_ sender: Any!) {
        
        type(keyCode: AmigaKeycode.delete)
    }
    
    @IBAction func helpKeyAction(_ sender: Any!) {
        
        type(keyCode: AmigaKeycode.help)
    }
    
    func type(keyCode: Int, completion: (() -> Void)? = nil) {
        
        Task { @MainActor in
            
            self.emu?.keyboard.press(keyCode)
            usleep(useconds_t(20000))
            self.emu?.keyboard.release(keyCode)
            completion?()
        }
    }
    
    //
    // Action methods (Floppy disk menus)
    //
    
    @IBAction func newDiskAction(_ sender: NSMenuItem!) {
        
        if let drive = emu?.df(sender.tag) {
            
            // Ask the user if a modified hard drive should be detached
            if !proceedWithUnsavedFloppyDisk(drive: drive) { return }
            
            let panel = FloppyCreator(with: self, nibName: "FloppyCreator")
            panel?.showSheet(forDrive: sender.tag)
        }
    }
    
    @IBAction func insertDiskAction(_ sender: NSMenuItem!) {
        
        if let drive = emu?.df(sender.tag) {
            
            // Ask the user if an unsafed disk should be replaced
            if !proceedWithUnsavedFloppyDisk(drive: drive) { return }
            
            myOpenPanel.configure(types: [.adf, .adz, .img, .dms, .exe, .zip ], prompt: "Insert")
            myOpenPanel.open(for: window, { result in
                
                if result == .OK, let url = self.myOpenPanel.url {
                    
                    let nr = sender.tag
                    DispatchQueue.main.async { self.mm.open(df: nr, url: url) }
                }
            })
        }
    }
    
    @IBAction func insertRecentDiskDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertRecentDiskAction(_ sender: NSMenuItem!) {
        
        let drive = sender.tag >> 16
        let slot = sender.tag & 0xFFFF
        
        insertRecentDiskAction(df: drive, slot: slot)
    }
    
    func insertRecentDiskAction(df n: Int, slot: Int) {
        
        loginfo(.media, "insertRecentDiskAction(df: \(n), slot: \(slot))")
                
        if let url = MediaManager.getRecentlyInsertedDiskURL(slot) {
            
            mm.open(df: n, url: url)
        }
    }
    
    @IBAction func writeProtectAction(_ sender: NSMenuItem!) {
        
        if let dfn = emu?.df(sender) {
            dfn.setFlag(.PROTECTED, value: !dfn.getFlag(.PROTECTED))
        }
    }
    
    @IBAction func exportRecentDiskDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func exportRecentDiskAction(_ sender: NSMenuItem!) {
        
        let drive = sender.tag >> 16
        let slot = sender.tag & 0xFFFF

        exportRecentAction(df: drive, slot: slot)
    }
    
    func exportRecentAction(df n: Int, slot: Int) {
        
        if let url = mm.getRecentlyExportedDiskURL(slot, df: n) {
            
            do {
                try mydocument.export(drive: n, to: url)
            } catch {
                showAlert(.cantExport(url: url), error: error)
            }
        }
    }
    
    @IBAction func clearRecentlyInsertedDisksAction(_ sender: NSMenuItem!) {
        
        MediaManager.clearRecentlyInsertedDiskURLs()
    }
    
    @IBAction func clearRecentlyExportedDisksAction(_ sender: NSMenuItem!) {
        
        mm.clearRecentlyExportedDiskURLs(df: sender.tag)
    }
    
    @IBAction func ejectDiskAction(_ sender: NSMenuItem!) {
        
        if let drive = emu?.df(sender.tag) {
            
            if proceedWithUnsavedFloppyDisk(drive: drive) {
                
                drive.eject()
                mm.clearRecentlyExportedDiskURLs(df: drive.info.nr)
            }
        }
    }
    
    @IBAction func exportFloppyDiskAction(_ sender: NSMenuItem!) {
        
        let exportPanel = DiskExporter(with: self, nibName: "DiskExporter")
        exportPanel?.showSheet(diskDrive: sender.tag)
    }
    
    //
    // Action methods (CD-ROM drive menu)
    //

    @IBAction func insertDiscAction(_ sender: NSMenuItem!) {

        myOpenPanel.configure(types: [ .iso, .cue, .bin, .zip ], prompt: "Insert")
        myOpenPanel.open(for: window, { result in

            if result == .OK, let url = self.myOpenPanel.url {
                DispatchQueue.main.async { self.mm.open(disc: url) }
            }
        })
    }

    @IBAction func insertRecentDiscDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertRecentDiscAction(_ sender: NSMenuItem!) {

        if let url = MediaManager.getRecentlyInsertedDiscURL(sender.tag) { mm.open(disc: url) }
    }

    @IBAction func ejectDiscAction(_ sender: NSMenuItem!) {

        mm.ejectDisc()
    }

    // Presses a media key of the CDTV. The tag contains the key code (see MediaKey).
    @IBAction func mediaKeyAction(_ sender: NSMenuItem!) {

        emu?.keyboard.press(sender.tag, delay: 0, duration: 0.1)
    }

    @IBAction func remoteControlAction(_ sender: Any!) {

        if remoteControl?.isOpen == true {

            remoteControl?.window?.orderFront(self)

        } else {

            remoteControl = RemoteController(with: self, nibName: "RemoteControl")
            remoteControl?.showAsWindow()
        }
    }

    //
    // Action methods (Included media)
    //

    // The media folder of the virtual machine (nil if the machine has not been saved yet)
    var mediaFolder: MediaFolder? { mydocument.rvm.map { MediaFolder(url: $0.mediaUrl) } }

    /* Updates one of the submenus listing the media that are kept in the virtual
     * machine. Returns false if there is nothing to offer: The machine has not
     * been saved yet, or it is write-protected and contains no media.
     */
    func updateIncludedMedia(_ item: NSMenuItem, files: [URL], image: NSImage, insert: Selector, add: Selector) -> Bool {

        item.submenu?.fill(media: files, tag: item.tag, image: image, insert: insert, add: add,
                           browse: #selector(MyController.browseIncludedMediaAction(_:)))

        return mydocument.rvm.map { !$0.isReadOnly || !files.isEmpty } ?? false
    }

    @IBAction func browseIncludedMediaAction(_ sender: NSMenuItem!) {

        guard let folder = mediaFolder else { return }

        do {
            if !FileManager.default.fileExists(atPath: folder.url.path) {

                try folder.create()
                mydocument.refreshRVM()
            }
            NSWorkspace.shared.open(folder.url)

        } catch {
            showAlert(.cantOpen(url: folder.url), error: error, async: true)
        }
    }

    // Lets the user choose media to be kept in the virtual machine
    func chooseIncludedMedia(_ suffixes: [String], proceed: @escaping ([URL]) -> Void) {

        let openPanel = MyOpenPanel()
        openPanel.configure(prompt: "Add")
        openPanel.allowedExtensions = suffixes + ["zip"]
        openPanel.panel.allowsMultipleSelection = true
        openPanel.open(for: window, { result in

            // Referring to the object keeps it alive. The panel doesn't own its delegate.
            let urls = openPanel.panel.urls
            if result == .OK { DispatchQueue.main.async { proceed(urls) } }
        })
    }

    func addIncludedMedia(_ suffixes: [String]) {

        guard let folder = mediaFolder else { return }

        chooseIncludedMedia(suffixes) { urls in

            do {
                for url in urls { try folder.add(url, suffixes: suffixes) }
            } catch {
                self.showAlert(.cantAddMedia, error: error, async: true)
            }

            // The folder may have been created
            self.mydocument.refreshRVM()
        }
    }

    @IBAction func includedDisksDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertIncludedDiskAction(_ sender: NSMenuItem!) {

        // The media of the virtual machine are not added to the recently used lists
        if let url = sender.representedObject as? URL {

            mm.open(df: sender.tag, url: url, options: [])

            // The files of the previous disk must not be offered for this one
            mm.clearRecentlyExportedDiskURLs(df: sender.tag)
        }
    }

    @IBAction func addIncludedDisksAction(_ sender: NSMenuItem!) { addIncludedMedia(URL.diskSuffixes) }

    @IBAction func includedDiscsDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertIncludedDiscAction(_ sender: NSMenuItem!) {

        if let url = sender.representedObject as? URL { mm.open(disc: url, options: []) }
    }

    @IBAction func addIncludedDiscsAction(_ sender: NSMenuItem!) {

        chooseIncludedMedia(URL.discSuffixes) { self.addIncludedDiscs($0) }
    }

    // Adds compact discs, one after the other
    private func addIncludedDiscs(_ urls: [URL]) {

        guard let url = urls.first, let folder = mediaFolder?.url else { return }

        func failure(_ error: Error) { showAlert(.cantAddMedia, error: error, async: true) }

        MediaArchive.open(url, suffixes: URL.discSuffixes, window: window, proceed: { file in

            let busy = MediaBusyBox("Copying...", window: self.window)

            Task { @MainActor in

                let error = await Task.detached(priority: .userInitiated) { () -> AppError? in

                    let exception = ExceptionWrapper()
                    withExtendedLifetime(file) {
                        RVMProxy.importDisc(file.url, to: folder, exception: exception)
                    }
                    return exception.fault == 0 ? nil : AppError(exception)
                }.value

                busy.close()
                self.mydocument.refreshRVM()
                if let error = error { failure(error) } else { self.addIncludedDiscs(Array(urls.dropFirst())) }
            }

        }, failure: failure)
    }

    //
    // Action methods (Hard drive menus)
    //
    
    @IBAction func newHdrAction(_ sender: NSMenuItem!) {
        
        if let drive = emu?.hd(sender.tag) {
            
            // Ask the user if an unsafed disk should be discarded
            if !proceedWithUnsavedHardDisk(drive: drive) { return }
            
            // Power off the emulator if the user doesn't object
            if !askToPowerOff() { return }
            
            let panel = HardDiskCreator(with: self, nibName: "HardDiskCreator")
            panel?.show(forDrive: drive.traits.nr)
        }
    }
    
    @IBAction func attachHdrAction(_ sender: NSMenuItem!) {
        
        if let drive = emu?.hd(sender.tag) {
            
            // Ask the user if an unsafed disk should be discarded
            if !proceedWithUnsavedHardDisk(drive: drive) { return }
            
            myOpenPanel.configure(types: [ .hdf, .hdz, .zip, .gzip ], prompt: "Attach")
            myOpenPanel.open(for: window, { result in
                
                if result == .OK, let url = self.myOpenPanel.url {
                    
                    let nr = sender.tag
                    DispatchQueue.main.async { self.mm.open(hd: nr, url: url) }
                }
            })
        }
    }
    
    @IBAction func attachRecentHdrDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func attachRecentHdrAction(_ sender: NSMenuItem!) {
        
        let drive = sender.tag >> 16
        let slot = sender.tag & 0xFFFF
        
        attachRecentHdrAction(hd: drive, slot: slot)
    }
    
    func attachRecentHdrAction(hd n: Int, slot: Int) {
        
        loginfo(.media, "attachRecentHdrAction(hd: \(n), slot: \(slot))")
        
        if let url = MediaManager.getRecentlyAttachedHdrURL(slot) {
            
            mm.open(hd: n, url: url)
        }
    }
    
    @IBAction func detachHdrAction(_ sender: NSMenuItem!) {
        
        do {
            try mm.detach(hd: sender.tag)
        } catch {
            showAlert(.cantDetach, error: error)
        }
    }
    
    @IBAction func storageHdrDummyAction(_ sender: NSMenuItem!) {}

    @IBAction func storageFileAction(_ sender: NSMenuItem!) {
        
        loginfo(.media, "storageFileAction(hd: \(sender.tag))")
        
        // A drive that lives in a file already is where it belongs
        if emu?.hd(sender)?.url != nil { return }
        
        // Ask for the file the disk is to live in from now on
        let nr = sender.tag
        
        mySavePanel.configure(types: [ .hdf, .hdz ],
                              prompt: "Save",
                              title: "Save",
                              nameFieldLabel: "Save As:",
                              nameFieldStringValue: "hd\(nr).hdf")
        
        mySavePanel.open(for: window, { result in
            
            if result == .OK, let url = self.mySavePanel.url {
                
                do {
                    try self.emu?.hd(nr)?.saveAs(url: url)
                } catch {
                    self.showAlert(.cantExport(url: url), error: error, async: true)
                }
            }
        })
    }

    @IBAction func storageMemoryAction(_ sender: NSMenuItem!) {
        
        loginfo(.media, "storageMemoryAction(hd: \(sender.tag))")
        
        do {
            try emu?.hd(sender)?.loadIntoMemory()
        } catch {
            showAlert(.cantLoadIntoMemory, error: error)
        }
    }

    @IBAction func persistHdrAction(_ sender: NSMenuItem!) {
        
        loginfo(.media, "persistHdrAction(hd: \(sender.tag))")
        
        emu?.hd(sender)?.persist()
    }
    
    @IBAction func clearRecentlyInsertedDiscsAction(_ sender: NSMenuItem!) {

        MediaManager.clearRecentlyInsertedDiscURLs()
    }

    @IBAction func clearRecentlyAttachedHdrsAction(_ sender: NSMenuItem!) {
        
        MediaManager.clearRecentlyAttachedHdrURLs()
    }
    
    @IBAction func exportHdrAction(_ sender: NSMenuItem!) {
        
        let exportPanel = DiskExporter(with: self, nibName: "DiskExporter")
        exportPanel?.showSheet(hardDrive: sender.tag)
    }
    
    @IBAction func configureHdrAction(_ sender: NSMenuItem!) {
        
        let panel = HardDiskConfigurator(with: self, nibName: "HardDiskConfigurator")
        panel?.show(forDrive: sender.tag)
    }
    
    @IBAction func writeProtectHdrAction(_ sender: NSMenuItem!) {
        
        if let hdn = emu?.hd(sender) {
            hdn.setFlag(.PROTECTED, value: !hdn.getFlag(.PROTECTED))
        }
    }

    @IBAction func bootableHdrAction(_ sender: NSMenuItem!) {

        if let hdn = emu?.hd(sender) {
            hdn.setFlag(.BOOTABLE, value: !hdn.getFlag(.BOOTABLE))
        }
    }

    @IBAction func writeThroughHdrAction(_ sender: NSMenuItem!) {
        
        let on = config.hdnWriteThrough(sender.tag) != .NEVER
        config.setHdnWriteThrough(sender.tag, mode: on ? .NEVER : .ON_IDLE)
    }
    
    //
    // Action methods (Window menu)
    //
    
    // Resizes the window such that every texture line hits a display line
    @IBAction func autoResizeWindow(_ sender: Any) {
        
        let height = renderer.canvas.visible.height * 2
        
        loginfo(.metal, "Old metal view: \(metal.frame)")
        loginfo(.metal, "Visible texture lines: \(height)")
        
        adjustWindowSize(height: height)
        
        loginfo(.metal, "New metal view: \(metal.frame)")
    }
}
