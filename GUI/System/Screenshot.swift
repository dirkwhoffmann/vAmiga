// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class Screenshot: CustomStringConvertible {
    
    // The actual screenshot
    var screen: NSImage?
    
    // Proposed file format for this screenshot
    var format = NSBitmapImageRep.FileType.jpeg
    
    // Creation date
    var date = Date()

    // Image width and height
    var width: Int { return Int(screen?.size.width ?? 0) }
    var height: Int { return Int(screen?.size.height ?? 0) }

    // Indicates if the upscaled texture has been recorded
    var upscaled: Bool { return height > 1000 }

    // Textual description of the image source
    var sourceString: String {
        return upscaled ? "upscaled texture" : "emulator texture"
    }
    
    // Textual description of the image format
    var formatString: String {
        switch format {
        case .tiff: return "TIFF image"
        case .bmp:  return "BMP image"
        case .gif:  return "GIF image"
        case .jpeg: return "JPEG image"
        case .png:  return "PNG image"
        default:    return "Image"
        }
    }
    
    // Combined textual description
    var description: String {
        return formatString + " from " + sourceString
    }
    
    // Textual representation of the image size
    var sizeString: String {
        return screen != nil ? "\(width) x \(height)" : ""
    }
    
    // The file this screenshot was loaded from or saved to
    var url: URL?

    // Returns the screenshots stored in a folder, oldest first
    static func files(in folder: URL) -> [URL] {

        let types = ["TIFF", "TIF", "BMP", "GIF", "JPG", "JPEG", "PNG"]
        let files = (try? folder.contents(allowedTypes: types)) ?? []

        // Files are named after their creation date (see save(in:))
        return files.sorted {
            $0.deletingPathExtension().lastPathComponent < $1.deletingPathExtension().lastPathComponent
        }
    }

    init(screen: NSImage, format: NSBitmapImageRep.FileType) {
        
        self.screen = screen
        self.format = format
        date = Date()
    }
    
    convenience init?(fromUrl url: URL) {
        
        guard let format = url.imageFormat else { return nil }
        guard let image = NSImage(contentsOf: url) else { return nil }

        self.init(screen: image, format: format)
        self.url = url
    }
    
    // Saves the screenshot into a folder, named after its creation date
    @discardableResult
    func save(in folder: URL) throws -> URL {

        try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)

        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "yyyy-MM-dd 'at' HH.mm.ss"
        let name = "Screenshot " + formatter.string(from: date)

        // Screenshots taken within the same second get a number
        var url = folder.appendingPathComponent(name).byAddingExtension(for: format)
        var nr = 2
        while FileManager.default.fileExists(atPath: url.path) {
            url = folder.appendingPathComponent("\(name) (\(nr))").byAddingExtension(for: format)
            nr += 1
        }

        try save(url: url)
        return url
    }

    func save(url: URL) throws {
        
        // Convert to target format
        guard let data = screen?.representation(using: format) else {
            throw AppError("Failed to encode the screenshot.")
        }
        
        // Save to file
        try data.write(to: url, options: .atomic)
        self.url = url
    }
}
