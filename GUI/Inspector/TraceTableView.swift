// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class TraceTableView: NSTableView {

    @IBOutlet weak var inspector: Inspector!
    var emu: EmulatorProxy? { return inspector?.parent.emu }
    var cpu: CPUProxy? { return emu?.cpu }

    // Data caches
    var numRows = 0
    var addrInRow: [Int: String] = [:]
    var flagsInRow: [Int: String] = [:]
    var instrInRow: [Int: String] = [:]

    override init(frame frameRect: NSRect) { super.init(frame: frameRect); commonInit() }
    required init?(coder: NSCoder) { super.init(coder: coder); commonInit() }
    
    func commonInit() {

        dataSource = self
        target = self
    }
        
    private func cache() {

        guard let cpu = cpu else { return }

        // Suspend once for the whole table (the disassembler calls suspend as well)
        emu?.suspend()
        defer { emu?.resume() }

        numRows = cpu.loggedInstructions

        for i in 0 ..< numRows {
            
            var len = 0
            addrInRow[i] = cpu.disassembleRecorded(i, format: "%p", length: &len, numbers: inspector.dasmNumbers)
            instrInRow[i] = cpu.disassembleRecorded(i, format: "%i", length: &len, numbers: inspector.dasmNumbers)
            flagsInRow[i] = cpu.disassembleRecorded(i, format: "%f", length: &len, numbers: inspector.dasmNumbers)
        }
    }

    func refresh(count: Int = 0, full: Bool = false) {

        cache()
        reloadData()
    }
}

extension TraceTableView: NSTableViewDataSource {
    
    func numberOfRows(in tableView: NSTableView) -> Int {

        return numRows
    }
    
    func tableView(_ tableView: NSTableView, objectValueFor tableColumn: NSTableColumn?, row: Int) -> Any? {
        
        switch tableColumn?.identifier.rawValue {
            
        case "addr":
            return addrInRow[row]
        case "flags":
            return flagsInRow[row]
        case "instr":
            return instrInRow[row]
        default:
            return "???"
        }
    }
}
