// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

// Base class of all inspector windows. Each panel is implemented by a subclass
// that is backed by its own XIB file.
@MainActor
class Inspector: DialogController {

    // The available inspector panels
    enum Panel: Int, CaseIterable {

        // The raw values are the tags of the menu items
        case cpu, memory, xray, cia, agnus, copper, blitter, denise, paula, ports, events, logicAnalyzer

        var title: String {
            switch self {
            case .cpu:      return "CPU"
            case .memory:   return "Memory"
            case .xray:     return "XRay"
            case .cia:      return "CIA"
            case .agnus:    return "Agnus"
            case .copper:   return "Copper"
            case .blitter:  return "Blitter"
            case .denise:   return "Denise"
            case .paula:    return "Paula"
            case .ports:    return "Ports"
            case .events:   return "Events"
            case .logicAnalyzer: return "Logic Analyzer"
            }
        }

        // Creates an inspector window showing this panel
        @MainActor func makeInspector(with controller: MyController) -> Inspector? {

            switch self {
            case .cpu:      return CPUInspector(with: controller, nibName: "CPUInspector")
            case .memory:   return MemoryInspector(with: controller, nibName: "MemoryInspector")
            case .xray:     return XRayInspector(with: controller, nibName: "XRayInspector")
            case .cia:      return CIAInspector(with: controller, nibName: "CIAInspector")
            case .agnus:    return AgnusInspector(with: controller, nibName: "AgnusInspector")
            case .copper:   return CopperInspector(with: controller, nibName: "CopperInspector")
            case .blitter:  return BlitterInspector(with: controller, nibName: "BlitterInspector")
            case .denise:   return DeniseInspector(with: controller, nibName: "DeniseInspector")
            case .paula:    return PaulaInspector(with: controller, nibName: "PaulaInspector")
            case .ports:    return PortsInspector(with: controller, nibName: "PortsInspector")
            case .events:   return EventInspector(with: controller, nibName: "EventInspector")
            case .logicAnalyzer: return LogicAnalyzerInspector(with: controller, nibName: "LogicAnalyzerInspector")
            }
        }
    }

    let fmt4  = MyFormatter(radix: 16, min: 0, max: 0xF)
    let fmt8  = MyFormatter(radix: 16, min: 0, max: 0xFF)
    let fmt9  = MyFormatter(radix: 16, min: 0, max: 0x1FF)
    let fmt16 = MyFormatter(radix: 16, min: 0, max: 0xFFFF)
    let fmt24 = MyFormatter(radix: 16, min: 0, max: 0xFFFFFF)
    let fmt32 = MyFormatter(radix: 16, min: 0, max: 0xFFFFFFFF)
    let fmt8b = MyFormatter(radix: 2, min: 0, max: 0xFF)
    let fmt16b = MyFormatter(radix: 2, min: 0, max: 0xFFFF)
    
    var format = 0 {
        didSet {
            switch format {
            case 0: hex = true; padding = false
            case 1: hex = true; padding = true
            case 2: hex = false; padding = false
            case 3: hex = false; padding = true
            default:
                fatalError()
            }
        }
    }
    var hex = true {
        didSet {
            fmt4.radix = hex ? 16 : 10
            fmt8.radix = hex ? 16 : 10
            fmt9.radix = hex ? 16 : 10
            fmt16.radix = hex ? 16 : 10
            fmt24.radix = hex ? 16 : 10
            fmt32.radix = hex ? 16 : 10
            emu.setAsync(.CPU_DASM_NUMBERS,
                    value: (hex ? DasmNumbers.HEX : DasmNumbers.DEC).rawValue)
            fullRefresh()
        }
    }
    var padding = false {
        didSet {
            fmt4.padding = padding
            fmt9.padding = padding
            fmt8.padding = padding
            fmt16.padding = padding
            fmt24.padding = padding
            fmt32.padding = padding
            fullRefresh()
        }
    }
    
    // Indicates that the configuration has changed (the refresh is coalesced)
    var configIsDirty = false

    // Cached Agnus state (shown in the toolbar)
    var agnusInfo: AgnusInfo!

    var isRunning = true

    // The panel shown in this window (overridden by each subclass)
    var displayedPanel: Panel { fatalError("Subclass must override displayedPanel") }

