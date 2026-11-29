// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class MemorySettingsViewController: SettingsViewController {

    // Chip RAM
    @IBOutlet weak var chipRamPopup: NSPopUpButton!
    @IBOutlet weak var chipRamInfo1: NSTextField!
    @IBOutlet weak var chipRamInfo2: NSTextField!

    // Slow RAM
    @IBOutlet weak var slowRamPopup: NSPopUpButton!
    @IBOutlet weak var slowRamInfo1: NSTextField!
    @IBOutlet weak var slowRamInfo2: NSTextField!
    @IBOutlet weak var slowRamIcon: NSButton!

    // Fast RAM
    @IBOutlet weak var fastRamPopup: NSPopUpButton!
    @IBOutlet weak var fastRamInfo1: NSTextField!
    @IBOutlet weak var fastRamInfo2: NSTextField!
    @IBOutlet weak var fastRamIcon: NSButton!

    // Motherboard RAM
    @IBOutlet weak var moboRamPopup: NSPopUpButton!
    @IBOutlet weak var moboRamInfo1: NSTextField!
    @IBOutlet weak var moboRamInfo2: NSTextField!
    @IBOutlet weak var moboRamIcon: NSButton!

    // Zorro III RAM
    @IBOutlet weak var z3RamPopup: NSPopUpButton!
    @IBOutlet weak var z3RamInfo1: NSTextField!
    @IBOutlet weak var z3RamInfo2: NSTextField!
    @IBOutlet weak var z3RamIcon: NSButton!

    // Memory Properties
    @IBOutlet weak var ramInitPattern: NSPopUpButton!
    @IBOutlet weak var unmappingType: NSPopUpButton!

    // Warning
    @IBOutlet weak var warnImage: NSButton!

    override var showLock: Bool { true }

    override func viewDidLoad() {

        log(.lifetime)
    }

    //
    // Methods from SettingsViewController
    //

    override func refresh() {

        super.refresh()

        refreshToolbar()
        refreshMemory()
    }

    func refreshToolbar() {

        guard let emu = emu else { return }

        // Disable some controls
        presetPopup.isEnabled = emu.poweredOff
    }

    func refreshMemory() {

        guard let emu = emu, let config = config else { return }

        let poweredOff = emu.poweredOff
        let traits = emu.agnus.traits
        let badAgnus = traits.chipRamLimit < config.chipRam

        // Chip RAM
        let chipStart = 0
        let chipEnd = chipStart + config.chipRam * 1024
        chipRamPopup.selectItem(withTag: config.chipRam)
        chipRamInfo1.stringValue = "DRAM"
        chipRamInfo2.stringValue = String(format: "%06X - %06X", chipStart, chipEnd - 1)

        // Slow RAM
        let slowStart = 0xC00000
        let slowEnd = slowStart + config.slowRam * 1024
        slowRamPopup.selectItem(withTag: config.slowRam)
        slowRamInfo1.stringValue = "DRAM"
        slowRamInfo2.stringValue = String(format: "%06X - %06X", slowStart, slowEnd - 1)
        slowRamIcon.isHidden = config.slowRam == 0
        slowRamInfo1.isHidden = config.slowRam == 0
        slowRamInfo2.isHidden = config.slowRam == 0

        // Fast RAM
        let fastStart = 0x200000
        let fastEnd = fastStart + config.fastRam * 1024
        fastRamPopup.selectItem(withTag: config.fastRam)
        fastRamInfo1.stringValue = "DRAM"
        fastRamInfo2.stringValue = String(format: "%06X - %06X", fastStart, fastEnd - 1)
        fastRamIcon.isHidden = config.fastRam == 0
        fastRamInfo1.isHidden = config.fastRam == 0
        fastRamInfo2.isHidden = config.fastRam == 0

        // Motherboard RAM
        let moboEnd = 0x08000000
        let moboStart = moboEnd - config.moboRam * 1024
        let cpu = CPURevision(rawValue: config.cpuRev)
        let cpu24 = cpu == ._68000 || cpu == ._68010 || cpu == ._68EC020
        let board = MotherboardModel(rawValue: config.motherboard)
        let ramsey = board == .A3000 || board == .A4000
        moboRamPopup.selectItem(withTag: config.moboRam)
        if !ramsey {
            moboRamInfo1.stringValue = "Not accessible"
            moboRamInfo2.stringValue = "Requires an A3000 or A4000"
        } else if cpu24 {
            moboRamInfo1.stringValue = "Not accessible"
            moboRamInfo2.stringValue = "Requires a 32-bit CPU"
        } else {
            moboRamInfo1.stringValue = "DRAM"
            moboRamInfo2.stringValue = String(format: "%08X - %08X", moboStart, moboEnd - 1)
        }
        moboRamIcon.isHidden = config.moboRam == 0
        moboRamInfo1.isHidden = config.moboRam == 0
        moboRamInfo2.isHidden = config.moboRam == 0

        // Zorro III RAM (Kickstart usually maps the board at $40000000)
        let z3Start = 0x40000000
        let z3End = z3Start + config.z3Ram * 1024
        let zorro3 = board == .A3000 || board == .A4000
        z3RamPopup.selectItem(withTag: config.z3Ram)
        if !zorro3 {
            z3RamInfo1.stringValue = "Not accessible"
            z3RamInfo2.stringValue = "Requires an A3000 or A4000"
        } else if cpu24 {
            z3RamInfo1.stringValue = "Not accessible"
            z3RamInfo2.stringValue = "Requires a 32-bit CPU"
        } else {
            z3RamInfo1.stringValue = "DRAM"
            z3RamInfo2.stringValue = String(format: "%08X - %08X", z3Start, z3End - 1)
        }
        z3RamIcon.isHidden = config.z3Ram == 0
        z3RamInfo1.isHidden = config.z3Ram == 0
        z3RamInfo2.isHidden = config.z3Ram == 0

        // Memory properties
        ramInitPattern.selectItem(withTag: config.ramInitPattern)
        unmappingType.selectItem(withTag: config.unmappingType)

        // Disable some controls if emulator is powered on
        chipRamPopup.isEnabled = poweredOff
        slowRamPopup.isEnabled = poweredOff
        fastRamPopup.isEnabled = poweredOff
        moboRamPopup.isEnabled = poweredOff
        z3RamPopup.isEnabled = poweredOff
        ramInitPattern.isEnabled = poweredOff
        unmappingType.isEnabled = poweredOff

        // Memory warning
        warnImage.isHidden = !badAgnus
        warnImage.toolTip =
        "Chip Ram is not fully usable. " +
        "The selected Agnus revision is limited to address \(traits.chipRamLimit) KB."
    }

    override func preset(tag: Int) {

        let defaults = EmulatorProxy.defaults!

        // Modify some settings
        switch tag {

        case 0:

            // Amiga 500
            defaults.set(.MEM_CHIP_RAM, 512);

        case 1:

            // Amiga 1000
            defaults.set(.MEM_CHIP_RAM, 512);

        case 2:

            // Amiga 2000
            defaults.set(.MEM_CHIP_RAM, 512);

        case 3:

            // Amiga 500+
            defaults.set(.MEM_CHIP_RAM, 1024);

        case 4:

            // Amiga 1200
            defaults.set(.MEM_CHIP_RAM, 2048);

        default:
            fatalError()
        }

        // Update the configuration
        config?.applyMemoryUserDefaults()
    }

    override func save() {

        log(.lifetime)
        config?.saveMemoryUserDefaults()
    }

    //
    // Action functions
    //

    @IBAction func chipRamAction(_ sender: NSPopUpButton!) {

        config?.chipRam = sender.selectedTag()
    }

    @IBAction func slowRamAction(_ sender: NSPopUpButton!) {

        config?.slowRam = sender.selectedTag()
    }

    @IBAction func fastRamAction(_ sender: NSPopUpButton!) {

        config?.fastRam = sender.selectedTag()
    }

    @IBAction func moboRamAction(_ sender: NSPopUpButton!) {

        config?.moboRam = sender.selectedTag()
    }

    @IBAction func z3RamAction(_ sender: NSPopUpButton!) {

        config?.z3Ram = sender.selectedTag()
    }

    @IBAction func unmappingTypeAction(_ sender: NSPopUpButton!) {

        config?.unmappingType = sender.selectedTag()
    }

    @IBAction func ramInitPatternAction(_ sender: NSPopUpButton!) {

        config?.ramInitPattern = sender.selectedTag()
    }
}
