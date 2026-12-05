// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import UniformTypeIdentifiers

extension UTType {
    
    static let rvm = UTType("de.dirkwhoffmann.rvm")!
    static let workspace = UTType("de.dirkwhoffmann.retro.vamiga")!
    static let snapshot = UTType("de.dirkwhoffmann.retro.vasnap")!
    static let retrosh = UTType("de.dirkwhoffmann.retro.retrosh")!
    static let adf = UTType("public.retro.adf")!
    static let adz = UTType("public.retro.adz")!
    static let dms = UTType("public.retro.dms")!
    static let exe = UTType("public.retro.exe")!
    static let hdf = UTType("public.retro.hdf")!
    static let hdz = UTType("public.retro.hdz")!
    static let img = UTType("public.retro.img")!
}

@MainActor
class MyDocument: NSDocument {
    
    // The window controller of this document
    var controller: MyController { return windowControllers.first as! MyController }
    
    var console: Console { return controller.renderer.console }
    var canvas: Canvas { return controller.renderer.canvas }
    var pref: Preferences { return myAppDelegate.pref }
    
    // Optional media URL provided on app launch
    var launchURL: URL?
    
    // The media manager for this document
    var mm: MediaManager!
    
    // Gateway to the core emulator
    var emu: EmulatorProxy?
    
    // The RVM this document is stored in (nil if it has not been saved yet)
    private(set) var rvm: RVMProxy?

    // Resumed when the core has finished saving a workspace
    private var workspaceSaved: CheckedContinuation<AppError?, Never>?

    // The maximum number of snapshots an RVM keeps
    static let maxSnapshots: Int = 16

    /* The snapshots stored in the RVM, oldest first. This is a main thread
     * copy of the manifest's list, which the emulator thread modifies while it
     * saves a snapshot (see refreshSnapshots).
     */
    private(set) var snapshots: [RVMSnapshot] = []

    // The RVM the emulator thread is saving a snapshot into (nil if none)
    private var snapshotRVM: RVMProxy?
    var savingSnapshot: Bool { snapshotRVM != nil }

    //
    // Initializing
    //
    
    override init() {
        
        loginfo(.lifetime)
        
        super.init()
                
        // Check for Metal support
        if MTLCreateSystemDefaultDevice() == nil {
            
            showAlert(.noMetalSupport)
            NSApp.terminate(self)
            return
        }
        
        // Create the media manager
        mm = MediaManager(with: self)
        
        // Register all GUI related user defaults
        EmulatorProxy.defaults.registerUserDefaults()
        
        // Load the user default settings
        EmulatorProxy.defaults.load()

        // Locate the Roms the emulator installs at startup
        UserDefaults.setupRomLibrary()
        
        // Create an emulator instance
        emu = EmulatorProxy()
    }
    
    override class var autosavesInPlace: Bool {
        
        return false
    }
    
    override open func makeWindowControllers() {
        
        loginfo(.lifetime)
        
        let controller = MyController(windowNibName: "MyDocument")
        self.addWindowController(controller)
    }
    
    override func canClose(withDelegate delegate: Any,
                           shouldClose shouldCloseSelector: Selector?,
                           contextInfo: UnsafeMutableRawPointer?) {
        
        // Skip the "save changes?" sheet if the user opted out of it
        if pref.closeWithoutAsking { updateChangeCount(.changeCleared) }
        
        super.canClose(withDelegate: delegate,
                       shouldClose: shouldCloseSelector,
                       contextInfo: contextInfo)
    }
    
    func shutDown() {
        
        loginfo(.shutdown, "Remove proxy...")
        
        // The core lets go of the RVM before the document does
        try? emu?.amiga.unlinkRVM()

        emu?.kill()
        emu = nil
        
        loginfo(.shutdown, "Done")
    }
    
    //
    // Loading
    //
    
