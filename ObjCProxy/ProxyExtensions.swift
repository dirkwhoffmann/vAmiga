// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

extension AmigaProxy {

    func loadSnapshot(url: URL) throws {

        let exception = ExceptionWrapper()
        loadSnapshot(from: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func saveSnapshot(url: URL, compressor: Compressor) throws {

        let exception = ExceptionWrapper()
        saveSnapshot(to: url, compressor: compressor, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func loadWorkspace(url: URL) throws {
        
        let exception = ExceptionWrapper()
        loadWorkspace(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func saveWorkspace(url: URL) throws {
        
        let exception = ExceptionWrapper()
        saveWorkspace(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func loadWorkspace(capsule: CapsuleProxy) throws {

        let exception = ExceptionWrapper()
        loadWorkspace(fromCapsule: capsule, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func link(capsule: CapsuleProxy) throws {

        let exception = ExceptionWrapper()
        linkCapsule(capsule, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func unlinkCapsule() throws {

        let exception = ExceptionWrapper()
        unlinkCapsule(exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    // Stores an encoded image in the capsule. Returns the screenshot's UUID.
    @discardableResult
    func saveScreenshot(data: Data, extension ext: String, capsule: CapsuleProxy) throws -> String {

        let exception = ExceptionWrapper()
        let uuid = saveScreenshot(data, extension: ext, toCapsule: capsule, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
        return uuid ?? ""
    }

    func removeScreenshot(uuid: String, capsule: CapsuleProxy) throws {

        let exception = ExceptionWrapper()
        removeScreenshot(uuid, fromCapsule: capsule, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}

extension CapsuleProxy {

    // Creates a new capsule for an Amiga on disk
    static func create(url: URL, name: String) throws -> CapsuleProxy {

        let exception = ExceptionWrapper()
        let result = CapsuleProxy.create(with: url, name: name, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
        guard let capsule = result else { throw AppError("Failed to create \(url.path).") }
        return capsule
    }

    // Opens an existing capsule, refusing those of other platforms
    static func open(url: URL) throws -> CapsuleProxy {

        let exception = ExceptionWrapper()
        let result = CapsuleProxy.open(with: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
        guard let capsule = result else { throw AppError("Failed to open \(url.path).") }
        if !capsule.isAmiga { throw AppError("\(url.lastPathComponent) does not contain an Amiga.") }
        return capsule
    }

    // The snapshots stored in the capsule, oldest first
    var snapshots: [CapsuleSnapshot] {

        var result: [CapsuleSnapshot] = []
        for nr in (0..<snapshotCount).reversed() {
            if let uuid = snapshotUuid(nr), let date = snapshotDate(nr), let url = snapshotUrl(nr) {
                result.append(CapsuleSnapshot(uuid: uuid, date: date, url: url, previewUrl: snapshotPreviewUrl(nr)))
            }
        }
        return result
    }

    func removeSnapshot(uuid: String) throws {

        let exception = ExceptionWrapper()
        removeSnapshot(uuid, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func shrinkSnapshots(to count: Int) throws {

        let exception = ExceptionWrapper()
        shrinkSnapshots(count, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func copySnapshots(from source: CapsuleProxy) throws {

        let exception = ExceptionWrapper()
        copySnapshots(from: source, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    // The screenshots stored in the capsule, oldest first
    var screenshots: [CapsuleScreenshot] {

        var result: [CapsuleScreenshot] = []
        for nr in (0..<screenshotCount).reversed() {
            if let uuid = screenshotUuid(nr), let date = screenshotDate(nr), let url = screenshotFileUrl(nr) {
                result.append(CapsuleScreenshot(uuid: uuid, date: date, url: url))
            }
        }
        return result
    }

    func copyScreenshots(from source: CapsuleProxy) throws {

        let exception = ExceptionWrapper()
        copyScreenshots(from: source, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}

// A screenshot stored in a capsule
struct CapsuleScreenshot {

    let uuid: String
    let date: Date
    let url: URL
}

// A snapshot stored in a capsule
struct CapsuleSnapshot {

    let uuid: String
    let date: Date
    let url: URL
    let previewUrl: URL?

    // Size of the snapshot file in bytes
    var size: Int { (try? url.resourceValues(forKeys: [.fileSizeKey]))?.fileSize ?? 0 }

    var previewImage: NSImage? { previewUrl.flatMap { NSImage(contentsOf: $0) } }
}

extension MakeWithFile {
    
    static func make(with url: URL) throws -> Self {
        
        let exc = ExceptionWrapper()
        let obj = make(withFile: url.path, exception: exc)
        if exc.fault != 0 { throw AppError(exc) }
        return obj!
    }
}

extension MakeWithDrive {
    
    static func make(with drive: FloppyDriveProxy, format: ImageFormat) throws -> Self {

        let exc = ExceptionWrapper()
        let obj = make(withDrive: drive, format: format, exception: exc)
        if exc.fault != 0 { throw AppError(exc) }
        return obj!
    }
}

extension MakeWithHardDrive {

    static func make(with drive: HardDriveProxy, format: ImageFormat) throws -> Self {

        let exc = ExceptionWrapper()
        let obj = make(withDrive: drive, format: format,  exception: exc)
        if exc.fault != 0 { throw AppError(exc) }
        return obj!
    }
}

/*
extension HardDiskImageProxy {

    static func make(with hdr: HardDriveProxy, format: ImageFormat) throws -> Self {

        let exc = ExceptionWrapper()
        let obj = make(withDrive: hdr, format: format,  exception: exc)
        if exc.fault != 0 { throw AppError(exc) }
        return obj!
    }
}
*/

extension MakeWithFileSystem {
    
    static func make(with fs: FileSystemProxy) throws -> Self {
        
        let exc = ExceptionWrapper()
        let obj = make(withFileSystem: fs, exception: exc)
        if exc.fault != 0 { throw AppError(exc) }
        return obj!
    }
}

extension EmulatorProxy {

    func launch() throws {
        
        let exception = ExceptionWrapper()
        launch(exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func launch(listener: MessageListener) throws
    {
        let exception = ExceptionWrapper()
        launch(listener, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func checkReady() throws {
        
        let exception = ExceptionWrapper()
        checkReady(exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func runAsync() throws {
        
        let exception = ExceptionWrapper()
        runAsync(exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func exportConfig(url: URL) throws {

        let exception = ExceptionWrapper()
        exportConfig(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}

extension MemProxy {


    func loadRom(buffer: Data) throws {

        let exception = ExceptionWrapper()
        loadRom(fromBuffer: buffer, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func loadRom(_ url: URL) throws {

        let exception = ExceptionWrapper()
        loadRom(fromFile: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func loadExt(buffer: Data) throws {

        let exception = ExceptionWrapper()
        loadExt(fromBuffer: buffer, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func loadExt(_ url: URL) throws {

        let exception = ExceptionWrapper()
        loadExt(fromFile: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func saveRom(_ url: URL) throws {

        let exception = ExceptionWrapper()
        saveRom(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func saveWom(_ url: URL) throws {

        let exception = ExceptionWrapper()
        saveWom(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func saveExt(_ url: URL) throws {

        let exception = ExceptionWrapper()
        saveExt(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func symbolize(addr: Int, accessor: Accessor = .CPU) -> String? {
        
        switch memSrc(accessor, addr: addr) {
            
        case .NONE:                     return "-"
        case .CHIP, .CHIP_MIRROR:       return "CHIP"
        case .SLOW, .SLOW_MIRROR:       return "SLOW"
        case .FAST:                     return "FAST"
        case .CIA, .CIA_MIRROR:         return "CIA"
        case .RTC:                      return "RTC"
        case .CUSTOM, .CUSTOM_MIRROR:   return regName(addr)
        case .ZOR2_AUTOCONF:            return "ACONF"
        case .ZOR2:                     return "ZORRO"
        case .ROM, .ROM_MIRROR:         return "ROM"
        case .WOM:                      return "WOM"
        case .EXT:                      return "ROM"
        case .MOBO:                     return "MOBO"
        case .ZOR3_AUTOCONF:            return "ACONF"
        case .ZOR3:                     return "ZORRO"
        case .MOBO_REGS:                return "MBREG"
        case .SDMAC:                    return "SDMAC"
        case .GAYLE:                    return "GAYLE"
        default:                        return nil
        }
    }
}

extension FloppyDriveProxy {

    func swap(url: URL) throws {

        let exception = ExceptionWrapper()
        insertFile(url, protected: false, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func insertNew(fileSystem: FSFormat, bootBlock: BootBlockId, name: String, url: URL?) throws {

        let exception = ExceptionWrapper()
        insertBlankDisk(fileSystem, bootBlock: bootBlock, name: name, url: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func writeToFile(url: URL) throws {

        let exception = ExceptionWrapper()
        write(toFile: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}

extension HardDriveProxy {

    func attach(url: URL) throws {

        let exception = ExceptionWrapper()
        attachFile(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func attach(c: Int, h: Int, s: Int, b: Int) throws {

        let exception = ExceptionWrapper()
        attach(c, h: h, s: s, b: b, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func importFiles(url: URL) throws {

        let exception = ExceptionWrapper()
        importFiles(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func loadIntoMemory() throws {

        let exception = ExceptionWrapper()
        load(intoMemory: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func saveAs(url: URL) throws {

        let exception = ExceptionWrapper()
        save(as: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
    
    func format(fs: FSFormat, name: String) throws {

        let exception = ExceptionWrapper()
        format(fs, name: name, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func changeGeometry(c: Int, h: Int, s: Int, b: Int = 512) throws {

        let exception = ExceptionWrapper()
        changeGeometry(c, h: h, s: s, b: b, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }

    func writeToFile(url: URL) throws {

        let exception = ExceptionWrapper()
        write(toFile: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}

@MainActor
extension RetroShellProxy {
  
    func executeScript(url: URL) throws {
        
        let exception = ExceptionWrapper()
        executeScript(url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}

extension AnyFileProxy {
    
    @discardableResult
    func writeToFile(url: URL) throws -> Int {
        
        let exception = ExceptionWrapper()
        let result = write(toFile: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
        
        return result
    }
}

extension DiskImageProxy {

    @discardableResult
    func writeToFile(url: URL) throws -> Int {

        let exception = ExceptionWrapper()
        let result = write(toFile: url, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }

        return result
    }
}

extension DiskImageProxy {

    func icon(protected: Bool = false) -> NSImage? {

        if let proxy = self as? FloppyDiskImageProxy {

            return icon(diameter: proxy.diameter,
                        density: proxy.density,
                        protected: protected)
        }

        switch format {

        case .HDF, .HDZ:

            var name = "hdf"
            if protected { name += "_protected" }
            return NSImage(named: name)!

        default:
            return nil
        }
    }

    func icon(diameter: Diameter, density: Density, protected: Bool = false) -> NSImage? {

        switch format {

        case .ADF, .EADF, .IMG:

            var name = (density == .HD ? "hd" : "dd") + (format == .IMG ? "_dos" : "_adf")
            if protected { name += "_protected" }
            return NSImage(named: name)!

        default:
            return nil
        }
    }
}

extension FloppyDiskImageProxy {

    /*
    func icon(protected: Bool = false) -> NSImage? {

        var name = ""

        switch format {

        case .ADF, .EADF, .IMG:

            name = (density == .HD ? "hd" : "dd") + (format == .IMG ? "_dos" : "_adf")
            // (format == .IMG ? "_dos" : info.dos == .NODOS ? "_other" : "_adf")

        default:

            name = ""
        }

        if protected { name += "_protected" }
        return NSImage(named: name)!
    }
    */
}

extension HardDiskImageProxy {

    /*
    func icon(protected: Bool = false) -> NSImage {

        var name = ""

        switch format {

        case .HDF, .HDZ:

            name = "hdf"

        default:

            name = ""
        }

        if protected { name += "_protected" }
        return NSImage(named: name)!
    }
    */

    @discardableResult
    func writePartitionToFile(url: URL, partition nr: Int) throws -> Int {

        let exception = ExceptionWrapper()
        let result = write(toFile: url, partition: nr, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }

        return result
    }
}

extension FileSystemProxy {

    static func make(with file: FloppyDiskImageProxy) throws -> FileSystemProxy {

        let exception = ExceptionWrapper()
        let result = FileSystemProxy.make(withImage: file, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }

        return result!
    }

    static func make(with file: HardDiskImageProxy, partition: Int = 0) throws -> FileSystemProxy {

        let exception = ExceptionWrapper()
        let result = FileSystemProxy.make(withImage: file, partition: partition, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }

        return result!
    }

    func export(url: URL, recursive: Bool = true, contents: Bool = true) throws {

        let exception = ExceptionWrapper()
        export(url.path, recursive: recursive, contents: contents, exception: exception)
        if exception.fault != 0 { throw AppError(exception) }
    }
}


//
// Other extensions
//

@MainActor
extension EmulatorProxy {
    
    func df(_ nr: Int) -> FloppyDriveProxy? {
        
        switch nr {
            
        case 0: return df0
        case 1: return df1
        case 2: return df2
        case 3: return df3
            
        default:
            return nil
        }
    }

    func df(_ item: NSButton!) -> FloppyDriveProxy? { return df(item.tag) }
    func df(_ item: NSMenuItem!) -> FloppyDriveProxy? { return df(item.tag) }

    func hd(_ nr: Int) -> HardDriveProxy? {
        
        switch nr {

        case 0: return hd0
        case 1: return hd1
        case 2: return hd2
        case 3: return hd3

        default:
            return nil
        }
    }

    func hd(_ item: NSButton!) -> HardDriveProxy? { return hd(item.tag) }
    func hd(_ item: NSMenuItem!) -> HardDriveProxy? { return hd(item.tag) }
    
    func image(data: UnsafeMutablePointer<UInt8>?, size: NSSize) -> NSImage {
        
        var bitmap = data
        let width = Int(size.width)
        let height = Int(size.height)
                
        let imageRep = NSBitmapImageRep(bitmapDataPlanes: &bitmap,
                                        pixelsWide: width,
                                        pixelsHigh: height,
                                        bitsPerSample: 8,
                                        samplesPerPixel: 4,
                                        hasAlpha: true,
                                        isPlanar: false,
                                        colorSpaceName: NSColorSpaceName.calibratedRGB,
                                        bytesPerRow: 4 * width,
                                        bitsPerPixel: 32)
        
        let image = NSImage(size: (imageRep?.size)!)
        image.addRepresentation(imageRep!)
        // image.makeGlossy()
        
        return image
    }
}

@MainActor
extension FloppyDriveProxy {
    
    var templateIcon: NSImage? {

        if !info.hasDisk { return nil }
        let icon = Symbol.get(info.hasProtectedDisk ? .floppy35wp : .floppy35, size: 25)
        if info.hasModifiedDisk { icon.tint(.gray) }
        
        return icon
    }
    
    var toolTip: String? {
        
        return nil
    }
    
    var ledIcon: NSImage? {
        
        let info = info

        if !info.isConnected { return nil }

        if info.motor {
            if info.writing {
                return NSImage(named: "ledRed")
            } else {
                return NSImage(named: "ledGreen")
            }
        } else {
            return NSImage(named: "ledGrey")
        }
    }
}

@MainActor
extension HardDriveProxy {
    
    var templateIcon: NSImage? {
        
        var icon: NSImage?
                
        switch controller.info.state {

        case .UNDETECTED, .INITIALIZING:
            icon = Symbol.get(.exclamationmark)
            
        default:
            icon = Symbol.get(.harddrive)
            if info.hasModifiedDisk { icon?.tint(.gray) }
        }
        
        return icon
    }
    
    var toolTip: String? {
        
        switch controller.info.state {
            
        case .UNDETECTED:
            return "The hard drive is waiting to be initialized by the OS."
            
        case .INITIALIZING:
            return "The OS has started to initialize the hard drive. If the " +
            "condition persists the hard drive is not valid or incompatible " +
            "with the chosen setup."
            
        default:
            return nil
        }
    }
    
    func ledIcon(info: HardDriveInfo) -> NSImage? {

        if !info.isConnected { return nil }

        switch info.state {
            
        case .IDLE: return NSImage(named: "ledGrey")
        case .READING: return NSImage(named: "ledGreen")
        case .WRITING: return NSImage(named: "ledRed")
            
        default: fatalError()
        }
    }
}

@MainActor
extension RemoteManagerProxy {
    
    var icon: NSImage? {

        var numActive = 0
        var numConnected = 0

        func count(_ info: RemoteServerInfo) {

            if info.state != .OFF { numActive += 1 }
            if info.state == .CONNECTED { numConnected += 1 }
        }

        let info = info
        count(info.rshInfo)
        count(info.gdbInfo)
        count(info.promInfo)
        count(info.serInfo)
        count(info.mcpInfo)

        if numConnected > 0 { return Symbol.get(.serverConnected) }
        if numActive > 0 { return Symbol.get(.serverListening) }

        return nil
    }
}
