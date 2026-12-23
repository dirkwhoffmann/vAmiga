// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class SummarySettingsViewController: SettingsViewController {

    @IBOutlet weak var zoneButton: NSButton!
    @IBOutlet weak var modelHeader: NSTextField!
    @IBOutlet weak var modelText: NSTextField!
    @IBOutlet weak var monitorText: NSTextField!
    @IBOutlet weak var profileText: NSTextField!

    // Preset menus (submenus of the preset button)
    var modelMenu = NSMenu()
    var monitorMenu = NSMenu()
    var profileMenu = NSMenu()

    // Menu entries
    let modelItems: [(tag: Int, title: String)] = [

        (ModelPreset.A500.rawValue, "Amiga 500"),
        (ModelPreset.A1000.rawValue, "Amiga 1000"),
        (ModelPreset.A2000.rawValue, "Amiga 2000"),
        (ModelPreset.A500P.rawValue, "Amiga 500+"),
        (ModelPreset.A600.rawValue, "Amiga 600"),
        (ModelPreset.A1200.rawValue, "Amiga 1200"),
        (ModelPreset.A3000.rawValue, "Amiga 3000"),
        (ModelPreset.A4000.rawValue, "Amiga 4000"),
        (ModelPreset.CD32.rawValue, "Amiga CD32"),
        (ModelPreset.CDTV.rawValue, "Commodore CDTV")
    ]

    let monitorItems: [(tag: Int, title: String)] = [

        (MonitorPreset.TFT.rawValue, "TFT"),
        (MonitorPreset.CRT.rawValue, "CRT")
    ]

    let profileItems: [(tag: Int, title: String)] = [

        (ProfilePreset.DEFAULT.rawValue, "Default"),
        (ProfilePreset.GAMING.rawValue, "Gaming"),
        (ProfilePreset.PRODUCTIVITY.rawValue, "Productivity")
    ]

    override var showLock: Bool { true }

    override func viewDidLoad() {

        log(.lifetime)

        // Add the preset menus to the preset button
        let menu = presetPopup.menu!
        while menu.items.count > 2 { menu.removeItem(at: 2) }
        menu.addItem(NSMenuItem.separator())
        add(modelMenu, title: "Computer", items: modelItems, action: #selector(modelAction(_:)))
        add(monitorMenu, title: "Monitor", items: monitorItems, action: #selector(monitorAction(_:)))
        add(profileMenu, title: "Profile", items: profileItems, action: #selector(profileAction(_:)))

        zoneButton.target = self
        zoneButton.action = #selector(zoneAction(_:))
    }

    func add(_ submenu: NSMenu, title: String, items: [(tag: Int, title: String)], action: Selector) {

        for item in items {

            let menuItem = NSMenuItem(title: item.title, action: action, keyEquivalent: "")
            menuItem.target = self
            menuItem.tag = item.tag
            submenu.addItem(menuItem)
        }

        let menuItem = NSMenuItem(title: title, action: nil, keyEquivalent: "")
        menuItem.submenu = submenu
        presetPopup.menu!.addItem(menuItem)
    }

    //
    // Probing the configuration
    //

    // Checks whether the emulator is configured with the given preset options.
    // Options that apply to all components (id -1) are checked for the first component.
    func matches(_ options: [[NSNumber]], ignoring: [Option] = []) -> Bool {

        guard let emu = emu else { return false }

        let ignored = ignoring.map { $0.rawValue }
        for o in options where !ignored.contains(o[0].intValue) {

            guard let opt = Option(rawValue: o[0].intValue) else { return false }
            if emu.get(opt, id: max(0, o[1].intValue)) != o[2].intValue { return false }
        }
        return true
    }

    // Returns the model preset that fits the current configuration, if any.
    // The installed Rom is not taken into account (see describeModel).
    var currentModel: ModelPreset? {

        for item in modelItems {

            guard let model = ModelPreset(rawValue: item.tag) else { continue }

            // The video format is not part of the model (see zoneAction)
            if matches(EmulatorProxy.options(forModel: model), ignoring: [.AMIGA_VIDEO_FORMAT]) { return model }
        }
        return nil
    }

    // Returns the monitor preset that fits the current configuration, if any
    var currentMonitor: MonitorPreset? {

        for item in monitorItems {
            if let monitor = MonitorPreset(rawValue: item.tag),
               matches(EmulatorProxy.options(forMonitor: monitor)) { return monitor }
        }
        return nil
    }

    // Returns the profile preset that fits the current configuration, if any
    var currentProfile: ProfilePreset? {

        for item in profileItems {
            if let profile = ProfilePreset(rawValue: item.tag),
               matches(EmulatorProxy.options(forProfile: profile)) { return profile }
        }
        return nil
    }

    var pal: Bool { emu?.get(.AMIGA_VIDEO_FORMAT) == VideoFormat.PAL.rawValue }

    // Returns the Roms a model shipped with, in order of preference
    func shippedRoms(_ model: ModelPreset) -> [UInt32] {

        EmulatorProxy.shippedRoms(forModel: model).map { $0.uint32Value }
    }

    //
    // Methods from SettingsViewController
    //

    override func refresh() {

        super.refresh()

        guard let emu = emu else { return }

        // The configuration can only be changed in power-off state
        presetPopup.isEnabled = emu.poweredOff
        zoneButton.isEnabled = emu.poweredOff

        // Check the presets that fit the current configuration
        let model = currentModel
        let monitor = currentMonitor
        let profile = currentProfile
        for item in modelMenu.items { item.state = item.tag == model?.rawValue ? .on : .off }
        for item in monitorMenu.items { item.state = item.tag == monitor?.rawValue ? .on : .off }
        for item in profileMenu.items { item.state = item.tag == profile?.rawValue ? .on : .off }

        // Video format
        zoneButton.image = NSImage(named: pal ? "flag-eu" : "flag-us")
        zoneButton.toolTip = pal ? "PAL" : "NTSC"

        // Describe the configuration
        modelHeader.stringValue = modelItems.first { $0.tag == model?.rawValue }?.title ?? "Custom Amiga"
        let description = describeModel(emu)
        modelText.attributedStringValue = bulletList(description.features, font: modelText.font,
                                                     warnings: description.warnings)
        monitorText.attributedStringValue = bulletList(describeMonitor(emu), font: monitorText.font)
        profileText.attributedStringValue = bulletList(describeProfile(emu), font: profileText.font)
    }

    //
    // Description
    //

    // Checks if a machine with a CD-ROM drive has a matching extended Rom.
    // Returns a description of the problem or nil if everything is fine.
    func extRomProblem(_ emu: EmulatorProxy) -> String? {

        let name: String, crcs: [UInt32], start: Int

        switch MotherboardModel(rawValue: emu.get(.MOBO_MODEL)) {

        case .CD32:
            name = "CD32 Extended Rom"
            crcs = [retro.vault.CRC32_CD32_EXT_ROM_40_060]
            start = 0xE0

        case .CDTV:
            name = "CDTV Extended Rom"
            crcs = [retro.vault.CRC32_CDTV_EXT_ROM_1_0,
                    retro.vault.CRC32_CDTV_EXT_ROM_2_3,
                    retro.vault.CRC32_CDTV_EXT_ROM_2_7]
            start = 0xF0

        default:
            return nil
        }

        if !crcs.contains(emu.mem.extTraits.crc) { return "No \(name) installed" }
        if emu.get(.MEM_EXT_START) != start { return "\(name) not mapped to $\(String(start, radix: 16).uppercased())0000" }
        return nil
    }

    // Returns the model features and the indices of the items to highlight as warnings
    func describeModel(_ emu: EmulatorProxy) -> (features: [String], warnings: IndexSet) {

        func value(_ opt: Option, _ id: Int = 0) -> Int { emu.get(opt, id: id) }

        var features: [String] = []
        var warnings = IndexSet()

        //
        // Model
        //

        let cpus = ["68000", "68010", "68EC020", "68020", "68EC030", "68030", "68EC040", "68LC040", "68040"]
        let cpu = cpus.indices.contains(value(.CPU_REVISION)) ? cpus[value(.CPU_REVISION)] : "680x0"
        let mhz = (pal ? 7.09379 : 7.15909) * Double(max(1, value(.CPU_OVERCLOCKING)))
        features.append("Motorola \(cpu) CPU at \(Int(mhz.rounded())) MHz")

        let rom = emu.mem.romTraits
        if rom.crc != 0 {
            features.append("\(String(cString: rom.title))")

            // Highlight a Rom that none of the models shipped with
            let original = modelItems.contains {
                guard let model = ModelPreset(rawValue: $0.tag) else { return false }
                return shippedRoms(model).contains(rom.crc)
            }
            if !original { warnings.insert(features.count - 1) }
        } else {
            features.append("No Kickstart Rom installed")
            warnings.insert(features.count - 1)
        }

        // Highlight a missing extended Rom. Without it, the machine ignores all discs.
        if let problem = extRomProblem(emu) {
            features.append(problem)
            warnings.insert(features.count - 1)
        }

        let agnus = AgnusRevision(rawValue: value(.AGNUS_REVISION))
        let denise = DeniseRevision(rawValue: value(.DENISE_REVISION))
        switch (agnus, denise) {
        case (.AGA, _), (_, .AGA):
            features.append("AGA Chip Set")
        case (.ECS_1MB, .ECS), (.ECS_2MB, .ECS):
            features.append("ECS Agnus with ECS Denise")
        case (.ECS_1MB, _), (.ECS_2MB, _):
            features.append("ECS Agnus with OCS Denise")
        default:
            features.append("OCS Agnus with OCS Denise")
        }

        features.append("\(memory(value(.MEM_CHIP_RAM))) Chip RAM")
        if value(.MEM_SLOW_RAM) > 0 { features.append("\(memory(value(.MEM_SLOW_RAM))) Slow RAM") }
        if value(.MEM_FAST_RAM) > 0 { features.append("\(memory(value(.MEM_FAST_RAM))) Fast RAM") }
        if value(.MEM_MOBO_RAM) > 0 { features.append("\(memory(value(.MEM_MOBO_RAM))) Motherboard RAM") }
        if value(.MEM_Z3_RAM) > 0 { features.append("\(memory(value(.MEM_Z3_RAM))) Zorro III RAM") }

        if emu.cd0.info.isConnected { features.append("CD-ROM drive") }

        var drives: [String: Int] = [:]
        var order: [String] = []
        for n in 0...3 where value(.DRIVE_CONNECT, n) != 0 {
            let type: String
            switch FloppyDriveType(rawValue: emu.get(.DRIVE_TYPE, drive: n)) {
            case .HD_35: type = "3.5″ HD"
            case .DD_525: type = "5.25″"
            default: type = "3.5″"
            }
            if drives[type] == nil { order.append(type) }
            drives[type, default: 0] += 1
        }
        for type in order {
            let count = drives[type]!
            features.append("\(spelledOut(count)) \(type) floppy drive" + (count == 1 ? "" : "s"))
        }
        let hds = (0...3).filter { value(.HDC_CONNECT, $0) != 0 }.count
        if hds > 0 { features.append("\(spelledOut(hds)) hard drive" + (hds == 1 ? "" : "s")) }

        features.append(pal ? "PAL video (50 Hz)" : "NTSC video (60 Hz)")
        if value(.MON_FLICKER_FIXER) != 0 { features.append("Flicker fixer") }

        return (features, warnings)
    }

    // Returns the monitor settings
    func describeMonitor(_ emu: EmulatorProxy) -> [String] {

        func value(_ opt: Option) -> Int { emu.get(opt, id: 0) }

        var features: [String] = []

        var effects: [String] = []
        if value(.MON_SCANLINES) != 0 { effects.append("scanlines") }
        if value(.MON_DOTMASK) != 0 { effects.append("dot mask") }
        if value(.MON_BLOOM) != 0 { effects.append("bloom") }
        features.append(effects.isEmpty ? "Flat-panel picture" : "CRT look with " + list(effects))

        switch Palette(rawValue: Int32(value(.MON_PALETTE))) {
        case .RGB: features.append("RGB colors")
        case .BLACK_WHITE: features.append("Black-and-white picture")
        case .PAPER_WHITE: features.append("Paper-white picture")
        case .GREEN: features.append("Green monochrome picture")
        case .AMBER: features.append("Amber monochrome picture")
        case .SEPIA: features.append("Sepia picture")
        default: features.append("Composite colors")
        }

        switch value(.MON_UPSCALER) {
        case 1: features.append("EPX upscaler (2×)")
        case 2: features.append("xBR upscaler (4×)")
        default:
            let soft = value(.MON_BLUR) != 0 && value(.MON_BLUR_RADIUS) > 0
            features.append(soft ? "Soft pixels" : "Sharp pixels")
        }

        return features
    }

    // Returns the profile settings
    func describeProfile(_ emu: EmulatorProxy) -> [String] {

        func value(_ opt: Option) -> Int { emu.get(opt, id: 0) }

        var features: [String] = []

        // Speed
        var warp: [String] = []
        if value(.AMIGA_WARP_BOOT) > 0 { warp.append("\(value(.AMIGA_WARP_BOOT))-second warp boot") }
        switch Warp(rawValue: value(.AMIGA_WARP_MODE)) {
        case .AUTO: warp.append("warp during disk access")
        case .ALWAYS: warp.append("permanent warp")
        default: break
        }
        let warpText = warp.isEmpty ? "No warp mode" : list(warp)
        features.append(warpText.prefix(1).uppercased() + warpText.dropFirst())

        // Responsiveness
        var timing: [String] = []
        if value(.AMIGA_RUN_AHEAD) > 0 { timing.append("\(value(.AMIGA_RUN_AHEAD))-frame run-ahead") }
        if value(.AMIGA_VSYNC) != 0 { timing.append("VSYNC") }
        features.append(timing.isEmpty ? "No run-ahead" : list(timing))

        // Accuracy
        var accuracy: [String] = []
        accuracy.append(value(.BLITTER_ACCURACY) >= 2 ? "Accurate blitter" : "Fast blitter")
        switch value(.DC_SPEED) {
        case -1: accuracy.append("turbo floppy drives")
        case 1: accuracy.append(value(.DRIVE_MECHANICS) != 0 ? "authentic drive mechanics" : "original floppy speed")
        case let speed: accuracy.append("\(speed)× floppy speed")
        }
        features.append(accuracy.joined(separator: ", "))

        return features
    }

    // Formats a list of items as a bullet list with a hanging indent. Items
    // whose indices are listed in 'warnings' are printed in the warning color.
    func bulletList(_ items: [String], font: NSFont?, warnings: IndexSet = []) -> NSAttributedString {

        let font = font ?? NSFont.systemFont(ofSize: NSFont.systemFontSize)
        let indent = CGFloat(16)

        let style = NSMutableParagraphStyle()
        style.tabStops = [NSTextTab(textAlignment: .left, location: indent)]
        style.defaultTabInterval = indent
        style.headIndent = indent
        style.paragraphSpacing = 4

        let color = modelText.textColor ?? NSColor.labelColor
        let result = NSMutableAttributedString()

        for (i, item) in items.enumerated() {

            let line = "•\t" + item + (i < items.count - 1 ? "\n" : "")
            result.append(NSAttributedString(
                string: line,
                attributes: [.font: font,
                             .foregroundColor: warnings.contains(i) ? NSColor.systemOrange : color,
                             .paragraphStyle: style]))
        }
        return result
    }

    func spelledOut(_ number: Int) -> String {

        let formatter = NumberFormatter()
        formatter.locale = Locale(identifier: "en_US")
        formatter.numberStyle = .spellOut

        let words = formatter.string(from: NSNumber(value: number)) ?? "\(number)"
        return words.prefix(1).uppercased() + words.dropFirst()
    }

    func memory(_ kb: Int) -> String {

        return kb >= 1024 && kb % 1024 == 0 ? "\(kb / 1024) MB" : "\(kb) KB"
    }

    func list(_ items: [String]) -> String {

        switch items.count {
        case 0: return ""
        case 1: return items[0]
        default: return items.dropLast().joined(separator: ", ") + " and " + items.last!
        }
    }

    //
    // Action methods
    //

    @IBAction func zoneAction(_ sender: NSButton!) {

        guard let emu = emu, emu.poweredOff else { return }

        emu.setAsync(.AMIGA_VIDEO_FORMAT, value: (pal ? VideoFormat.NTSC : VideoFormat.PAL).rawValue)
    }

    @objc func modelAction(_ sender: NSMenuItem!) {

        if let model = ModelPreset(rawValue: sender.tag) { apply(model: model, pal: pal) }
    }

    @objc func monitorAction(_ sender: NSMenuItem!) {

        guard let emu = emu, emu.poweredOff else { return }

        if let monitor = MonitorPreset(rawValue: sender.tag) { emu.setAsyncMonitor(monitor) }
    }

    @objc func profileAction(_ sender: NSMenuItem!) {

        guard let emu = emu, emu.poweredOff else { return }

        if let profile = ProfilePreset(rawValue: sender.tag) { emu.setAsyncProfile(profile) }
    }

    // Configures the emulator as the given model, keeping the video format
    func apply(model: ModelPreset, pal: Bool) {

        guard let emu = emu, emu.poweredOff else { return }

        // Configure the model. The core installs the Rom the model shipped
        // with, or removes the installed Rom if none is available.
        emu.setModel(model)

        // Install Aros if the machine is left without a Rom
        if emu.mem.romTraits.crc == 0 { controller?.mm.installAros() }

        emu.setAsync(.AMIGA_VIDEO_FORMAT, value: (pal ? VideoFormat.PAL : VideoFormat.NTSC).rawValue)
    }

    override func preset(tag: Int) {

        guard let emu = emu, emu.poweredOff else { return }

        switch tag {

        case 0:

            // Standard settings
            apply(model: .A2000, pal: true)
            emu.setAsyncMonitor(.TFT)
            emu.setAsyncProfile(.DEFAULT)

        default:
            fatalError()
        }
    }

    override func save() {

        log(.lifetime)

        // Save all settings the presets can change
        try? config?.saveRomUserDefaults()
        config?.saveHardwareUserDefaults()
        config?.saveVideoUserDefaults()
        config?.savePerformanceUserDefaults()
        config?.saveCompatibilityUserDefaults()
        config?.savePeripheralsUserDefaults()
    }
}
