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

    // Snapshots
    static let maxSnapshots: Int = 16
    private(set) var snapshots = ManagedArray<SnapshotProxy>(maxCount: maxSnapshots)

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
            capsule = try CapsuleProxy.open(url: url)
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
            
            /* Let Cocoa do its bookkeeping (file URL and file identity,
             * modification date, change count, title). Its write step is
             * skipped, as the capsule has been written already (see writeSafely).
             */
            try await super.save(to: url, ofType: typeName, for: saveOperation)

            // Save To writes a copy and leaves the document where it is
            if saveOperation != .saveToOperation { self.capsule = target }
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
    
    // Loads the workspace stored in the document's capsule and runs its startup script
    func loadCapsule() throws {

        guard let capsule = capsule else { return }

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

    @discardableResult
    func appendSnapshot(file: SnapshotProxy) -> Bool {
        
        // Remove the oldest entry if applicable
        if snapshots.full && pref.snapshotAutoDelete { snapshots.remove(at: 0) }
        
        // Only proceed if there is space left
        if snapshots.full { return false }
        
        // Append the snapshot
        snapshots.append(file, size: file.size)
        return true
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