    override open func read(from url: URL, ofType typeName: String) throws {
        
        loginfo(.media)

        /* Only RVMs are opened as documents. The workspace is loaded once
         * the emulator has powered up (see MyController).
         */
        if typeName == UTType.rvm.identifier {

            do {
                let opened = try RVMProxy.open(url: url)

                // Documents are read on the main thread (concurrent reading is not enabled)
                MainActor.assumeIsolated { rvm = opened }

            } catch let error as AppError {
                throw NSError(error: error)
            }
        }
    }
    
    override open func revert(toContentsOf url: URL, ofType typeName: String) throws {
        
        loginfo(.media)
        
        do {
            try setRVM(RVMProxy.open(url: url))
            try loadRVM()
            fileModificationDate = (try? url.resourceValues(forKeys: [.contentModificationDateKey]))?.contentModificationDate

        } catch let error as AppError {
            
            throw NSError(error: error)
        }
    }
    
    //
    // Saving
    //
    
    /* Save (from the menu or the "save changes?" sheet) can't write into a
     * read-only RVM. Ask for a new location instead, as Save As does.
     */
    override func save(withDelegate delegate: Any?,
                       didSave didSaveSelector: Selector?,
                       contextInfo: UnsafeMutableRawPointer?) {

        if rvm?.isReadOnly == true {
            runModalSavePanel(for: .saveAsOperation,
                              delegate: delegate,
                              didSave: didSaveSelector,
                              contextInfo: contextInfo)
        } else {
            super.save(withDelegate: delegate,
                       didSave: didSaveSelector,
                       contextInfo: contextInfo)
        }
    }

    override func save(to url: URL, ofType typeName: String, for saveOperation: NSDocument.SaveOperationType) async throws {
        
        loginfo(.media, "url = \(url)")
        
        if typeName == UTType.rvm.identifier {
            
            /* Write into the open RVM if it is the destination. Otherwise
             * (first save, Save As, Save To), create a new one. Creating
             * replaces whatever is stored under the URL, which must never
             * happen to the RVM the hard drives may be sitting on.
             */
            let target: RVMProxy
            do {
                if let rvm = rvm, rvm.url.standardizedFileURL == url.standardizedFileURL {
                    target = rvm
                } else {
                    target = try RVMProxy.create(url: url, name: url.deletingPathExtension().lastPathComponent)
                }
            } catch let error as AppError {
                throw NSError(error: error)
            }

            // Save the workspace. The emulator thread does the work and uses
            // the RVM until the core reports completion.
            if let emu = emu {
                let error = await withCheckedContinuation { (continuation: CheckedContinuation<AppError?, Never>) in
                    workspaceSaved = continuation
                    emu.amiga.saveWorkspaceAsync(toRVM: target)
                }
                if let error = error { throw NSError(error: error) }
            }

            /* Take the snapshots along to a new RVM. A snapshot requested
             * before the workspace was saved has been saved by now, as the
             * emulator thread processes requests in order, and no new one is
             * started while a workspace is being saved (see takeSnapshot).
             */
            if let source = rvm, source !== target, source.snapshotCount > 0 {
                do {
                    try target.copySnapshots(from: source)
                } catch let error as AppError {
                    throw NSError(error: error)
                }
            }

            // Take the screenshots along, too
            if let source = rvm, source !== target, source.screenshotCount > 0 {
                do {
                    try target.copyScreenshots(from: source)
                } catch let error as AppError {
                    throw NSError(error: error)
                }
            }

            /* Let Cocoa do its bookkeeping (file URL and file identity,
             * modification date, change count, title). Its write step is
             * skipped, as the RVM has been written already (see writeSafely).
             */
            try await super.save(to: url, ofType: typeName, for: saveOperation)

            // Save To writes a copy and leaves the document where it is
            if saveOperation != .saveToOperation {

                do {
                    try setRVM(target)
                } catch let error as AppError {
                    throw NSError(error: error)
                }
                refreshSnapshots()
            }
        }
    }

    // The core writes RVMs in place (see save(to:ofType:for:))
    override func writeSafely(to url: URL, ofType typeName: String, for saveOperation: NSDocument.SaveOperationType) throws {

    }
    
