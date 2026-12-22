// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
extension MyController {
    
    var hourglassIcon: NSImage? {
        
        guard let emu = emu else { return nil }
        
        if Warp(rawValue: config.warpMode) == .AUTO {
            return Symbol.get(emu.warping ? .warpAutoOn : .warpAutoOff)
        } else {
            return Symbol.get(emu.warping ? .warpOn : .warpOff)
        }
    }
    
    func refreshStatusBar() {
        
        guard let emu = emu else { return }
        
        statusBarIsDirty = false
        
        let info = emu.info
        let running = info.running
        let tracking = info.tracking
        let warping = info.warping
        let boost = emu.get(.AMIGA_SPEED_BOOST)
        let width = renderer.parent.window?.frame.size.width ?? 0
        let amigaKeyLocked = emu.keyboard.isLocked(AmigaKeycode.leftAmiga) ||
                              emu.keyboard.isLocked(AmigaKeycode.rightAmiga)
        
        // Df0 - Df3
        for n in 0...3 where drv[n] != nil {
            
            let dfn = emu.df(n)!
            let info = dfn.info
            
            refreshStatusBar(drive: n, led: dfn.ledIcon)
            refreshStatusBar(drive: n, cylinder: info.head.cylinder)
            refreshStatusBar(drive: n, icon: dfn.templateIcon, toolTip: dfn.toolTip)
        }
        
        // Hd0 - Hd3
        for n in 4...7 where drv[n] != nil {
            
            let hdn = emu.hd(n - 4)!
            let info = hdn.info
            
            refreshStatusBar(drive: n, led: hdn.ledIcon(info: info))
            refreshStatusBar(drive: n, cylinder: info.head.cylinder)
            refreshStatusBar(drive: n, icon: hdn.templateIcon, toolTip: hdn.toolTip)
        }
        
        // Cd0
        if drv[8] != nil, let cd0 = emu.cd0 {

            let info = cd0.info

            refreshStatusBar(drive: 8, led: cd0.ledIcon(info: info))
            refreshStatusBar(drive: 8, track: info.track)
            refreshStatusBar(drive: 8, icon: cd0.templateIcon(info: info), toolTip: cd0.toolTip(info: info))
        }

        // Track icon
        trackIcon.toolTip = infoText
        trackIcon.contentTintColor = infoText == nil ? nil : NSColor.warning
        if let image = NSImage(systemSymbolName: "waveform.badge.magnifyingglass", accessibilityDescription: nil) {
            trackIcon.image = image
        }
        
        // Icons
        serverIcon.image = emu.remoteManager.icon
        serverIcon.toolTip = "Servers"
        warpIcon.image = hourglassIcon
        
        // Speed stepper
        speedStepper.integerValue = boost
        speedStepper.toolTip = "\(boost) %"
        
        // Visibility
        let items: [NSView: Bool] = [
            
            powerLED: true,
            
            ledSlot0: true,
            ledSlot1: width > 400,
            letSlot2: width > 500,
            ledSlot3: width > 600,
            iconSlot0: true,
            iconSlot1: width > 400,
            iconSlot2: width > 500,
            iconSlot3: width > 600,
            cylSlot0: true,
            cylSlot1: width > 400,
            cylSlot2: width > 500,
            cylSlot3: width > 600,
            
            haltIcon: jammed,
            trackIcon: tracking,
            serverIcon: true,
            muteIcon: warping || muted,
            amigaKeyIcon: amigaKeyLocked,
            
            warpIcon: running,
            activityType: running,
            activityInfo: running,
            activityBar: running,
            speedStepper: running
        ]
        
        for (item, visible) in items {
            item.isHidden = !visible || !statusBar
        }
    }
    
    fileprivate func refreshStatusBar(drive n: Int, led: NSImage?) {
        
        if let widget = drvLED[n] {
            
            widget.image = led
        }
    }
    
    func refreshStatusBar(drive n: Int, cylinder: Int) {
        
        if let widget = drvCyl[n] {
            
            widget.integerValue = cylinder
        }
    }
    
    func refreshStatusBar(drive n: Int, track: Int) {

        if let widget = drvCyl[n] {

            widget.stringValue = track > 0 ? "\(track)" : ""
        }
    }

    func refreshStatusBar(drive n: Int, icon: NSImage?, toolTip: String?) {
        
        if let widget = drvIcon[n] {
            
            widget.image = icon
            widget.toolTip = toolTip
        }
    }
    
    func refreshStatusBar(writing: Bool?) {
        
        for n in 0...3 where drv[n] != nil {
            
            if let dfn = emu?.df(n) {
                refreshStatusBar(drive: n, led: dfn.ledIcon)
            }
        }
    }
    