    var toolbar: InspectorToolbar? { return window?.toolbar as? InspectorToolbar }
    
    // Used to determine the items to be refreshed
    private var refreshCnt = 0

    deinit {
        loginfo(.lifetime)
    }
    
    override func dialogWillShow() {
        
        super.dialogWillShow()
        
        window?.title = displayedPanel.title
   
        // Enter debug mode
        emu.trackOnAsync()
        amiga.autoInspectionMask = Int.max
        
        // Create the toolbar (a visible title would push all items to the right)
        if window?.toolbar == nil {

            window?.toolbar = InspectorToolbar(inspector: self)
            window?.toolbarStyle = .unifiedCompact
            window?.titleVisibility = .hidden
        }

        // Adjust window height to match what we see in interface builder
        if let window = self.window {
            
            let contentHeight: CGFloat = 440
            let toolbarHeight = window.frame.height - window.contentView!.frame.height
            let totalHeight = contentHeight + toolbarHeight
            
            var frame = window.frame
            frame.size.height = totalHeight
            window.setFrame(frame, display: true)
        }
    }
    
    override func dialogDidShow() {
        
        super.dialogDidShow()
        refresh(full: true)
    }
    
    func assignFormatter(_ formatter: Formatter, _ control: NSControl) {
        
        control.abortEditing()
        control.formatter = formatter
        control.alignment = .right
        control.needsDisplay = true
    }
    
    func fullRefresh() {

        refresh(full: true)
    }
    
    func continuousRefresh() {
        
        if configIsDirty {
            configIsDirty = false
            fullRefresh()
        }
        if isRunning { refresh(count: refreshCnt) }
        isRunning = emu.running
        refreshCnt += 1
    }
   
    func refresh(count: Int = 0, full: Bool = false) {
        
        if window?.isVisible == false { return }

        cacheAgnus()
        refreshPanel(count: count, full: full)
        toolbar?.updateToolbar(full: full)
    }

    // Refreshes the panel contents (overridden by each subclass)
    func refreshPanel(count: Int, full: Bool) { }

    func cacheAgnus() {

        agnusInfo = emu.paused ? emu.agnus.info : emu.agnus.cachedInfo
    }
    
    func processMessage(_ msg: Message) {

        switch msg.type {
                        
        case .CONFIG:
            
            // Several messages may arrive in a row, so refresh later (see continuousRefresh)
            configIsDirty = true
            
        case .POWER, .RUN, .PAUSE, .STEP, .RESET, .GUARD_UPDATED:
            
            fullRefresh()

        case .COPPERBP_REACHED, .COPPERWP_REACHED, .BEAMTRAP_REACHED,
                .EOF_REACHED, .EOL_REACHED, .MEM_LAYOUT, .RSH_UPDATE:
            
            fullRefresh()
            
        default:
            break
        }
    }

    @IBAction
    func refreshAction(_ sender: Any!) {
        
        fullRefresh()
    }
    
    @IBAction
    func stopAndGoAction(_ sender: NSButton!) {

        if let emu = emu {
            if emu.running { emu.pauseAsync() } else { try? emu.runAsync() }
        }
    }

    @IBAction
    func stepIntoAction(_ sender: NSButton!) {

        emu.stepInto()
    }
    
    @IBAction
    func stepOverAction(_ sender: NSButton!) {

        emu.stepOver()
    }
    
    @IBAction
    func finishLineAction(_ sender: NSButton!) {

        emu.finishLine()
    }
    
    @IBAction
    func finishFrameAction(_ sender: NSButton!) {

        emu.finishFrame()
    }
}

@MainActor
extension Inspector {
    
    override func windowWillClose(_ notification: Notification) {

        super.windowWillClose(notification)

        // Unregister the inspector
        if let index = parent.inspectors.firstIndex(where: { $0 === self }) {
            
            parent.inspectors.remove(at: index)
        }

        // Leave debug mode if no more inspectors are open
        if parent.inspectors.isEmpty {
            
            // print("Leaving debug mode")
            emu?.trackOffAsync()
            amiga.autoInspectionMask = 0
        }
    }
}

@MainActor
extension Inspector: NSTabViewDelegate {

    func tabView(_ tabView: NSTabView, didSelect tabViewItem: NSTabViewItem?) {
        
        fullRefresh()
    }
}