    // Called by the controller when the core has finished saving a workspace
    func workspaceDidSave(error: AppError?) {
        
        workspaceSaved?.resume(returning: error)
        workspaceSaved = nil
    }
    
    //
    // Handling workspaces
    //
    
    /* Replaces the document's RVM. The machine is linked to the new
     * RVM before the old one is let go of, as the core holds on to it.
     */
    private func setRVM(_ newRVM: RVMProxy) throws {

        try emu?.amiga.link(rvm: newRVM)
        rvm = newRVM
    }

    // Loads the workspace stored in the document's RVM and runs its startup script
    func loadRVM() throws {

        guard let rvm = rvm else { return }

        // The RVM is set before the emulator runs (see read), so link it here
        try emu?.amiga.link(rvm: rvm)

        refreshSnapshots()
        try emu?.amiga.loadWorkspace(rvm: rvm)
        noteMediaFiles(in: rvm.workspaceUrl)

        // The script is queued behind the workspace script, so it runs on the loaded machine
        if let script = rvm.startupUrl { try emu?.retroShell.executeScript(url: script) }
    }

    // Imports a workspace bundle (.vamiga) into this document
    func importWorkspace(url: URL) throws {

        try emu?.amiga.loadWorkspace(url: url)
        noteMediaFiles(in: url)

        // The imported machine is not stored in this document yet
        self.updateChangeCount(.changeDone)
    }

    // Adds the media files of a workspace folder to the recently used lists
    private func noteMediaFiles(in folder: URL) {

        let supportedTypes: [String : ImageFormat] =
        ["adf": .ADF, "dms": .DMS, "exe": .EXE, "img": .IMG, "hdf": .HDF, "hdz": .HDZ, "st": .ST]
        let exclude = ["df0", "df1", "df2", "df3", "hd0", "hd1", "hd2", "hd3"]
        
        guard let contents = try? FileManager.default.contentsOfDirectory(at: folder, includingPropertiesForKeys: nil) else { return }
        for file in contents {
            if !exclude.contains(file.deletingPathExtension().lastPathComponent) {
                if let type = supportedTypes[file.pathExtension.lowercased()] {
                    mm.noteNewRecentlyOpenedURL(file, type: type)
                }
            }
        }
    }
    
    //
    // Handling snapshots
    //
    
    func processSnapshotFile(url: URL) throws {

        try emu?.amiga.loadSnapshot(url: url)
    }

    // Rereads the snapshot list from the RVM's manifest
    func refreshSnapshots() {

        // The emulator thread is still adding to the list (see snapshotDidSave)
        if savingSnapshot { return }

        snapshots = rvm?.snapshots ?? []
    }

    /* Snapshots and screenshots are stored in the RVM. Returns false and
     * tells the user why if this machine has none (or none it may write to).
     * 'items' names what is stored (e.g., "snapshots").
     */
    func checkRVM(writable: Bool, for items: String) -> Bool {

        if rvm == nil {

            showAlert(.noRVM, what: "\(items.capitalized) are stored in the virtual machine file. " +
                      "Save the machine first.")
            return false
        }
        if writable && rvm!.isReadOnly {

            showAlert(.noRVM, what: "\(items.capitalized) are stored in the virtual machine file, " +
                      "which is read-only. Save the machine under a new name to get a " +
                      "file that can store \(items).")
            return false
        }
        return true
    }

    // Saves a snapshot into the RVM. The emulator thread does the work.
    func takeSnapshot() {

        guard checkRVM(writable: true, for: "snapshots"), let rvm = rvm else { return }

        /* Don't add to the RVM while the emulator thread writes into it.
         * This also keeps Save As from copying a list that is still growing.
         */
        if savingSnapshot || workspaceSaved != nil { NSSound.beep(); return }

        do {
            // Make room by deleting the oldest snapshots if the preferences say so
            if snapshots.count >= MyDocument.maxSnapshots {

                if !pref.snapshotAutoDelete {

                    showAlert(.cantSaveSnapshot, what: "The snapshot storage is full. " +
                              "Delete snapshots in the snapshot browser or enable " +
                              "auto-deletion in the settings.")
                    return
                }
                try rvm.shrinkSnapshots(to: MyDocument.maxSnapshots - 1)
                refreshSnapshots()
                noteRVMWrite()
            }

            // The emulator thread uses the RVM until it reports completion
            snapshotRVM = rvm
            emu?.amiga.saveSnapshotAsync(toRVM: rvm, compressor: pref.snapshotCompressor)

        } catch {

            showAlert(.cantSaveSnapshot, error: error)
        }
    }

