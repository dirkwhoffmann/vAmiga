// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class BankTableView: NSTableView {
    
    @IBOutlet weak var inspector: MemoryInspector!
    
    // Displayed memory bank
    var bank = 0

    // Data caches
    var bankCache: [Int: MemorySource] = [:]

    override init(frame frameRect: NSRect) { super.init(frame: frameRect); commonInit() }
    required init?(coder: NSCoder) { super.init(coder: coder); commonInit() }
    
    func commonInit() {

        delegate = self
        dataSource = self
        target = self
        action = #selector(clickAction(_:))
    }
    
    func cache() {

        guard let inspector = inspector else { return }

        for i in 0 ..< 256 {
            bankCache[i] = inspector.memSrc(bank: i)
        }
    }

    func refresh(count: Int = 0, full: Bool = false) {

        if count % 8 != 0 { return }

        cache()
        reloadData()
    }

    @IBAction func clickAction(_ sender: NSTableView!) {

        inspector.jumpTo(bank: sender.clickedRow)
    }
}

extension BankTableView: NSTableViewDataSource {
    
    func numberOfRows(in tableView: NSTableView) -> Int { return 256; }
    
    func tableView(_ tableView: NSTableView, objectValueFor tableColumn: NSTableColumn?, row: Int) -> Any? {
        
        switch tableColumn?.identifier.rawValue {

        case "source":

            switch bankCache[row] {
                
            case .NONE:          return "Unmapped"
            case .CHIP:          return "Chip Ram"
            case .CHIP_MIRROR:   return "Chip Ram Mirror"
            case .SLOW:          return "Slow Ram"
            case .SLOW_MIRROR:   return "Slow Ram Mirror"
            case .FAST:          return "Fast Ram"
            case .CIA:           return "CIA"
            case .CIA_MIRROR:    return "CIA Mirror"
            case .RTC:           return "Real-time Clock"
            case .CUSTOM:        return "Chipset"
            case .CUSTOM_MIRROR: return "Chipset Mirror"
            case .ZOR2_AUTOCONF: return "Zorro II Autoconf"
            case .ZOR2:          return "Zorro II device"
            case .ROM:           return "Rom"
            case .ROM_MIRROR:    return "Rom Mirror"
            case .WOM:           return "Wom"
            case .EXT:           return "Extended Rom"
            case .MOBO:          return "Motherboard Ram"
            case .ZOR3_AUTOCONF: return "Zorro III Autoconf"
            case .ZOR3:          return "Zorro III device"
            case .MOBO_REGS:     return "Motherboard Registers"
            case .SDMAC:         return "SCSI Controller"
            case .IDE:           return "IDE Controller"
            case .GAYLE:         return "Gayle"
            case .AKIKO:         return "Akiko"
            default:             fatalError()
            }

        default:
            return String(format: "%02X", row)
        }
    }
}

extension BankTableView: NSTableViewDelegate {
    
    func tableView(_ tableView: NSTableView, willDisplayCell cell: Any, for tableColumn: NSTableColumn?, row: Int) {
        
        if let cell = cell as? NSTextFieldCell {

            if bankCache[row] == .NONE {
                cell.textColor = .gray
            } else {
                cell.textColor = .labelColor
            }
        }
    }
}
