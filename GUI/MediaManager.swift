// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class MediaManager {
    
    struct Option: OptionSet {
        
        let rawValue: Int
        
        static let force       = Option(rawValue: 1 << 0)
        static let remember    = Option(rawValue: 1 << 1)
        static let protect     = Option(rawValue: 1 << 2)
    }
    
    // References to other objects
    var mydocument: MyDocument!
    var emu: EmulatorProxy? { return mydocument.emu }
    var mycontroller: MyController { return mydocument.controller }
    var console: Console { return mycontroller.renderer.console }
    
    // References to menu outlets
    var df0OpenRecent: NSMenuItem! { return myAppDelegate.df0OpenRecent }
    var df1OpenRecent: NSMenuItem! { return myAppDelegate.df1OpenRecent }
    var df2OpenRecent: NSMenuItem! { return myAppDelegate.df2OpenRecent }
    var df3OpenRecent: NSMenuItem! { return myAppDelegate.df3OpenRecent }
    
    var df0ExportRecent: NSMenuItem! { return myAppDelegate.df0ExportRecent }
    var df1ExportRecent: NSMenuItem! { return myAppDelegate.df1ExportRecent }
    var df2ExportRecent: NSMenuItem! { return myAppDelegate.df2ExportRecent }
    var df3ExportRecent: NSMenuItem! { return myAppDelegate.df3ExportRecent }
    
    var hd0OpenRecent: NSMenuItem! { return myAppDelegate.hd0OpenRecent }
    var hd1OpenRecent: NSMenuItem! { return myAppDelegate.hd1OpenRecent }
    var hd2OpenRecent: NSMenuItem! { return myAppDelegate.hd2OpenRecent }
    var hd3OpenRecent: NSMenuItem! { return myAppDelegate.hd3OpenRecent }
    
    var cd0OpenRecent: NSMenuItem! { return myAppDelegate.cd0OpenRecent }

    // Shared list of recently inserted floppy disk URLs
    static var insertedFloppyDisks = UserDefaults.standard.recentFiles("Recent.FloppyDisks") {
        didSet { UserDefaults.standard.setRecentFiles(insertedFloppyDisks, "Recent.FloppyDisks") }
    }
    
    // Unshared list of export URLs (one for each floppy drive)
    var exportedFloppyDisks0: [URL] = []
    var exportedFloppyDisks1: [URL] = []
    var exportedFloppyDisks2: [URL] = []
    var exportedFloppyDisks3: [URL] = []
    
    // Shared list of recently attached hard drive URLs
    static var attachedHardDrives = UserDefaults.standard.recentFiles("Recent.HardDrives") {
        didSet { UserDefaults.standard.setRecentFiles(attachedHardDrives, "Recent.HardDrives") }
    }
    
    // Shared list of recently inserted disc URLs
    static var insertedDiscs = UserDefaults.standard.recentFiles("Recent.Discs") {
        didSet { UserDefaults.standard.setRecentFiles(insertedDiscs, "Recent.Discs") }
    }

    // Keeps the media in use that have been unpacked from an archive
    private var unpackedDisc: MediaFile?
    private var unpackedHds: [Int: MediaFile] = [:]

    // Pictograms used in menu items
    var diskMenuImage = Symbol.get(.floppy35, size: 16)
    var hdrMenuImage = Symbol.get(.harddrive, size: 16)
    
    //
    // Initializing
    //
    
    init(with document: MyDocument) {
        
        loginfo(.lifetime, "Creating media manager")
        self.mydocument = document
        
        diskMenuImage.isTemplate = true
        hdrMenuImage.isTemplate = true
        
        initUrlMenus([df0OpenRecent, df1OpenRecent, df2OpenRecent, df3OpenRecent], count: 10,
                     action: #selector(MyController.insertRecentDiskAction(_:)),
                     clearAction: #selector(MyController.clearRecentlyInsertedDisksAction(_:)))
        initUrlMenus([df0ExportRecent, df1ExportRecent, df2ExportRecent, df3ExportRecent], count: 1,
                     action: #selector(MyController.exportRecentDiskAction(_:)))
        initUrlMenus([hd0OpenRecent, hd1OpenRecent, hd2OpenRecent, hd3OpenRecent], count: 10,
                     action: #selector(MyController.attachRecentHdrAction(_:)),
                     clearAction: #selector(MyController.clearRecentlyAttachedHdrsAction(_:)))
        initUrlMenu(cd0OpenRecent, count: 10, tag: 0,
                    action: #selector(MyController.insertRecentDiscAction(_:)),
                    clearAction: #selector(MyController.clearRecentlyInsertedDiscsAction(_:)))
    }
    
    func initUrlMenus(_ menus: [NSMenuItem], count: Int,
                      action: Selector?, clearAction: Selector? = nil) {
        
        for (index, menu) in menus.enumerated() {
            
            initUrlMenu(menu, count: count, tag: index, action: action, clearAction: clearAction)
        }
    }
    
    func initUrlMenu(_ menuItem: NSMenuItem, count: Int, tag: Int,
                     action: Selector?, clearAction: Selector? = nil) {
        
        let menu = menuItem.submenu!
        menu.removeAllItems()
        
        for index in 0..<count {
            
            let item = NSMenuItem(title: "\(index)", action: action, keyEquivalent: "")
            item.tag = tag << 16 | index
            menu.addItem(item)
        }
        
        if let clearAction = clearAction {
            
            menu.addItem(NSMenuItem.separator())
            menu.addItem(NSMenuItem(title: "Clear Menu", action: clearAction, keyEquivalent: ""))
        }
    }
    
    //
    // Handling lists of recently used URLs
    //
    
    static func noteRecentlyUsedURL(_ url: URL, to list: inout [URL], size: Int) {

        // Move the item to the beginning if it is already in the list
        list.removeAll { $0 == url }
        list.insert(url, at: 0)

        // Shorten the list if it is too large
        if list.count > size { list.removeLast(list.count - size) }
    }
    
    static func getRecentlyUsedURL(_ pos: Int, from list: [URL]) -> URL? {
        return (pos < list.count) ? list[pos] : nil
    }
    
    // Import URLs (shared among all emulator instances and drives)
    
    static func noteNewRecentlyInsertedDiskURL(_ url: URL) {
        noteRecentlyUsedURL(url, to: &insertedFloppyDisks, size: 10)
    }
    
    static func getRecentlyInsertedDiskURL(_ pos: Int) -> URL? {
        return insertedFloppyDisks.at(pos)
    }
    
    static func clearRecentlyInsertedDiskURLs() {
        insertedFloppyDisks = []
    }
    
    // Export URLs (not shared)
    
    func noteNewRecentlyExportedDiskURL(_ url: URL, df n: Int) {
        
        switch n {
        case 0: MediaManager.noteRecentlyUsedURL(url, to: &exportedFloppyDisks0, size: 1)
        case 1: MediaManager.noteRecentlyUsedURL(url, to: &exportedFloppyDisks1, size: 1)
        case 2: MediaManager.noteRecentlyUsedURL(url, to: &exportedFloppyDisks2, size: 1)
        case 3: MediaManager.noteRecentlyUsedURL(url, to: &exportedFloppyDisks3, size: 1)
        default: fatalError()
        }
    }
    
    func getRecentlyExportedDiskURLs(df n: Int) -> [URL] {
        
        switch n {
        case 0: return exportedFloppyDisks0
        case 1: return exportedFloppyDisks1
        case 2: return exportedFloppyDisks2
        case 3: return exportedFloppyDisks3
        default: fatalError()
        }
    }
    
    func getRecentlyExportedDiskURL(_ pos: Int, df n: Int) -> URL? {
        return getRecentlyExportedDiskURLs(df: n).at(pos)
    }
    
    func clearRecentlyExportedDiskURLs(df n: Int) {
        switch n {
        case 0: exportedFloppyDisks0 = []
        case 1: exportedFloppyDisks1 = []
        case 2: exportedFloppyDisks2 = []
        case 3: exportedFloppyDisks3 = []
        default: fatalError()
        }
    }
    
    static func noteNewRecentlyAttachedHdrURL(_ url: URL) {
        MediaManager.noteRecentlyUsedURL(url, to: &attachedHardDrives, size: 10)
    }
    
    static func getRecentlyAttachedHdrURL(_ pos: Int) -> URL? {
        return attachedHardDrives.at(pos)
    }
    
    static func clearRecentlyAttachedHdrURLs() {
        attachedHardDrives = []
    }
    
    static func noteNewRecentlyInsertedDiscURL(_ url: URL) {
        MediaManager.noteRecentlyUsedURL(url, to: &insertedDiscs, size: 10)
    }

    static func getRecentlyInsertedDiscURL(_ pos: Int) -> URL? {
        return insertedDiscs.at(pos)
    }

    static func clearRecentlyInsertedDiscURLs() {
        insertedDiscs = []
    }

    func noteNewRecentlyOpenedURL(_ url: URL, type: ImageFormat) {

        switch type {
            
        case .ADF, .EADF, .DMS, .EXE, .IMG, .ST: MediaManager.noteNewRecentlyInsertedDiskURL(url)
        case .HDF, .HDZ:                         MediaManager.noteNewRecentlyAttachedHdrURL(url)
            
        default:
            break
        }
    }
    
    func noteNewRecentlyExportedURL(_ url: URL, nr: Int, type: ImageFormat) {
        
        switch type {
            
        case .ADF, .EADF, .DMS, .EXE, .IMG, .ST: noteNewRecentlyExportedDiskURL(url, df: nr)
            
        default:
            break
        }
    }
    
    //
    // Workspaces, Snapshots, Scripts
    //

    func loadSnapshot(url: URL, options: [Option] = []) throws {
        
        loginfo(.media, "url = \(url)")
        try emu?.amiga.loadSnapshot(url: url)
    }

    func runScript(url: URL, options: [Option] = []) throws {
        
        loginfo(.media, "url = \(url)")
        try emu?.retroShell.executeScript(url: url)
    }
    
    //
    // Mouting media files
    //

    /* Inserts or attaches the medium the user has dropped or selected. If it is
     * an archive or a folder, the user is asked if it contains several suitable
     * files. The recently used lists remember the archive.
     */
    func open(df n: Int, url: URL, options: [Option] = [.remember]) {

        MediaArchive.open(url, suffixes: URL.diskSuffixes, window: mycontroller.window) { file in

            try self.mount(df: n, url: file.url, options: file.isTemporary ? options.filter { $0 != .remember } : options)

            if file.isTemporary && options.contains(.remember) {
                MediaManager.noteNewRecentlyInsertedDiskURL(file.origin)
                self.clearRecentlyExportedDiskURLs(df: n)
            }

        } failure: { self.mycontroller.showAlert(.cantInsert, error: $0, async: true) }
    }

    func open(disc url: URL, options: [Option] = [.remember]) {

        MediaArchive.open(url, suffixes: URL.discSuffixes, window: mycontroller.window) { file in

            try self.mount(disc: file.url, options: file.isTemporary ? [] : options)

            // The drive reads from the file until the machine is saved (see Amiga::locateDisc)
            self.unpackedDisc = file

            if file.isTemporary && options.contains(.remember) {
                MediaManager.noteNewRecentlyInsertedDiscURL(file.origin)
            }

        } failure: { self.mycontroller.showAlert(.cantInsertDisc, error: $0, async: true) }
    }

    func open(hd n: Int, url: URL, options: [Option] = [.remember]) {

        MediaArchive.open(url, suffixes: URL.hdSuffixes, window: mycontroller.window) { file in

            // Keep the file as long as the drive lives in it, even if the emulator fails to start
            defer {
                func path(_ url: URL?) -> String? { url?.resolvingSymlinksInPath().path }
                if path(self.emu?.hd(n)?.url) == path(file.url) { self.unpackedHds[n] = file }
            }

            // Do nothing if the user cancels
            if try !self.mount(hd: n, url: file.url, options: file.isTemporary ? options.filter { $0 != .remember } : options) { return }

            /* The file will vanish. Keep the disk in memory, as it is done with
             * HDZ files. Disks that are too large stay in the file until the
             * machine is saved.
             */
            if file.isTemporary { try? self.emu?.hd(n)?.loadIntoMemory() }
            self.unpackedHds[n] = nil

            if file.isTemporary && options.contains(.remember) {
                MediaManager.noteNewRecentlyAttachedHdrURL(file.origin)
            }

        } failure: { self.mycontroller.showAlert(.cantAttach, error: $0, async: true) }
    }

    func mount(df n: Int, url: URL, options: [Option] = [.remember]) throws {
        
        guard let emu = emu else { return }
        
        var dfn: FloppyDriveProxy { return emu.df(n)! }
        
        if options.contains(.force) || proceedWithUnsavedFloppyDisk(drive: dfn) {
            
            try dfn.swap(url: url)
        }
        
        if options.contains(.remember) {
            
            MediaManager.noteNewRecentlyInsertedDiskURL(url)
            noteNewRecentlyExportedDiskURL(url, df: n)
        }
    }
    
    func mount(disc url: URL, options: [Option] = [.remember]) throws {

        guard let emu = emu else { return }

        // The other models have no drive to put the disc into
        if !emu.cd0.info.isConnected {
            throw AppError("This Amiga has no CD-ROM drive. Select the Amiga CD32 or the Commodore CDTV in the settings first.")
        }

        // Discs can be exchanged while the emulator is running
        try emu.cd0.insert(url: url)

        if options.contains(.remember) {

            MediaManager.noteNewRecentlyInsertedDiscURL(url)
        }
    }

    // Returns false if the user has cancelled the operation
    @discardableResult
    func mount(hd n: Int, url: URL, options: [Option] = [.remember]) throws -> Bool {
        
        guard let emu = emu else { return false }
        var attached = false
        
        var hdn: HardDriveProxy { return emu.hd(n)! }
        
        func attach() throws {
            
            emu.setAsync(.HDC_CONNECT, drive: n, enable: true)
            try hdn.attach(url: url)
            attached = true
        }
        
        if options.contains(.force) || proceedWithUnsavedHardDisk(drive: hdn) {
            
            if emu.poweredOff {
                
                try attach()
                
            } else if options.contains(.force) || askToPowerOff() {
                
                emu.powerOffAsync()
                try attach()
                emu.powerOnAsync()
                try emu.runAsync()
            }
        }
        
        if options.contains(.remember) {
            
            MediaManager.noteNewRecentlyAttachedHdrURL(url)
        }
        return attached
    }
    
    func importFolder(hd n: Int, url: URL, force: Bool = false) throws {
        
        guard let emu = emu else { return }
        
        var hdn: HardDriveProxy { return emu.hd(n)! }
        
        if force || proceedWithUnsavedHardDisk(drive: hdn) {
            
            try hdn.importFiles(url: url)
        }
    }
    
    func ejectDisc() {

        emu?.cd0.eject()
        unpackedDisc = nil
    }

    func detach(hd n: Int, force: Bool = false) throws {
        
        guard let emu = emu else { return }
        
        var hdn: HardDriveProxy { return emu.hd(n)! }
        
        func detach() throws {
            
            emu.setAsync(.HDC_CONNECT, drive: n, enable: false)
        }
        
        if force || proceedWithUnsavedHardDisk(drive: hdn) {
            
            if emu.poweredOff {
                
                try detach()
                
            } else if force || askToPowerOff() {
                
                emu.powerOffAsync()
                try detach()
                emu.powerOnAsync()
                try emu.runAsync()
            }
        }
    }
}

@MainActor
extension MediaManager {
    
    /*
    func installAros() {
        
        installAros(crc32: vamiga.CRC32_AROS_55696)
    }
    */
    
    func installAros(crc32: UInt32 = retro.vault.CRC32_AROS_20250219) {
        
        switch crc32 {
            
        case retro.vault.CRC32_AROS_54705:       // Taken from UAE
            installAros(rom: "aros-svn54705-rom", ext: "aros-svn54705-ext")
            
        case retro.vault.CRC32_AROS_55696:       // Taken from SAE
            installAros(rom: "aros-svn55696-rom", ext: "aros-svn55696-ext")
            
        case retro.vault.CRC32_AROS_20250219:    // 2025 version
            installAros(rom: "aros-20250219-rom", ext: "aros-20250219-ext")
            
        default:
            fatalError()
        }
    }
    
    func installDiagRom(crc32: UInt32 = retro.vault.CRC32_DIAG20) {
        
        switch crc32 {
            
        case retro.vault.CRC32_DIAG121:
            install(rom: "diagrom-121")
            
        case retro.vault.CRC32_DIAG13:
            install(rom: "diagrom-13")

        case retro.vault.CRC32_DIAG20:
            install(rom: "diagrom-20")

        default:
            fatalError()
        }
    }
    
    func installAros(rom: String, ext: String) {
        
        guard let config = mycontroller.config, let emu = emu else { return }
        
        // Install both Roms
        install(rom: rom)
        install(ext: ext)
        
        // Configure the location of the exansion Rom
        config.extStart = 0xE0
        
        // Make sure the machine has enough Ram to run Aros
        let chip = emu.get(.MEM_CHIP_RAM)
        let slow = emu.get(.MEM_SLOW_RAM)
        let fast = emu.get(.MEM_FAST_RAM)
        if chip + slow + fast < 1024*1024 { config.slowRam = 512 }
    }
    
    func install(rom: String) {
        
        let data = NSDataAsset(name: rom)!.data
        try? emu?.mem.loadRom(buffer: data)
    }
    
    func install(ext: String) {
        
        let data = NSDataAsset(name: ext)!.data
        try? emu?.mem.loadExt(buffer: data)
    }
}
