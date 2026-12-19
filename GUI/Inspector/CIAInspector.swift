// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class CIAInspector: Inspector {

    // Outlets
    @IBOutlet weak var ciaSelector: NSSegmentedControl!
    
    @IBOutlet weak var ciaPRA: NSTextField!
    @IBOutlet weak var ciaPRAbinary: NSTextField!
    @IBOutlet weak var ciaDDRA: NSTextField!
    @IBOutlet weak var ciaDDRAbinary: NSTextField!
    @IBOutlet weak var ciaPA7: NSButton!
    @IBOutlet weak var ciaPA6: NSButton!
    @IBOutlet weak var ciaPA5: NSButton!
    @IBOutlet weak var ciaPA4: NSButton!
    @IBOutlet weak var ciaPA3: NSButton!
    @IBOutlet weak var ciaPA2: NSButton!
    @IBOutlet weak var ciaPA1: NSButton!
    @IBOutlet weak var ciaPA0: NSButton!

    @IBOutlet weak var ciaPRB: NSTextField!
    @IBOutlet weak var ciaPRBbinary: NSTextField!
    @IBOutlet weak var ciaDDRB: NSTextField!
    @IBOutlet weak var ciaDDRBbinary: NSTextField!
    @IBOutlet weak var ciaPB7: NSButton!
    @IBOutlet weak var ciaPB6: NSButton!
    @IBOutlet weak var ciaPB5: NSButton!
    @IBOutlet weak var ciaPB4: NSButton!
    @IBOutlet weak var ciaPB3: NSButton!
    @IBOutlet weak var ciaPB2: NSButton!
    @IBOutlet weak var ciaPB1: NSButton!
    @IBOutlet weak var ciaPB0: NSButton!
    
    @IBOutlet weak var ciaTA: NSTextField!
    @IBOutlet weak var ciaTAlatch: NSTextField!
    @IBOutlet weak var ciaTArunning: NSButton!
    @IBOutlet weak var ciaTAtoggle: NSButton!
    @IBOutlet weak var ciaTApbout: NSButton!
    @IBOutlet weak var ciaTAoneShot: NSButton!
    
    @IBOutlet weak var ciaTB: NSTextField!
    @IBOutlet weak var ciaTBlatch: NSTextField!
    @IBOutlet weak var ciaTBrunning: NSButton!
    @IBOutlet weak var ciaTBtoggle: NSButton!
    @IBOutlet weak var ciaTBpbout: NSButton!
    @IBOutlet weak var ciaTBoneShot: NSButton!
    
    @IBOutlet weak var ciaICR: NSTextField!
    @IBOutlet weak var ciaICRbinary: NSTextField!
    @IBOutlet weak var ciaIMR: NSTextField!
    @IBOutlet weak var ciaIMRbinary: NSTextField!
    @IBOutlet weak var ciaIntLineLow: NSButton!

    @IBOutlet weak var ciaCntHi: NSTextField!
    @IBOutlet weak var ciaCntMid: NSTextField!
    @IBOutlet weak var ciaCntLo: NSTextField!
    @IBOutlet weak var ciaCntIntEnable: NSButton!
    @IBOutlet weak var ciaAlarmHi: NSTextField!
    @IBOutlet weak var ciaAlarmMid: NSTextField!
    @IBOutlet weak var ciaAlarmLo: NSTextField!

    @IBOutlet weak var ciaSDR: NSTextField!
    @IBOutlet weak var ciaSSR: NSTextField!

    // Cached state
    var ciaInfo: CIAInfo!
    var ciaStats: CIAStats!

    override var displayedPanel: Panel { return .cia }

    override func refreshPanel(count: Int, full: Bool) {

        refreshCIA(count: count, full: full)
    }
    
    private var selectedCia: Int { return ciaSelector.indexOfSelectedItem }
    private var ciaA: Bool { return selectedCia == 0 }
    
    private func cacheCIA() {

        let cia = ciaA ? emu.ciaA! : emu.ciaB!

        ciaInfo = emu.paused ? cia.info : cia.cachedInfo
        ciaStats = cia.stats
    }

    func refreshCIA(count: Int = 0, full: Bool = false) {

        cacheCIA()

        if full {
            
            ciaPA7.title = "PA7: " + (ciaA ? "GAME1" : "/DTR")
            ciaPA6.title = "PA6: " + (ciaA ? "GAME0" : "/RTS")
            ciaPA5.title = "PA5: " + (ciaA ? "/RDY"  : "/CD")
            ciaPA4.title = "PA4: " + (ciaA ? "/TK0"  : "/CTS")
            ciaPA3.title = "PA3: " + (ciaA ? "/WPRO" : "/DSR")
            ciaPA2.title = "PA2: " + (ciaA ? "/CHNG" : "SEL")
            ciaPA1.title = "PA1: " + (ciaA ? "LED"   : "POUT")
            ciaPA0.title = "PA0: " + (ciaA ? "OVL"   : "BUSY")

            ciaPB7.title = "PB7: " + (ciaA ? "DATA7" : "/MTR")
            ciaPB6.title = "PB6: " + (ciaA ? "DATA6" : "/SEL3")
            ciaPB5.title = "PB5: " + (ciaA ? "DATA5" : "/SEL2")
            ciaPB4.title = "PB4: " + (ciaA ? "DATA4" : "/SEL1")
            ciaPB3.title = "PB3: " + (ciaA ? "DATA3" : "/SEL0")
            ciaPB2.title = "PB2: " + (ciaA ? "DATA2" : "/SIDE")
            ciaPB1.title = "PB1: " + (ciaA ? "DATA1" : "DIR")
            ciaPB0.title = "PB0: " + (ciaA ? "DATA0" : "/STEP")

            let elements = [ ciaPRAbinary: fmt8b,
                            ciaDDRAbinary: fmt8b,
                             ciaPRBbinary: fmt8b,
                            ciaDDRBbinary: fmt8b,
                             ciaICRbinary: fmt8b,
                             ciaIMRbinary: fmt8b,
                                   ciaPRA: fmt8,
                                  ciaDDRA: fmt8,
                                   ciaPRB: fmt8,
                                  ciaDDRB: fmt8,
                                 ciaCntHi: fmt8,
                                ciaCntMid: fmt8,
                                 ciaCntLo: fmt8,
                               ciaAlarmHi: fmt8,
                              ciaAlarmMid: fmt8,
                               ciaAlarmLo: fmt8,
                                   ciaIMR: fmt8,
                                   ciaICR: fmt8,
                                   ciaSDR: fmt8,
                                   ciaSSR: fmt8b,
                                    ciaTA: fmt16,
                               ciaTAlatch: fmt16,
                                    ciaTB: fmt16,
                               ciaTBlatch: fmt16 ]

            for (c, f) in elements { assignFormatter(f, c!) }
        }

        ciaTA.intValue = Int32(ciaInfo.timerA.count)
        ciaTAlatch.intValue = Int32(ciaInfo.timerA.latch)
        ciaTArunning.state = ciaInfo.timerA.running ? .on : .off
        ciaTAtoggle.state = ciaInfo.timerA.toggle ? .on : .off
        ciaTApbout.state = ciaInfo.timerA.pbout ? .on : .off
        ciaTAoneShot.state = ciaInfo.timerA.oneShot ? .on : .off

        ciaTB.intValue = Int32(ciaInfo.timerB.count)
        ciaTBlatch.intValue = Int32(ciaInfo.timerB.latch)
        ciaTBrunning.state = ciaInfo.timerB.running ? .on : .off
        ciaTBtoggle.state = ciaInfo.timerB.toggle ? .on : .off
        ciaTBpbout.state = ciaInfo.timerB.pbout ? .on : .off
        ciaTBoneShot.state = ciaInfo.timerB.oneShot ? .on : .off

        ciaPRA.intValue = Int32(ciaInfo.portA.reg)
        ciaPRAbinary.intValue = Int32(ciaInfo.portA.reg)
        ciaDDRA.intValue = Int32(ciaInfo.portA.dir)
        ciaDDRAbinary.intValue = Int32(ciaInfo.portA.dir)

        var bits = ciaInfo.portA.port
        ciaPA7.state = (bits & 0b10000000) != 0 ? .on : .off
        ciaPA6.state = (bits & 0b01000000) != 0 ? .on : .off
        ciaPA5.state = (bits & 0b00100000) != 0 ? .on : .off
        ciaPA4.state = (bits & 0b00010000) != 0 ? .on : .off
        ciaPA3.state = (bits & 0b00001000) != 0 ? .on : .off
        ciaPA2.state = (bits & 0b00000100) != 0 ? .on : .off
        ciaPA1.state = (bits & 0b00000010) != 0 ? .on : .off
        ciaPA0.state = (bits & 0b00000001) != 0 ? .on : .off

        ciaPRB.intValue = Int32(ciaInfo.portB.reg)
        ciaPRBbinary.intValue = Int32(ciaInfo.portB.reg)
        ciaPRB.intValue = Int32(ciaInfo.portB.reg)
        ciaDDRB.intValue = Int32(ciaInfo.portB.dir)

        bits = ciaInfo.portB.port
        ciaPB7.state = (bits & 0b10000000) != 0 ? .on : .off
        ciaPB6.state = (bits & 0b01000000) != 0 ? .on : .off
        ciaPB5.state = (bits & 0b00100000) != 0 ? .on : .off
        ciaPB4.state = (bits & 0b00010000) != 0 ? .on : .off
        ciaPB3.state = (bits & 0b00001000) != 0 ? .on : .off
        ciaPB2.state = (bits & 0b00000100) != 0 ? .on : .off
        ciaPB1.state = (bits & 0b00000010) != 0 ? .on : .off
        ciaPB0.state = (bits & 0b00000001) != 0 ? .on : .off

        ciaICR.intValue = Int32(ciaInfo.icr)
        ciaICRbinary.intValue = Int32(ciaInfo.icr)
        ciaIMR.intValue = Int32(ciaInfo.imr)
        ciaIMRbinary.intValue = Int32(ciaInfo.imr)
        ciaIntLineLow.state = ciaInfo.irq ? .off : .on

        ciaCntHi.intValue = Int32(ciaInfo.tod.value >> 16) & 0xFF
        ciaCntMid.intValue = Int32(ciaInfo.tod.value >> 8) & 0xFF
        ciaCntLo.intValue = Int32(ciaInfo.tod.value) & 0xFF
        ciaAlarmHi.intValue = Int32(ciaInfo.tod.alarm >> 16) & 0xFF
        ciaAlarmMid.intValue = Int32(ciaInfo.tod.alarm >> 8) & 0xFF
        ciaAlarmLo.intValue = Int32(ciaInfo.tod.alarm) & 0xFF
        ciaCntIntEnable.state = ciaInfo.todIrqEnable ? .on : .off

        ciaSDR.intValue = Int32(ciaInfo.sdr)
        ciaSSR.intValue = Int32(ciaInfo.ssr)
    }

    @IBAction func selectCIAAction(_ sender: Any!) {

        fullRefresh()
    }
}
