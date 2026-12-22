// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

//
// Type aliases
//

// 'utl' namespace
typealias Compressor = utl.Compressor

// 'retro::vault' namespace
typealias Density = retro.vault.Density
typealias Diameter = retro.vault.Diameter
typealias ImageFormat = retro.vault.ImageFormat
typealias ImageType = retro.vault.ImageType
typealias RomTraits = retro.vault.RomTraits

// 'retro::vault::amiga' namespace
typealias BootBlockId = retro.vault.amiga.BootBlockId
typealias FSBlockError = retro.vault.amiga.FSBlockError
typealias FSBlockType = retro.vault.amiga.FSBlockType
typealias FSFormat = retro.vault.amiga.FSFormat
typealias FSItemType = retro.vault.amiga.FSItemType

// 'vamiga' namespace
typealias Accessor = vamiga.Accessor
typealias AgnusInfo = vamiga.AgnusInfo
typealias AgnusRevision = vamiga.AgnusRevision
typealias AgnusStats = vamiga.AgnusMetrics
typealias AmigaInfo = vamiga.AmigaInfo
typealias BlitterInfo = vamiga.BlitterInfo
typealias CIAInfo = vamiga.CIAInfo
typealias CIARevision = vamiga.CIARev
typealias CIAStats = vamiga.CIAMetrics
typealias ControlPortDevice = vamiga.ControlPortDevice
typealias ControlPortInfo = vamiga.ControlPortInfo
typealias CopperInfo = vamiga.CopperInfo
typealias CPRevision = vamiga.Copro
typealias CPUInfo = vamiga.CPUInfo
typealias CPURevision = vamiga.CPURev
typealias DasmNumbers = vamiga.DasmNumbers
typealias DasmSyntax = vamiga.DasmSyntax
typealias DeniseInfo = vamiga.DeniseInfo
typealias DeniseRevision = vamiga.DeniseRev
typealias DiskControllerInfo = vamiga.DiskControllerInfo
typealias EventSlot = vamiga.EventSlot
typealias EventSlotEnum = vamiga.EventSlotEnum
typealias EventSlotInfo = vamiga.EventSlotInfo
typealias FloppyDriveInfo = vamiga.FloppyDriveInfo
typealias FloppyDriveType = vamiga.FloppyDriveType
typealias GamePadAction = vamiga.GamePadAction
typealias JoystickType = vamiga.JoystickType
typealias CdDriveInfo = vamiga.CdDriveInfo
typealias HardDriveInfo = vamiga.HardDriveInfo
typealias MemInfo = vamiga.MemInfo
typealias MemorySource = vamiga.MemSrc
typealias MemStats = vamiga.MemMetrics
typealias Message = vamiga.Message
typealias ModelPreset = vamiga.ModelPreset
typealias MonitorPreset = vamiga.MonitorPreset
typealias MotherboardModel = vamiga.MotherboardModel
typealias Option = vamiga.Opt
typealias Palette = vamiga.Palette
typealias PaulaInfo = vamiga.PaulaInfo
typealias Probe = vamiga.Probe
typealias ProfilePreset = vamiga.ProfilePreset
typealias RemoteServerInfo = vamiga.RemoteServerInfo
typealias RTCRevision = vamiga.RTCRevision
typealias SamplingMethod = vamiga.SamplingMethod
typealias SerialPortDevice = vamiga.SerialPortDevice
typealias SerialPortInfo = vamiga.SerialPortInfo
typealias ServerType = vamiga.ServerType
typealias SpriteInfo = vamiga.SpriteInfo
typealias SrvState = vamiga.SrvState
typealias StateMachineInfo = vamiga.StateMachineInfo
typealias UARTInfo = vamiga.UARTInfo
typealias VideoFormat = vamiga.TV
typealias Warp = vamiga.Warp
typealias WriteThroughMode = vamiga.WriteThroughMode
typealias XRayCompositor = vamiga.XRayCompositor
typealias XRayMode = vamiga.XRayMode

//
// Type extensions
//

/*
extension HIDEvent: CustomStringConvertible {

    public var description: String {

        guard let key = HIDEvent(rawValue: self.rawValue) else { return "nil" }
        return String(cString: vamiga.HIDEventEnum._key(key))
    }
}
*/

extension GamePadAction: CustomStringConvertible {

    public var description: String {

        guard let key = GamePadAction(rawValue: self.rawValue) else { return "nil" }
        return String(cString: vamiga.GamePadActionEnum._key(key))
    }
}

extension Compressor: CustomStringConvertible {

    public var description: String {
        
        switch self {
        case .NONE:     return ""
        case .GZIP:     return "GZIP"
        case .LZ4:      return "LZ4"
        case .RLE2:     return "RLE2"
        case .RLE3:     return "RLE3"
        default:        fatalError()
        }
    }
}

extension EventSlot: CustomStringConvertible {

    public var description: String { return EventSlotName(self) }
}

extension FSFormat: CustomStringConvertible {

    public var description: String {
        
        switch self {
        case .NODOS:    return "Unknown File System"
        case .OFS:      return "Original File System (OFS)"
        case .OFS_INTL: return "Original File System (OFS-INTL)"
        case .OFS_DC:   return "Original File System (OFS-DC)"
        case .OFS_LNFS: return "Original File System (OFS-LNFS)"
        case .FFS:      return "Fast File System (FFS)"
        case .FFS_INTL: return "Fast File System (FFS-INTL)"
        case .FFS_DC:   return "Fast File System (FFS-DC)"
        case .FFS_LNFS: return "Fast File System (FFS-LNFS)"
        default:        fatalError()
        }
    }
}

