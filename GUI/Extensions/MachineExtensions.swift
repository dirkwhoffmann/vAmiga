// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* This file adapts the shared Swift helpers (swiftlib) to vAmiga. */

extension URL {

    // Name of the application's folder in Application Support
    static let appName = "vAmiga"

    // File types that are extracted from zip and gz archives (vAmiga doesn't unpack archives)
    static let unpackableTypes: [String] = []

    // Suffixes of the media files (the same as in SiAmiga)
    static let diskSuffixes = ["adf", "adz", "eadf", "img", "st", "dms", "exe"]
    static let hdSuffixes = ["hdf", "hdz"]
    static let discSuffixes = ["iso", "cue", "bin"]

    var isRVM: Bool { return self.pathExtension.lowercased() == "rvm" }
    var isWorkspace: Bool { return self.lastPathComponent.hasSuffix(".vamiga") }
    var isDiskImage: Bool { DiskImageProxy.about(self).format != .UNKNOWN }
    var isDiscImage: Bool { CdDriveProxy.isDiscImage(self) }
    var isFloppyDiskImage: Bool { FloppyDiskImageProxy.about(self).format != .UNKNOWN }
    var isHardDiskImage: Bool { HardDiskImageProxy.about(self).format != .UNKNOWN }
}

extension NSColor {

    convenience init(amigaRGB: UInt16) {
        
        let r = CGFloat((amigaRGB >> 8) & 0xF)
        let g = CGFloat((amigaRGB >> 4) & 0xF)
        let b = CGFloat(amigaRGB & 0xF)
        
        self.init(red: r / 15.0, green: g / 15.0, blue: b / 15.0, alpha: 1.0)
    }

    func amigaRGB() -> UInt16 {
        
        let r = UInt16(redComponent * 15.0)
        let g = UInt16(greenComponent * 15.0)
        let b = UInt16(blueComponent * 15.0)
        
        return (r << 8) | (g << 4) | b
    }
}
