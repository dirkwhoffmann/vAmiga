// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class LogicAnalyzerInspector: Inspector {

    // Outlets
    @IBOutlet weak var busScrollView: NSScrollView!
    @IBOutlet weak var busLogicView: LogicView!
    @IBOutlet weak var busZoomSlider: NSSlider!
    @IBOutlet weak var busProbe0: NSComboButton!
    @IBOutlet weak var busProbe1: NSComboButton!
    @IBOutlet weak var busProbe2: NSComboButton!
    @IBOutlet weak var busProbe3: NSComboButton!

    @IBOutlet weak var laEnable: NSButton!
    @IBOutlet weak var laInfo: NSTextField!
    @IBOutlet weak var laBeamTrap: NSButton!
    @IBOutlet weak var laLine: NSTextField!
    @IBOutlet weak var laCycle: NSTextField!
    @IBOutlet weak var busSymbolic: NSButton!

    override var displayedPanel: Panel { return .logicAnalyzer }

    override func refreshPanel(count: Int, full: Bool) {

        refreshAnalyzer(count: count, full: full)
    }

    override func processMessage(_ msg: Message) {

        super.processMessage(msg)
        if msg.type == .PAUSE { scrollToLatest() }
    }
         
    var zoom: Double {
        get { busZoomSlider.doubleValue }
        set {
            busZoomSlider.doubleValue = newValue

            // The slider clamps the value to its range
            let w = busScrollView.frame.size.width * CGFloat(busZoomSlider.doubleValue)
            let h = busScrollView.frame.size.height
            busLogicView.setFrameSize(NSSize(width: w, height: h))
        }
    }
    
    static let presets: [(String?, (Probe, Int?))] = [
        
        ("None",     (.NONE,   nil)),
        (nil, (.NONE, 0)),
        ("DMACONR",  (.MEMORY, 0xDFF002)),
        ("VPOSR",    (.MEMORY, 0xDFF004)),
        ("VHPOSR",   (.MEMORY, 0xDFF006)),
        ("DSKDATR",  (.MEMORY, 0xDFF008)),
        ("JOY0DAT",  (.MEMORY, 0xDFF00A)),
        ("JOY1DAT",  (.MEMORY, 0xDFF00C)),
        ("CLXDAT",   (.MEMORY, 0xDFF00E)),
        ("ADKCONR",  (.MEMORY, 0xDFF010)),
        ("POT0DAT",  (.MEMORY, 0xDFF012)),
        ("POT1DAT",  (.MEMORY, 0xDFF014)),
        ("POTGOR",   (.MEMORY, 0xDFF016)),
        ("SERDATR",  (.MEMORY, 0xDFF018)),
        ("DSKBYTR",  (.MEMORY, 0xDFF01A)),
        ("INTENAR",  (.MEMORY, 0xDFF01C)),
        ("INTREQR",  (.MEMORY, 0xDFF01E)),
        ("DENISEID", (.MEMORY, 0xDFF07C)),
        (nil, (.NONE, 0)),
        ("IPL",      (.IPL,    nil)),
        (nil, (.NONE, 0))
    ]
         
    func initProbeSelector(_ channel: Int, _ popup: NSComboButton) {

        let menu = NSMenu()
        
        // Add presets
        for (index, (name, _)) in LogicAnalyzerInspector.presets.enumerated() {

            if let name = name {
                let item = NSMenuItem(title: name, action: #selector(busProbeAction(_ :)), keyEquivalent: "")
                item.tag = 128 * channel + index
                menu.addItem(item)
            } else {
                menu.addItem(NSMenuItem.separator())
            }
        }

        // Create a custom view with an embedded text field
        let view = NSView(frame: NSRect(x: 0, y: 0, width: 128+12+12, height: 24+4+4))
        let text = NSTextField(frame: NSRect(x: 12, y: 4, width: 128, height: 24))
        text.placeholderString = "Enter address"
        text.refusesFirstResponder = true
        text.action = #selector(busAddrAction(_ :))
        text.target = self
        text.tag = channel
        view.addSubview(text)

        // Add the address field
        let menuItem = NSMenuItem()
        menuItem.view = view
        menu.addItem(menuItem)
        
        popup.menu = menu
    }

    func refreshProbeSelector(_ popup: NSComboButton) {
    
        let probe: Probe? =
        popup.tag == 0 ? Probe(rawValue: emu.get(.LA_PROBE0)) :
        popup.tag == 1 ? Probe(rawValue: emu.get(.LA_PROBE1)) :
        popup.tag == 2 ? Probe(rawValue: emu.get(.LA_PROBE2)) :
        popup.tag == 3 ? Probe(rawValue: emu.get(.LA_PROBE3)) : nil

        let addr: Int? =
        popup.tag == 0 ? emu.get(.LA_ADDR0) :
        popup.tag == 1 ? emu.get(.LA_ADDR1) :
        popup.tag == 2 ? emu.get(.LA_ADDR2) :
        popup.tag == 3 ? emu.get(.LA_ADDR3) : nil
        
        switch probe {
        case .NONE:     popup.title = "Connect..."
        case .MEMORY:   popup.title = String(format: "%06X", addr ?? 0)
        case .IPL:      popup.title = "IPL"
        default:        popup.title = "???"
        }
    }
        
    func refreshComboBox(_ box: NSComboBox) {

        let probe: Probe? =
        box.tag == 0 ? Probe(rawValue: emu.get(.LA_PROBE0)) :
        box.tag == 1 ? Probe(rawValue: emu.get(.LA_PROBE1)) :
        box.tag == 2 ? Probe(rawValue: emu.get(.LA_PROBE2)) :
        box.tag == 3 ? Probe(rawValue: emu.get(.LA_PROBE3)) : nil

        let addr: Int? =
        box.tag == 0 ? emu.get(.LA_ADDR0) :
        box.tag == 1 ? emu.get(.LA_ADDR1) :
        box.tag == 2 ? emu.get(.LA_ADDR2) :
        box.tag == 3 ? emu.get(.LA_ADDR3) : nil

        switch probe {
        case .MEMORY:   box.stringValue = String(format: "%06X", addr!)
        case .IPL:      box.stringValue = "IPL"
        default:        box.stringValue = ""
        }
    }
    
    func refreshAnalyzer(count: Int = 0, full: Bool = false) {

        busLogicView.cacheData()
        
        if full {

            laInfo.font = NSFont.monospacedSystemFont(ofSize: 12, weight: .regular)

            if busProbe0.menu.items.isEmpty {

                initProbeSelector(0, busProbe0)
                initProbeSelector(1, busProbe1)
                initProbeSelector(2, busProbe2)
                initProbeSelector(3, busProbe3)
            }

            refreshProbeSelector(busProbe0)
            refreshProbeSelector(busProbe1)
            refreshProbeSelector(busProbe2)
            refreshProbeSelector(busProbe3)
        }
        
        laEnable.state = emu.get(.LA_CONNECT) != 0 ? .on : .off
        if count % 2 == 0 { busLogicView.update() }
        if full { refreshBeamtrap() }
        updateInfo()
    }

    // Shows the first beam trap in the "Break at" fields
    func refreshBeamtrap() {

        let traps = emu.beamtraps!
        let enabled = traps.isEnabled(0)

        laBeamTrap.state = enabled ? .on : .off
        laLine.isEnabled = enabled
        laCycle.isEnabled = enabled

        // Keep the default values until a trap exists, and don't disturb typing
        if traps.isSet(0) {

            let addr = traps.addr(0)
            if laLine.currentEditor() == nil { laLine.integerValue = addr >> 16 }
            if laCycle.currentEditor() == nil { laCycle.integerValue = addr & 0xFFFF }
        }
    }

    // The position entered in the "Break at" fields, if the beam can reach it
    private var beamtrapAddr: Int? {

        let line = laLine.integerValue
        let cycle = laCycle.integerValue

        guard line >= 0, line < VAMIGA.VPOS.CNT,
              cycle >= 0, cycle < VAMIGA.HPOS.CNT else { return nil }

        return line << 16 | cycle
    }

    // Shows the sample below the mouse pointer in the bottom row
    func updateInfo() {

        let text = busLogicView.hoverText()
        if laInfo.stringValue != text { laInfo.stringValue = text }
    }
    
    func scrollToLatest() {
        
        // The most recent sample is always displayed in the rightmost segment
        let newx = max(busLogicView.bounds.width - busScrollView.bounds.width, 0)
        NSAnimationContext.runAnimationGroup({ context in
            context.duration = 0.5
            busScrollView.contentView.animator().setBoundsOrigin(NSPoint(x: newx, y: 0))
        }, completionHandler: nil)
    }
    
    //
    // Action methods
    //

    @IBAction func laEnableAction(_ sender: NSButton!) {

        emu?.setAsync(.LA_CONNECT, enable: sender.state == .on);
        fullRefresh()
    }

    // The emulator reports changes back with a GUARD_UPDATED message
    @IBAction func beamtrapAction(_ sender: NSButton!) {

        let traps = emu.beamtraps!

        if sender.state == .off {
            traps.disable(0)
        } else if traps.isSet(0) {
            traps.enable(0)
        } else if let addr = beamtrapAddr {
            traps.setAt(addr)
        } else {
            NSSound.beep()
            refreshBeamtrap()
        }
    }

    @IBAction func beamtrapPosAction(_ sender: NSTextField!) {

        if let addr = beamtrapAddr {

            if addr != emu.beamtraps.addr(0) { emu.beamtraps.replace(0, addr: addr) }

        } else {

            // Reject the position and show the old one again
            NSSound.beep()
            sender.abortEditing()
            refreshBeamtrap()
        }
    }

    @IBAction func symAction(_ sender: NSButton!) {

        busLogicView.formatter.symbolic = sender.state == .on
        fullRefresh()
    }

    @IBAction func hexAction(_ sender: NSButton!) {

        busLogicView.formatter.hex = sender.state == .on
        fullRefresh()
    }
 
    @IBAction func zoomInAction(_ sender: NSButton!) {

        zoom += 1
    }

    @IBAction func zoomOutAction(_ sender: NSButton!) {

        zoom -= 1
    }

    @IBAction func zoomSliderAction(_ sender: NSSlider!) {

        zoom = sender.doubleValue
    }
    
    @IBAction func comboButtonAction(_ sender: NSComboButton!) {
        
    }
    
    @IBAction func busProbeAction(_ sender: NSMenuItem!) {
        
        let channel = sender.tag / 128
        let index = sender.tag % 128
        
        let probe = LogicAnalyzerInspector.presets[index].1.0.rawValue
        let addr = LogicAnalyzerInspector.presets[index].1.1
                
        switch channel {
        case 0:  emu?.setAsync(.LA_PROBE0, value: probe);
        case 1:  emu?.setAsync(.LA_PROBE1, value: probe);
        case 2:  emu?.setAsync(.LA_PROBE2, value: probe);
        case 3:  emu?.setAsync(.LA_PROBE3, value: probe);
        default: break
        }
        
        if let addr = addr {
            
            switch channel {
            case 0:  emu?.setAsync(.LA_ADDR0, value: addr)
            case 1:  emu?.setAsync(.LA_ADDR1, value: addr)
            case 2:  emu?.setAsync(.LA_ADDR2, value: addr)
            case 3:  emu?.setAsync(.LA_ADDR3, value: addr)
            default: break
            }
        }
    }
    
    @IBAction func busAddrAction(_ sender: NSTextField!) {
        
        print("value = \(sender.stringValue) tag = \(sender.tag) ")
        
        if let addr = Int(sender.stringValue, radix: 16) {
                    
            let probe = Probe.MEMORY.rawValue
            
            switch sender.tag {
            case 0:  emu?.setAsync(.LA_PROBE0, value: probe); emu?.setAsync(.LA_ADDR0, value: addr)
            case 1:  emu?.setAsync(.LA_PROBE1, value: probe); emu?.setAsync(.LA_ADDR1, value: addr)
            case 2:  emu?.setAsync(.LA_PROBE2, value: probe); emu?.setAsync(.LA_ADDR2, value: addr)
            case 3:  emu?.setAsync(.LA_PROBE3, value: probe); emu?.setAsync(.LA_ADDR3, value: addr)
            default: break
            }
            
        } else {
            
            NSSound.beep()
        }
    }
}