extension FSBlockType: CustomStringConvertible {
    
    public var description: String {
        
        switch self {
        case .UNKNOWN:    return "Unknown block type"
        case .EMPTY:      return "Empty Block"
        case .BOOT:       return "Boot Block"
        case .ROOT:       return "Root Block"
        case .BITMAP:     return "Bitmap Block"
        case .BITMAP_EXT: return "Bitmap Extension Block"
        case .USERDIR:    return "User Directory Block"
        case .FILEHEADER: return "File Header Block"
        case .FILELIST:   return "File List Block"
        case .DATA_OFS:   return "Data Block (OFS)"
        case .DATA_FFS:   return "Data Block (FFS)"
        default:                fatalError()
        }
    }
}

extension FSItemType: CustomStringConvertible {
    
    public var description: String {
        
        switch self {
        
        case .UNKNOWN:               return "Unknown"
        case .UNUSED:                return "Unused"
        case .DOS_HEADER:            return "AmigaDOS header signature"
        case .DOS_VERSION:           return "AmigaDOS version number"
        case .BOOTCODE:              return "Boot code instruction"
        case .TYPE_ID:               return "Type identifier"
        case .SUBTYPE_ID:            return "Subtype identifier"
        case .SELF_REF:              return "Block reference to itself"
        case .CHECKSUM:              return "Checksum"
        case .HASHTABLE_SIZE:        return "Hashtable size"
        case .HASH_REF:              return "Hashtable entry"
        case .PROT_BITS:             return "Protection status bits"
        case .BCPL_STRING_LENGTH:    return "BCPL string Length"
        case .BCPL_DISK_NAME:        return "Disk name (BCPL character)"
        case .BCPL_DIR_NAME:         return "Directory name (BCPL character)"
        case .BCPL_FILE_NAME:        return "File name (BCPL character)"
        case .BCPL_COMMENT:          return "Comment (BCPL character)"
        case .CREATED_DAY:           return "Creation date (days)"
        case .CREATED_MIN:           return "Creation date (minutes)"
        case .CREATED_TICKS:         return "Creation date (ticks)"
        case .MODIFIED_DAY:          return "Modification date (day)"
        case .MODIFIED_MIN:          return "Modification date (minutes)"
        case .MODIFIED_TICKS:        return "Modification date (ticks)"
        case .NEXT_HASH_REF:         return "Reference to the next hash block"
        case .PARENT_DIR_REF:        return "Parent directory block reference"
        case .FILEHEADER_REF:        return "File header block reference"
        case .EXT_BLOCK_REF:         return "Next extension block reference"
        case .BITMAP_BLOCK_REF:      return "Bitmap block reference"
        case .BITMAP_EXT_BLOCK_REF:  return "Extension bitmap block reference"
        case .BITMAP_VALIDITY:       return "Bitmap validity bits"
        case .DATA_BLOCK_REF_COUNT:  return "Number of data block references"
        case .FILESIZE:              return "File size"
        case .DATA_BLOCK_NUMBER:     return "Position in the data block chain"
        case .DATA_BLOCK_REF:        return "Data block reference"
        case .FIRST_DATA_BLOCK_REF:  return "Reference to the first data block"
        case .NEXT_DATA_BLOCK_REF:   return "Reference to next data block"
        case .DATA_COUNT:            return "Number of stored data bytes"
        case .DATA:                  return "Data byte"
        case .BITMAP:                return "Block allocation table"
            
        default:
            fatalError()
        }
    }
}

extension FSBlockError {

    func description(expected exp: Int = 0) -> String {
        
        switch self {

        case .OK:
            return ""
        case .EXPECTED_VALUE:
            return String(format: "Expected $%02X", exp)
        case .EXPECTED_SMALLER_VALUE:
            return String(format: "Expected a value less or equal $%02X", exp)
        case .EXPECTED_NO_REF:
            return "Did not expect a block reference here"
        case .EXPECTED_REF:
            return "Expected a block reference"
        case .EXPECTED_SELFREF:
            return "Expected a self-reference"
        case .EXPECTED_BITMAP_BLOCK:
            return "Expected a link to a bitmap block"
        case .EXPECTED_BITMAP_EXT_BLOCK:
            return "Expected a link to a bitmap extension block"
        case .EXPECTED_HASHABLE_BLOCK:
            return "Expected a link to a hashable block"
        case .EXPECTED_USERDIR_OR_ROOT:
            return "Expected a link to a directory"
        case .EXPECTED_DATA_BLOCK:
            return "Expected a link to a data block"
        case .EXPECTED_FILE_HEADER_BLOCK:
            return "Expected a link to a file header block"
        case .EXPECTED_FILE_LIST_BLOCK:
            return "Expected a link to a file extension block"
        case .EXPECTED_DATABLOCK_NR:
            return "Invalid data block position number"
        case .INVALID_HASHTABLE_SIZE:
            return "Expected $48 (72 hash table entries)"
        default:
            warn("\(self)")
            fatalError()
        }
    }
}
