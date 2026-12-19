// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class DeniseInspector: Inspector {

    // Outlets
    @IBOutlet weak var deniseBPLCON0: NSTextField!
    @IBOutlet weak var deniseHIRES: NSButton!
    @IBOutlet weak var deniseBPU: NSTextField!
    @IBOutlet weak var deniseHOMOD: NSButton!
    @IBOutlet weak var deniseDBPLF: NSButton!
    @IBOutlet weak var deniseLACE: NSButton!
    @IBOutlet weak var deniseSHRES: NSButton!

    @IBOutlet weak var deniseBPLCON1: NSTextField!
    @IBOutlet weak var deniseP1H: NSTextField!
    @IBOutlet weak var deniseP2H: NSTextField!

    @IBOutlet weak var deniseBPLCON2: NSTextField!
    @IBOutlet weak var denisePF2PRI: NSButton!
    @IBOutlet weak var denisePF2P2: NSButton!
    @IBOutlet weak var denisePF2P1: NSButton!
    @IBOutlet weak var denisePF2P0: NSButton!
    @IBOutlet weak var denisePF1P2: NSButton!
    @IBOutlet weak var denisePF1P1: NSButton!
    @IBOutlet weak var denisePF1P0: NSButton!

    @IBOutlet weak var deniseDIWSTRT: NSTextField!
    @IBOutlet weak var deniseDIWSTRTText: NSTextField!
    @IBOutlet weak var deniseDIWSTOP: NSTextField!
    @IBOutlet weak var deniseDIWSTOPText: NSTextField!

    @IBOutlet weak var deniseCLXDAT: NSTextField!

    @IBOutlet weak var deniseCol0: NSColorWell!
    @IBOutlet weak var deniseCol1: NSColorWell!
    @IBOutlet weak var deniseCol2: NSColorWell!
    @IBOutlet weak var deniseCol3: NSColorWell!
    @IBOutlet weak var deniseCol4: NSColorWell!
    @IBOutlet weak var deniseCol5: NSColorWell!
    @IBOutlet weak var deniseCol6: NSColorWell!
    @IBOutlet weak var deniseCol7: NSColorWell!
    @IBOutlet weak var deniseCol8: NSColorWell!
    @IBOutlet weak var deniseCol9: NSColorWell!
    @IBOutlet weak var deniseCol10: NSColorWell!
    @IBOutlet weak var deniseCol11: NSColorWell!
    @IBOutlet weak var deniseCol12: NSColorWell!
    @IBOutlet weak var deniseCol13: NSColorWell!
    @IBOutlet weak var deniseCol14: NSColorWell!
    @IBOutlet weak var deniseCol15: NSColorWell!
    @IBOutlet weak var deniseCol16: NSColorWell!
    @IBOutlet weak var deniseCol17: NSColorWell!
    @IBOutlet weak var deniseCol18: NSColorWell!
    @IBOutlet weak var deniseCol19: NSColorWell!
    @IBOutlet weak var deniseCol20: NSColorWell!
    @IBOutlet weak var deniseCol21: NSColorWell!
    @IBOutlet weak var deniseCol22: NSColorWell!
    @IBOutlet weak var deniseCol23: NSColorWell!
    @IBOutlet weak var deniseCol24: NSColorWell!
    @IBOutlet weak var deniseCol25: NSColorWell!
    @IBOutlet weak var deniseCol26: NSColorWell!
    @IBOutlet weak var deniseCol27: NSColorWell!
    @IBOutlet weak var deniseCol28: NSColorWell!
    @IBOutlet weak var deniseCol29: NSColorWell!
    @IBOutlet weak var deniseCol30: NSColorWell!
    @IBOutlet weak var deniseCol31: NSColorWell!

    @IBOutlet weak var sprArmed1: NSButton!
    @IBOutlet weak var sprArmed2: NSButton!
    @IBOutlet weak var sprArmed3: NSButton!
    @IBOutlet weak var sprArmed4: NSButton!
    @IBOutlet weak var sprArmed5: NSButton!
    @IBOutlet weak var sprArmed6: NSButton!
    @IBOutlet weak var sprArmed7: NSButton!
    @IBOutlet weak var sprArmed8: NSButton!
    @IBOutlet weak var sprSelector: NSSegmentedControl!
    @IBOutlet weak var sprVStart: NSTextField!
    @IBOutlet weak var sprVStop: NSTextField!
    @IBOutlet weak var sprHStart: NSTextField!
    @IBOutlet weak var sprAttach: NSButton!
    @IBOutlet weak var sprTableView: SpriteTableView!

    // Cached state
    var deniseInfo: DeniseInfo!
    var spriteInfo: SpriteInfo!

    // Returns the number of the currently inspected sprite
    var selectedSprite: Int { return sprSelector.indexOfSelectedItem }

    override var displayedPanel: Panel { return .denise }

    override func refreshPanel(count: Int, full: Bool) {

        refreshDenise(count: count, full: full)
    }

    private func cacheDenise() {

        if emu.paused {

            deniseInfo = emu.denise.info
            spriteInfo = emu.denise.getSpriteInfo(selectedSprite)

        } else {

            deniseInfo = emu.denise.cachedInfo
            spriteInfo = emu.denise.getCachedSpriteInfo(selectedSprite)
        }
    }

    func refreshDenise(count: Int = 0, full: Bool = false) {

        cacheDenise()

        if full {

            let elements = [ deniseBPLCON0: fmt16,
                             deniseBPLCON1: fmt16,
                             deniseBPLCON2: fmt16,
                             deniseDIWSTRT: fmt16,
                             deniseDIWSTOP: fmt16,
                              deniseCLXDAT: fmt16,
                                 sprHStart: fmt16,
                                 sprVStart: fmt16,
                                  sprVStop: fmt16
            ]
            for (c, f) in elements { assignFormatter(f, c!) }
        }

        let rev = emu.get(.DENISE_REVISION)
        let ecs = rev == DeniseRevision.ECS.rawValue
        // let aga = rev == DeniseRevision.AGA.rawValue

        // Bitplane section
        let bplcon0 = Int(deniseInfo.bplcon0)
        let bplcon1 = Int(deniseInfo.bplcon1)
        let bplcon2 = Int(deniseInfo.bplcon2)
        let bpu     = Int(deniseInfo.bpu)

        deniseBPLCON0.integerValue = bplcon0
        deniseHIRES.state = (bplcon0 & 0b1000000000000000 != 0) ? .on : .off
        deniseBPU.integerValue = bpu
        deniseHOMOD.state = (bplcon0 & 0b0000100000000000 != 0) ? .on : .off
        deniseDBPLF.state = (bplcon0 & 0b0000010000000000 != 0) ? .on : .off
        deniseLACE.state = (bplcon0 & 0b0000000000000100 != 0) ? .on : .off
        deniseSHRES.state = (bplcon0 & 0b0000000001000000 != 0) ? .on : .off
        deniseSHRES.isEnabled = ecs

        deniseBPLCON1.integerValue = bplcon1
        deniseP1H.integerValue = (bplcon1 & 0b00001111)
        deniseP2H.integerValue = (bplcon1 & 0b11110000) >> 4

        deniseBPLCON2.integerValue = bplcon2
        denisePF2PRI.state = (bplcon2 & 0b1000000 != 0) ? .on : .off
        denisePF2P2.state  = (bplcon2 & 0b0100000 != 0) ? .on : .off
        denisePF2P1.state  = (bplcon2 & 0b0010000 != 0) ? .on : .off
        denisePF2P0.state  = (bplcon2 & 0b0001000 != 0) ? .on : .off
        denisePF1P2.state  = (bplcon2 & 0b0000100 != 0) ? .on : .off
        denisePF1P1.state  = (bplcon2 & 0b0000010 != 0) ? .on : .off
        denisePF1P0.state  = (bplcon2 & 0b0000001 != 0) ? .on : .off

        // Display window section
        let hstrt = deniseInfo.viewport.hstrt
        let vstrt = deniseInfo.viewport.vstrt
        let hstop = deniseInfo.viewport.hstop
        let vstop = deniseInfo.viewport.vstop
        deniseDIWSTRT.integerValue = Int(deniseInfo.diwstrt)
        deniseDIWSTRTText.stringValue = "(\(hstrt),\(vstrt))"
        deniseDIWSTOP.integerValue = Int(deniseInfo.diwstop)
        deniseDIWSTOPText.stringValue = "(\(hstop),\(vstop))"

        // Auxiliary register section
        deniseCLXDAT.integerValue = Int(deniseInfo.clxdat)

        // Sprite section
        sprArmed1.state = deniseInfo.sprite.0.height != 0 ? .on : .off
        sprArmed2.state = deniseInfo.sprite.1.height != 0 ? .on : .off
        sprArmed3.state = deniseInfo.sprite.2.height != 0 ? .on : .off
        sprArmed4.state = deniseInfo.sprite.3.height != 0 ? .on : .off
        sprArmed5.state = deniseInfo.sprite.4.height != 0 ? .on : .off
        sprArmed6.state = deniseInfo.sprite.5.height != 0 ? .on : .off
        sprArmed7.state = deniseInfo.sprite.6.height != 0 ? .on : .off
        sprArmed8.state = deniseInfo.sprite.7.height != 0 ? .on : .off

        sprHStart.integerValue = Int(spriteInfo.hstrt)
        sprVStart.integerValue = Int(spriteInfo.vstrt)
        sprVStop.integerValue = Int(spriteInfo.vstop)
        sprAttach.state = spriteInfo.attach ? .on : .off

        // Color section
        deniseCol0.color = NSColor(amigaRGB: deniseInfo.colorReg.0)
        deniseCol1.color = NSColor(amigaRGB: deniseInfo.colorReg.1)
        deniseCol2.color = NSColor(amigaRGB: deniseInfo.colorReg.2)
        deniseCol3.color = NSColor(amigaRGB: deniseInfo.colorReg.3)
        deniseCol4.color = NSColor(amigaRGB: deniseInfo.colorReg.4)
        deniseCol5.color = NSColor(amigaRGB: deniseInfo.colorReg.5)
        deniseCol6.color = NSColor(amigaRGB: deniseInfo.colorReg.6)
        deniseCol7.color = NSColor(amigaRGB: deniseInfo.colorReg.7)
        deniseCol8.color = NSColor(amigaRGB: deniseInfo.colorReg.8)
        deniseCol9.color = NSColor(amigaRGB: deniseInfo.colorReg.9)
        deniseCol10.color = NSColor(amigaRGB: deniseInfo.colorReg.10)
        deniseCol11.color = NSColor(amigaRGB: deniseInfo.colorReg.11)
        deniseCol12.color = NSColor(amigaRGB: deniseInfo.colorReg.12)
        deniseCol13.color = NSColor(amigaRGB: deniseInfo.colorReg.13)
        deniseCol14.color = NSColor(amigaRGB: deniseInfo.colorReg.14)
        deniseCol15.color = NSColor(amigaRGB: deniseInfo.colorReg.15)
        deniseCol16.color = NSColor(amigaRGB: deniseInfo.colorReg.16)
        deniseCol17.color = NSColor(amigaRGB: deniseInfo.colorReg.17)
        deniseCol18.color = NSColor(amigaRGB: deniseInfo.colorReg.18)
        deniseCol19.color = NSColor(amigaRGB: deniseInfo.colorReg.19)
        deniseCol20.color = NSColor(amigaRGB: deniseInfo.colorReg.20)
        deniseCol21.color = NSColor(amigaRGB: deniseInfo.colorReg.21)
        deniseCol22.color = NSColor(amigaRGB: deniseInfo.colorReg.22)
        deniseCol23.color = NSColor(amigaRGB: deniseInfo.colorReg.23)
        deniseCol24.color = NSColor(amigaRGB: deniseInfo.colorReg.24)
        deniseCol25.color = NSColor(amigaRGB: deniseInfo.colorReg.25)
        deniseCol26.color = NSColor(amigaRGB: deniseInfo.colorReg.26)
        deniseCol27.color = NSColor(amigaRGB: deniseInfo.colorReg.27)
        deniseCol28.color = NSColor(amigaRGB: deniseInfo.colorReg.28)
        deniseCol29.color = NSColor(amigaRGB: deniseInfo.colorReg.29)
        deniseCol30.color = NSColor(amigaRGB: deniseInfo.colorReg.30)
        deniseCol31.color = NSColor(amigaRGB: deniseInfo.colorReg.31)

        sprTableView.refresh(count: count, full: full)
    }

    @IBAction func selectSpriteAction(_ sender: Any!) {

        fullRefresh()
    }
}