    func assignSlots() {
        
        guard let emu = emu else { return }
        
        // Wipe out the slot assignment table
        drv = Array(repeating: nil, count: 9)
        var nr = 0
        
        // Update slot assignment for Cd0
        if emu.cd0.info.isConnected { drv[8] = nr; nr += 1 }

        // Update slot assignments for Df0 - Df3
        if emu.df0.info.isConnected { drv[0] = nr; nr += 1 }
        if emu.df1.info.isConnected { drv[1] = nr; nr += 1 }
        if emu.df2.info.isConnected { drv[2] = nr; nr += 1 }
        if emu.df3.info.isConnected, nr < 4 { drv[3] = nr; nr += 1 }
        
        // Update slot assignments for Hd0 - Hd3
        if emu.hd0.info.isConnected, nr < 4 { drv[4] = nr; nr += 1 }
        if emu.hd1.info.isConnected, nr < 4 { drv[5] = nr; nr += 1 }
        if emu.hd2.info.isConnected, nr < 4 { drv[6] = nr; nr += 1 }
        if emu.hd3.info.isConnected, nr < 4 { drv[7] = nr; nr += 1 }
        
        // Update reference tables
        for device in 0...8 {
            
            if let nr = drv[device] {
                
                drvLED[device] = ledSlot[nr]
                drvCyl[device] = cylSlot[nr]
                drvIcon[device] = iconSlot[nr]
                
            } else {
                
                drvLED[device] = nil
                drvCyl[device] = nil
                drvIcon[device] = nil
            }
        }
        
        // Clean up unused slots
        for slot in nr ..< 4 {
            
            ledSlot[slot].image = nil
            cylSlot[slot].stringValue = ""
            iconSlot[slot].image = nil
        }
    }
    
    func showStatusBar(_ value: Bool) {
        
        if statusBar != value {
            
            if value {
                
                metal.adjustHeight(-26.0)
                window?.setContentBorderThickness(26.0, for: .minY)
                adjustWindowSize(dy: 26.0)
                
            } else {
                
                metal.adjustHeight(26.0)
                window?.setContentBorderThickness(0.0, for: .minY)
                adjustWindowSize(dy: -26.0)
            }
            
            statusBar = value
            refreshStatusBar()
        }
    }
    
    func updateSpeedometer() {
        
        func setColor(color: [NSColor]) {
            
            let min = activityBar.minValue
            let max = activityBar.maxValue
            let cur = (activityBar.doubleValue - min) / (max - min)
            
            let index =
            cur < 0.15 ? 0 :
            cur < 0.40 ? 1 :
            cur < 0.60 ? 2 :
            cur < 0.85 ? 3 : 4
            
            activityBar.fillColor = color[index]
        }
        
        guard let emu = emu else { return }
        
        let state = emu.cpu.info
        speedometer.updateWith(cycle: state.clock,
                               emuFrame: Int64(emu.agnus.info.frame),
                               gpuFrame: renderer.frames)
        
        // Set value
        switch activityType.selectedTag() {
            
        case 0:
            let mhz = speedometer.mhz
            activityBar.doubleValue = 10 * mhz
            activityInfo.stringValue = String(format: "%.2f MHz", mhz)
            setColor(color: [.systemRed, .systemYellow, .systemGreen, .systemYellow, .systemRed])
            
        case 1:
            let fps = speedometer.emuFps
            activityBar.doubleValue = fps
            activityInfo.stringValue = String(format: "%d Hz", Int(fps))
            setColor(color: [.systemRed, .systemYellow, .systemGreen, .systemYellow, .systemRed])
            
        case 2:
            let cpu = Int(emu.stats.cpuLoad * 100.0)
            activityBar.integerValue = cpu
            activityInfo.stringValue = String(format: "%d%% CPU", cpu)
            setColor(color: [.systemGreen, .systemGreen, .systemGreen, .systemYellow, .systemRed])
            
        case 3:
            let fps = speedometer.gpuFps
            activityBar.doubleValue = fps
            activityInfo.stringValue = String(format: "%d FPS", Int(fps))
            setColor(color: [.systemRed, .systemYellow, .systemGreen, .systemYellow, .systemRed])
            
        case 4:
            let fill = emu.audioPort.stats.fillLevel * 100.0
            activityBar.doubleValue = fill
            activityInfo.stringValue = String(format: "Fill level %d%%", Int(fill))
            setColor(color: [.systemRed, .systemYellow, .systemGreen, .systemYellow, .systemRed])
            
        default:
            activityBar.integerValue = 0
            activityInfo.stringValue = "???"
        }
    }
    
    //
    // Action methods
    //
    
    @IBAction
    func activityTypeAction(_ sender: NSPopUpButton!) {
        
        var min, max, warn, crit: Double
        
        switch sender.selectedTag() {
            
        case 0: min = 0; max = 140; warn = 77; crit = 105
        case 1: min = 0; max = 120; warn = 75; crit = 100
        case 2: min = 0; max = 100; warn = 50; crit = 75
        case 3: min = 0; max = 120; warn = 75; crit = 100
        case 4: min = 0; max = 100; warn = 85; crit = 95
            
        default:
            fatalError()
        }
        
        activityBar.minValue = min
        activityBar.maxValue = max
        activityBar.warningValue = warn
        activityBar.criticalValue = crit
        
        refreshStatusBar()
    }
    