    // Called by the controller when the core has finished saving a snapshot
    func snapshotDidSave(error: AppError?) {

        // Ignore snapshots saved to a file
        guard savingSnapshot else { return }
        snapshotRVM = nil

        if let error = error {
            showAlert(.cantSaveSnapshot, what: error.what, async: true)
        } else {
            controller.renderer.flash()
        }

        refreshSnapshots()
        noteRVMWrite()
        controller.toolbar.validateVisibleItems()
    }

    // Deletes a snapshot from the RVM
    func removeSnapshot(_ snapshot: RVMSnapshot) throws {

        guard let rvm = rvm, !savingSnapshot else { NSSound.beep(); return }

        defer { refreshSnapshots(); noteRVMWrite() }
        try rvm.removeSnapshot(uuid: snapshot.uuid)
    }

    func restoreSnapshot(_ snapshot: RVMSnapshot) throws {

        try emu?.amiga.loadSnapshot(url: snapshot.url)
    }

    /* Changing snapshots writes the manifest. Cocoa would take this for a
     * change made by another application and warn on the next save.
     */
    func noteRVMWrite() {

        if let url = fileURL {
            fileModificationDate = (try? url.resourceValues(forKeys: [.contentModificationDateKey]))?.contentModificationDate
        }
    }

    //
    // Handling screenshots
    //

    // The screenshots stored in the RVM, oldest first
    var screenshots: [RVMScreenshot] {

        return rvm?.screenshots ?? []
    }

    /* Saves a screenshot into the RVM. The emulator thread does the work,
     * so it does not interfere with a snapshot being saved at the same time.
     */
    func saveScreenshot(_ screenshot: Screenshot) throws {

        guard let rvm = rvm, let emu = emu else { return }
        guard let data = screenshot.data else { throw AppError("Failed to encode the screenshot.") }

        defer { noteRVMWrite() }
        screenshot.uuid = try emu.amiga.saveScreenshot(data: data, extension: screenshot.fileExtension, rvm: rvm)
    }

    // Deletes a screenshot from the RVM
    func removeScreenshot(uuid: String) throws {

        guard let rvm = rvm, let emu = emu else { return }

        defer { noteRVMWrite() }
        try emu.amiga.removeScreenshot(uuid: uuid, rvm: rvm)
    }

    //
    // Handling scripts
    //
    
    func processScriptFile(url: URL, force: Bool = false) throws {

        try console.runScript(url: url)
     }

    //
    // Exporting disks
    //
    
    func export(drive nr: Int, to url: URL) throws {

        guard let dfn = emu?.df(nr) else { return }

        let ext = url.pathExtension.uppercased();
        if !["ADF", "IMG", "IMA"].contains(ext) {

            warn("Invalid path extension")
            return
        }

        try dfn.writeToFile(url: url)
        dfn.setFlag(.MODIFIED, value: false)
        mm.noteNewRecentlyExportedDiskURL(url, df: nr)

        loginfo(.media, "Disk exported successfully")
    }
    
    func export(hardDrive nr: Int, to url: URL) throws {
        
        guard let hdn = emu?.hd(nr) else { return }

        let ext = url.pathExtension.uppercased();
        if !["HDF"].contains(ext) {

            warn("Invalid path extension")
            return
        }

        try hdn.writeToFile(url: url)
        hdn.setFlag(.MODIFIED, value: false)

        loginfo(.media, "Hard Drive exported successfully")
    }
}
