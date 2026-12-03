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
    
    static let capsule = UTType("de.dirkwhoffmann.capsule")!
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
    
    // The capsule this document is stored in (nil if it has not been saved yet)
    private(set) var capsule: CapsuleProxy?

    // Resumed when the core has finished saving a workspace
    private var workspaceSaved: CheckedContinuation<AppError?, Never>?

    // The maximum number of snapshots a capsule keeps
    static let maxSnapshots: Int = 16

    /* The snapshots stored in the capsule, oldest first. This is a main thread
     * copy of the manifest's list, which the emulator thread modifies while it
     * saves a snapshot (see refreshSnapshots).
     */
    private(set) var snapshots: [CapsuleSnapshot] = []

    // The capsule the emulator thread is saving a snapshot into (nil if none)
    private var snapshotCapsule: CapsuleProxy?
    var savingSnapshot: Bool { snapshotCapsule != nil }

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
        
        // The core lets go of the capsule before the document does
        try? emu?.amiga.unlinkCapsule()

        emu?.kill()
        emu = nil
        
        loginfo(.shutdown, "Done")
    }
    
    //
    // Loading
    //
    
    override open func read(from url: URL, ofType typeName: String) throws {
        
        loginfo(.media)

        /* Only capsules are opened as documents. The workspace is loaded once
         * the emulator has powered up (see MyController).
         */
        if typeName == UTType.capsule.identifier {

            do {
                let opened = try CapsuleProxy.open(url: url)

                // Documents are read on the main thread (concurrent reading is not enabled)
                MainActor.assumeIsolated { capsule = opened }

            } catch let error as AppError {
                throw NSError(error: error)
            }
        }
    }
    
    override open func revert(toContentsOf url: URL, ofType typeName: String) throws {
        
        loginfo(.media)
        
        do {
            try setCapsule(CapsuleProxy.open(url: url))
            try loadCapsule()
            fileModificationDate = (try? url.resourceValues(forKeys: [.contentModificationDateKey]))?.contentModificationDate

        } catch let error as AppError {
            
            throw NSError(error: error)
        }
    }
    
    //
    // Saving
    //
    
    /* Save (from the menu or the "save changes?" sheet) can't write into a
     * read-only capsule. Ask for a new location instead, as Save As does.
     */
    override func save(withDelegate delegate: Any?,
                       didSave didSaveSelector: Selector?,
                       contextInfo: UnsafeMutableRawPointer?) {

        if capsule?.isReadOnly == true {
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
        
        if typeName == UTType.capsule.identifier {
            
            /* Write into the open capsule if it is the destination. Otherwise
             * (first save, Save As, Save To), create a new one. Creating
             * replaces whatever is stored under the URL, which must never
             * happen to the capsule the hard drives may be sitting on.
             */
            let target: CapsuleProxy
            do {
                if let capsule = capsule, capsule.url.standardizedFileURL == url.standardizedFileURL {
                    target = capsule
                } else {
                    target = try CapsuleProxy.create(url: url, name: url.deletingPathExtension().lastPathComponent)
                }
            } catch let error as AppError {
                throw NSError(error: error)
            }

            // Save the workspace. The emulator thread does the work and uses
            // the capsule until the core reports completion.
            if let emu = emu {
                let error = await withCheckedContinuation { (continuation: CheckedContinuation<AppError?, Never>) in
                    workspaceSaved = continuation
                    emu.amiga.saveWorkspaceAsync(toCapsule: target)
                }
                if let error = error { throw NSError(error: error) }
            }

            /* Take the snapshots along to a new capsule. A snapshot requested
             * before the workspace was saved has been saved by now, as the
             * emulator thread processes requests in order, and no new one is
             * started while a workspace is being saved (see takeSnapshot).
             */
            if let source = capsule, source !== target, source.snapshotCount > 0 {
                do {
                    try target.copySnapshots(from: source)
                } catch let error as AppError {
                    throw NSError(error: error)
                }
            }

            // Take the screenshots along, too
            if let source = capsule, source !== target {
                try copyScreenshots(from: source, to: target)
            }

            /* Let Cocoa do its bookkeeping (file URL and file identity,
             * modification date, change count, title). Its write step is
             * skipped, as the capsule has been written already (see writeSafely).
             */
            try await super.save(to: url, ofType: typeName, for: saveOperation)

            // Save To writes a copy and leaves the document where it is
            if saveOperation != .saveToOperation {

                do {
                    try setCapsule(target)
                } catch let error as AppError {
                    throw NSError(error: error)
                }
                refreshSnapshots()
            }
        }
    }

    // The core writes capsules in place (see save(to:ofType:for:))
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
    
    /* Replaces the document's capsule. The machine is linked to the new
     * capsule before the old one is let go of, as the core holds on to it.
     */
    private func setCapsule(_ newCapsule: CapsuleProxy) throws {

        try emu?.amiga.link(capsule: newCapsule)
        capsule = newCapsule
    }

    // Loads the workspace stored in the document's capsule and runs its startup script
    func loadCapsule() throws {

        guard let capsule = capsule else { return }

        // The capsule is set before the emulator runs (see read), so link it here
        try emu?.amiga.link(capsule: capsule)

        refreshSnapshots()
        try emu?.amiga.loadWorkspace(capsule: capsule)
        noteMediaFiles(in: capsule.workspaceUrl)

        // The script is queued behind the workspace script, so it runs on the loaded machine
        if let script = capsule.startupUrl { try emu?.retroShell.executeScript(url: script) }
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

    // Rereads the snapshot list from the capsule's manifest
    func refreshSnapshots() {

        // The emulator thread is still adding to the list (see snapshotDidSave)
        if savingSnapshot { return }

        snapshots = capsule?.snapshots ?? []
    }

    /* Snapshots and screenshots are stored in the capsule. Returns false and
     * tells the user why if this machine has none (or none it may write to).
     * 'items' names what is stored (e.g., "snapshots").
     */
    func checkCapsule(writable: Bool, for items: String) -> Bool {

        if capsule == nil {

            showAlert(.noCapsule, what: "\(items.capitalized) are stored in the machine's capsule. " +
                      "Save the machine to a capsule first.")
            return false
        }
        if writable && capsule!.isReadOnly {

            showAlert(.noCapsule, what: "\(items.capitalized) are stored in the machine's capsule, " +
                      "which is read-only. Save the machine under a new name to get a " +
                      "capsule that can store \(items).")
            return false
        }
        return true
    }

    // Saves a snapshot into the capsule. The emulator thread does the work.
    func takeSnapshot() {

        guard checkCapsule(writable: true, for: "snapshots"), let capsule = capsule else { return }

        /* Don't add to the capsule while the emulator thread writes into it.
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
                try capsule.shrinkSnapshots(to: MyDocument.maxSnapshots - 1)
                refreshSnapshots()
                noteCapsuleWrite()
            }

            // The emulator thread uses the capsule until it reports completion
            snapshotCapsule = capsule
            emu?.amiga.saveSnapshotAsync(toCapsule: capsule, compressor: pref.snapshotCompressor)

        } catch {

            showAlert(.cantSaveSnapshot, error: error)
        }
    }

    // Called by the controller when the core has finished saving a snapshot
    func snapshotDidSave(error: AppError?) {

        // Ignore snapshots saved to a file
        guard savingSnapshot else { return }
        snapshotCapsule = nil

        if let error = error {
            showAlert(.cantSaveSnapshot, what: error.what, async: true)
        } else {
            controller.renderer.flash()
        }

        refreshSnapshots()
        noteCapsuleWrite()
        controller.toolbar.validateVisibleItems()
    }

    // Deletes a snapshot from the capsule
    func removeSnapshot(_ snapshot: CapsuleSnapshot) throws {

        guard let capsule = capsule, !savingSnapshot else { NSSound.beep(); return }

        defer { refreshSnapshots(); noteCapsuleWrite() }
        try capsule.removeSnapshot(uuid: snapshot.uuid)
    }

    func restoreSnapshot(_ snapshot: CapsuleSnapshot) throws {

        try emu?.amiga.loadSnapshot(url: snapshot.url)
    }

    /* Changing snapshots writes the manifest. Cocoa would take this for a
     * change made by another application and warn on the next save.
     */
    func noteCapsuleWrite() {

        if let url = fileURL {
            fileModificationDate = (try? url.resourceValues(forKeys: [.contentModificationDateKey]))?.contentModificationDate
        }
    }

    //
    // Handling screenshots
    //

    // The screenshots stored in the capsule, oldest first
    var screenshotFiles: [URL] {

        guard let capsule = capsule else { return [] }
        return Screenshot.files(in: capsule.screenshotUrl)
    }

    // Saves a screenshot into the capsule
    func saveScreenshot(_ screenshot: Screenshot) throws {

        guard let capsule = capsule else { return }

        // The first screenshot creates the folder, which changes the capsule
        try screenshot.save(in: capsule.screenshotUrl)
        noteCapsuleWrite()
    }

    // Copies the screenshots of one capsule into another (Save As)
    private func copyScreenshots(from source: CapsuleProxy, to target: CapsuleProxy) throws {

        let fm = FileManager.default
        let files = Screenshot.files(in: source.screenshotUrl)
        if files.isEmpty { return }

        try fm.createDirectory(at: target.screenshotUrl, withIntermediateDirectories: true)
        for file in files {

            let destination = target.screenshotUrl.appendingPathComponent(file.lastPathComponent)
            if fm.fileExists(atPath: destination.path) { try fm.removeItem(at: destination) }
            try fm.copyItem(at: file, to: destination)
        }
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