    @IBAction
    func speedAction(_ sender: NSStepper!) {
        
        // Round the value to the next number dividable by 5
        var value = Int(round(sender.doubleValue / 5.0)) * 5
        
        // Make sure the value is in the valid range
        if value < 50 { value = 50 }
        if value > 200 { value = 200 }
        
        emu?.setAsync(.AMIGA_SPEED_BOOST, value: value)
    }
    
    @IBAction
    func speedResetAction(_ sender: Any!) {
        
        emu?.setAsync(.AMIGA_SPEED_BOOST, value: 100)
    }
    
    // Opens a menu above the server icon which lists all servers
    @IBAction
    func serverIconAction(_ sender: NSButton!) {

        guard let emu = emu else { return }
        let info = emu.remoteManager.info

        let servers: [(String, RemoteServerInfo)] = [
            ("Remote Shell", info.rshInfo),
            ("RPC Server", info.rpcInfo),
            ("Prometheus Server", info.promInfo),
            ("Serial Port Server", info.serInfo),
            ("MCP Server", info.mcpInfo)
        ]

        let style = NSMutableParagraphStyle()
        style.tabStops = [ NSTextTab(textAlignment: .right, location: 200) ]

        let menu = NSMenu()
        for (tag, server) in servers.enumerated() {

            let (name, state) = describe(server.1.state, name: server.0)
            let title = NSMutableAttributedString(string: "\(name)\t\(state.0)",
                                                  attributes: [ .font: NSFont.menuFont(ofSize: 0),
                                                                .paragraphStyle: style ])
            title.addAttribute(.foregroundColor, value: NSColor.secondaryLabelColor,
                               range: NSRange(location: title.length - state.0.utf16.count,
                                              length: state.0.utf16.count))

            let item = NSMenuItem(title: name, action: #selector(toggleServerAction(_:)), keyEquivalent: "")
            item.attributedTitle = title
            item.image = led(color: state.1)
            item.target = self
            item.tag = tag
            menu.addItem(item)
        }

        // Place the menu above the button, aligned with its right edge
        let y = sender.isFlipped ? -menu.size.height : sender.bounds.height + menu.size.height
        menu.popUp(positioning: nil,
                   at: NSPoint(x: sender.bounds.width - menu.size.width, y: y),
                   in: sender)
    }

    // Returns the name of a server together with the name and color of its state
    private func describe(_ state: SrvState, name: String) -> (String, (String, NSColor)) {

        switch state {
        case .WAITING:   return (name, ("Waiting", .systemGray))
        case .STARTING:  return (name, ("Starting", .systemYellow))
        case .LISTENING: return (name, ("Listening", .systemYellow))
        case .CONNECTED: return (name, ("Connected", .systemGreen))
        case .STOPPING:  return (name, ("Stopping", .systemRed))
        case .INVALID:   return (name, ("Halted", .systemRed))
        default:         return (name, ("Off", .systemGray))
        }
    }

    private func led(color: NSColor) -> NSImage {

        return NSImage(size: NSSize(width: 10, height: 10), flipped: false) { rect in

            color.setFill()
            NSBezierPath(ovalIn: rect.insetBy(dx: 0.5, dy: 0.5)).fill()
            return true
        }
    }

    // Switches a server on or off (the tag is the position in the menu)
    @objc func toggleServerAction(_ sender: NSMenuItem) {

        switch sender.tag {
        case 0: config.rshServerEnable.toggle()
        case 1: config.rpcServerEnable.toggle()
        case 2: config.promServerEnable.toggle()
        case 3: config.serServerEnable.toggle()
        case 4: config.mcpServerEnable.toggle()
        default: fatalError()
        }
    }

    @IBAction
    func infoAction(_ sender: Any!) {
        
        if let emu = emu, let info = infoText {
            
            // Get some auxiliary debug information from the emulator
            let attributes: [NSAttributedString.Key: Any] = [
                .font: NSFont.monospaced(ofSize: 11, weight: .semibold),
                .foregroundColor: NSColor.labelColor
            ]
            let text = NSAttributedString(string: emu.amiga.stateString!, attributes: attributes)
            let size = CGRect(x: 0, y: 0, width: text.size().width + 16, height: text.size().height)
            
            // Put the information into an accessory view
            let accessory = NSTextView(frame: size)
            accessory.textStorage?.setAttributedString(text)
            accessory.drawsBackground = false
            accessory.isEditable = false
            
            // Create an alert
            let alert = NSAlert()
            alert.messageText = info
            alert.informativeText = infoText2 ?? ""
            alert.alertStyle = .informational
            alert.icon = NSImage(systemSymbolName: "waveform.badge.magnifyingglass",
                                 accessibilityDescription: nil)
            alert.addButton(withTitle: "OK")
            alert.accessoryView = accessory
            
            alert.runModal()
        }
    }
}
