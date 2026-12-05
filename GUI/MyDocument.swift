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
    
    /* The RVM this document is stored in (nil if it has not been saved yet).
     * The core owns the RVM. This is a copy of its details, which is updated
     * whenever the core has written the RVM or switched to another one (see
     * refreshRVM). Before the emulator runs, it describes the RVM the document
     * has been opened from (see read and loadRVM).
     */
    private(set) var rvm: RVMProxy?

    // Resumed when the core has finished saving the machine (see save(to:))
    private var hibernated: CheckedContinuation<AppError?, Never>?

    // The maximum number of snapshots an RVM keeps
    static let maxSnapshots: Int = 16

    // The snapshots stored in the RVM, oldest first
    var snapshots: [RVMSnapshot] { rvm?.snapshots ?? [] }

    // Indicates if the emulator thread is saving a snapshot into the RVM
    private(set) var savingSnapshot = false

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
            try loadRVM(url: url)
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
        
        guard typeName == UTType.rvm.identifier, let emu = emu else { return }

        do {
            // A copy would leave the document's RVM behind, which the core can't do
            if saveOperation == .saveToOperation {
                throw AppError("The machine can't be saved to a copy. Use Save As instead.")
            }

            /* Write into the machine's RVM if it is the destination. Otherwise
             * (first save, Save As), the core creates a new RVM, takes the
             * snapshots and screenshots along, and switches to it. The core
             * refuses to replace an existing item. The save panel has asked
             * the user already, so move the item to the trash first.
             */
            let current = emu.amiga.rvm.map { MyDocument.sameItem($0.url, url) } ?? false
            if !current && FileManager.default.fileExists(atPath: url.path) {
                try FileManager.default.trashItem(at: url, resultingItemURL: nil)
            }

            // The emulator thread does the work and reports completion
            let error = await withCheckedContinuation { (continuation: CheckedContinuation<AppError?, Never>) in
                hibernated = continuation
                if current {
                    emu.amiga.saveRVMAsyncWorkspace(true, snapshot: false)
                } else {
                    emu.amiga.saveRVMAsync(url, snapshot: false)
                }
            }
            if let error = error { throw error }

        } catch let error as AppError {
            throw NSError(error: error)
        }

        /* Let Cocoa do its bookkeeping (file URL and file identity,
         * modification date, change count, title). Its write step is
         * skipped, as the RVM has been written already (see writeSafely).
         */
        try await super.save(to: url, ofType: typeName, for: saveOperation)
        refreshRVM()
    }

    // Checks if two URLs refer to the same item on disk
    private static func sameItem(_ a: URL, _ b: URL) -> Bool {

        if a.standardizedFileURL == b.standardizedFileURL { return true }

        let key: Set<URLResourceKey> = [.fileResourceIdentifierKey]
        guard let idA = try? a.resourceValues(forKeys: key).fileResourceIdentifier,
              let idB = try? b.resourceValues(forKeys: key).fileResourceIdentifier else { return false }
        return idA.isEqual(idB)
    }

    // The core writes RVMs in place (see save(to:ofType:for:))
    override func writeSafely(to url: URL, ofType typeName: String, for saveOperation: NSDocument.SaveOperationType) throws {

    }
    
    // Called by the controller when the core has finished saving the machine
    func hibernateDidFinish(error: AppError?) {

        hibernated?.resume(returning: error)
        hibernated = nil
        refreshRVM()
    }

    /* Called by the controller when the core has switched to another RVM.
     * This happens when the document is saved under a new name and when an
     * RVM is loaded or saved in RetroShell. The document follows the core.
     */
    func rvmDidChange() {

        refreshRVM()

        if let url = rvm?.url, fileURL.map({ !MyDocument.sameItem($0, url) }) ?? true {

            fileURL = url
            noteRVMWrite()
        }
    }
    
    //
    // Handling workspaces
    //
    
    // Loads the RVM the document has been opened from (see read)
    func loadRVM() throws {

        if let url = rvm?.url { try loadRVM(url: url) }
    }

    /* Loads an RVM, which becomes the machine's RVM. The core runs the
     * RVM's startup script after the workspace script.
     */
    private func loadRVM(url: URL) throws {

        try emu?.amiga.loadRVM(url: url)
        refreshRVM()
        if let rvm = rvm { noteMediaFiles(in: rvm.workspaceUrl) }
    }

    // Rereads the details of the machine's RVM from the core
    func refreshRVM() {

        rvm = emu?.amiga.rvm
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

        guard checkRVM(writable: true, for: "snapshots"), let emu = emu else { return }

        // Don't take the next snapshot before the last one is stored
        if savingSnapshot { NSSound.beep(); return }

        do {
            // Make room by deleting the oldest snapshots if the preferences say so
            if snapshots.count >= MyDocument.maxSnapshots {

                if !pref.snapshotAutoDelete {

                    showAlert(.cantSaveSnapshot, what: "The snapshot storage is full. " +
                              "Delete snapshots in the snapshot browser or enable " +
                              "auto-deletion in the settings.")
                    return
                }
                try emu.amiga.shrinkSnapshots(to: MyDocument.maxSnapshots - 1)
                refreshRVM()
                noteRVMWrite()
            }

            // The emulator thread does the work and reports completion
            savingSnapshot = true
            emu.amiga.saveSnapshotAsync(pref.snapshotCompressor)

        } catch {

            showAlert(.cantSaveSnapshot, error: error)
        }
    }

    // Called by the controller when the core has finished saving a snapshot
    func snapshotDidSave(error: AppError?) {

        // Snapshots may also be saved in RetroShell
        refreshRVM()
        noteRVMWrite()

        // Ignore snapshots saved elsewhere
        guard savingSnapshot else { return }
        savingSnapshot = false

        if let error = error {
            showAlert(.cantSaveSnapshot, what: error.what, async: true)
        } else {
            controller.renderer.flash()
        }

        controller.toolbar.validateVisibleItems()
    }

    // Deletes a snapshot from the RVM
    func removeSnapshot(_ snapshot: RVMSnapshot) throws {

        guard let emu = emu else { return }

        defer { refreshRVM(); noteRVMWrite() }
        try emu.amiga.removeSnapshot(uuid: snapshot.uuid)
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
    var screenshots: [RVMScreenshot] { rvm?.screenshots ?? [] }

    // Saves a screenshot into the RVM
    func saveScreenshot(_ screenshot: Screenshot) throws {

        guard rvm != nil, let emu = emu else { return }
        guard let data = screenshot.data else { throw AppError("Failed to encode the screenshot.") }

        defer { refreshRVM(); noteRVMWrite() }
        screenshot.uuid = try emu.amiga.saveScreenshot(data: data, extension: screenshot.fileExtension)
    }

    // Deletes a screenshot from the RVM
    func removeScreenshot(uuid: String) throws {

        guard rvm != nil, let emu = emu else { return }

        defer { refreshRVM(); noteRVMWrite() }
        try emu.amiga.removeScreenshot(uuid: uuid)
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
