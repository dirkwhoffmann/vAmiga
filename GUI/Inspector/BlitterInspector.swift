// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class BlitterInspector: Inspector {

    // Outlets
    @IBOutlet weak var bltBLTCON0a: NSTextField!
    @IBOutlet weak var bltBLTCON0b: NSTextField!
    @IBOutlet weak var bltBLTCON0c: NSTextField!
    @IBOutlet weak var bltBLTCON1a: NSTextField!
    @IBOutlet weak var bltBLTCON1b: NSTextField!
    @IBOutlet weak var bltBLTCON1c: NSTextField!
    @IBOutlet weak var bltEFE: NSButton!
    @IBOutlet weak var bltIFE: NSButton!
    @IBOutlet weak var bltFCI: NSButton!
    @IBOutlet weak var bltDESC: NSButton!
    @IBOutlet weak var bltLINE: NSButton!
    @IBOutlet weak var bltBBUSY: NSButton!

    @IBOutlet weak var bltUseA: NSButton!
    @IBOutlet weak var bltUseB: NSButton!
    @IBOutlet weak var bltUseC: NSButton!
    @IBOutlet weak var bltUseD: NSButton!
    @IBOutlet weak var bltAhold: NSTextField!
    @IBOutlet weak var bltBhold: NSTextField!
    @IBOutlet weak var bltChold: NSTextField!
    @IBOutlet weak var bltDhold: NSTextField!
    @IBOutlet weak var bltAold: NSTextField!
    @IBOutlet weak var bltBold: NSTextField!
    @IBOutlet weak var bltAnew: NSTextField!
    @IBOutlet weak var bltBnew: NSTextField!
    @IBOutlet weak var bltBZERO: NSButton!

    @IBOutlet weak var bltMaskIn: NSTextField!
    @IBOutlet weak var bltFirstWord: NSButton!
    @IBOutlet weak var bltLastWord: NSButton!
    @IBOutlet weak var bltAFWM: NSTextField!
    @IBOutlet weak var bltALWM: NSTextField!
    @IBOutlet weak var bltMaskOut: NSTextField!

    @IBOutlet weak var bltBarrelAIn: NSTextField!
    @IBOutlet weak var bltBarrelAShift: NSTextField!
    @IBOutlet weak var bltBarrelAOut: NSTextField!
    @IBOutlet weak var bltBarrelBIn: NSTextField!
    @IBOutlet weak var bltBarrelBShift: NSTextField!
    @IBOutlet weak var bltBarrelBOut: NSTextField!

    @IBOutlet weak var bltFillIn: NSTextField!
    @IBOutlet weak var bltFillOut: NSTextField!
    
    @IBOutlet weak var bltLFA: NSTextField!
    @IBOutlet weak var bltLFB: NSTextField!
    @IBOutlet weak var bltLFC: NSTextField!
    @IBOutlet weak var bltLF0: NSButton!
    @IBOutlet weak var bltLF1: NSButton!
    @IBOutlet weak var bltLF2: NSButton!
    @IBOutlet weak var bltLF3: NSButton!
    @IBOutlet weak var bltLF4: NSButton!
    @IBOutlet weak var bltLF5: NSButton!
    @IBOutlet weak var bltLF6: NSButton!
    @IBOutlet weak var bltLF7: NSButton!
    @IBOutlet weak var bltLF0Val: NSTextField!
    @IBOutlet weak var bltLF1Val: NSTextField!
    @IBOutlet weak var bltLF2Val: NSTextField!
    @IBOutlet weak var bltLF3Val: NSTextField!
    @IBOutlet weak var bltLF4Val: NSTextField!
    @IBOutlet weak var bltLF5Val: NSTextField!
    @IBOutlet weak var bltLF6Val: NSTextField!
    @IBOutlet weak var bltLF7Val: NSTextField!
    @IBOutlet weak var bltLFD: NSTextField!

    // Cached state
    var blitterInfo: BlitterInfo!

    override var displayedPanel: Panel { return .blitter }

    override func refreshPanel(count: Int, full: Bool) {

        refreshBlitter(count: count, full: full)
    }

    private func cacheBlitter() {

        blitterInfo = emu.paused ? emu.blitter.info : emu.blitter.cachedInfo
    }

    func refreshBlitter(count: Int = 0, full: Bool = false) {

        cacheBlitter()
        
        if full {
            let elements = [ bltBLTCON0a: fmt4,
                             bltBLTCON0b: fmt4,
                             bltBLTCON0c: fmt8,
                             bltBLTCON1a: fmt4,
                             bltBLTCON1b: fmt4,
                             bltBLTCON1c: fmt8,
                                bltAhold: fmt16,
                                bltBhold: fmt16,
                                bltChold: fmt16,
                                bltDhold: fmt16,
                                 bltAold: fmt16,
                                 bltBold: fmt16,
                                 bltAnew: fmt16,
                                 bltBnew: fmt16,
                               bltMaskIn: fmt16b,
                                 bltAFWM: fmt16b,
                                 bltALWM: fmt16b,
                              bltMaskOut: fmt16b,
                            bltBarrelAIn: fmt16b,
                         bltBarrelAShift: fmt4,
                           bltBarrelAOut: fmt16b,
                            bltBarrelBIn: fmt16b,
                         bltBarrelBShift: fmt4,
                           bltBarrelBOut: fmt16b,
                               bltFillIn: fmt16b,
                              bltFillOut: fmt16b,
                                  bltLFA: fmt16b,
                                  bltLFB: fmt16b,
                                  bltLFC: fmt16b,
                               bltLF0Val: fmt16b,
                               bltLF1Val: fmt16b,
                               bltLF2Val: fmt16b,
                               bltLF3Val: fmt16b,
                               bltLF4Val: fmt16b,
                               bltLF5Val: fmt16b,
                               bltLF6Val: fmt16b,
                               bltLF7Val: fmt16b,
                                  bltLFD: fmt16b

            ]
            for (c, f) in elements { assignFormatter(f, c!) }
        }

        let bltcon0 = Int(blitterInfo.bltcon0)
        bltBLTCON0a.integerValue = Int(blitterInfo.ash)
        bltBLTCON0b.integerValue = (bltcon0 >> 8) & 0xF
        bltBLTCON0c.integerValue = bltcon0 & 0xFF
        
        let bltcon1 = Int(blitterInfo.bltcon1)
        bltBLTCON1a.integerValue = Int(blitterInfo.bsh)
        bltBLTCON1b.integerValue = (bltcon1 >> 8) & 0xF
        bltBLTCON1c.integerValue = bltcon1 & 0xFF
        bltEFE.state = bltcon1 & 0x10 != 0 ? .on : .off
        bltIFE.state = bltcon1 & 0x08 != 0 ? .on : .off
        bltFCI.state = bltcon1 & 0x04 != 0 ? .on : .off
        bltDESC.state = bltcon1 & 0x02 != 0 ? .on : .off
        bltLINE.state = bltcon1 & 0x01 != 0 ? .on : .off

        bltBBUSY.state = blitterInfo.bbusy ? .on : .off
        
        bltUseA.state = bltcon0 & 0x800 != 0 ? .on : .off
        bltUseB.state = bltcon0 & 0x400 != 0 ? .on : .off
        bltUseC.state = bltcon0 & 0x200 != 0 ? .on : .off
        bltUseD.state = bltcon0 & 0x100 != 0 ? .on : .off
        bltAhold.integerValue = Int(blitterInfo.ahold)
        bltBhold.integerValue = Int(blitterInfo.bhold)
        bltChold.integerValue = Int(blitterInfo.chold)
        bltDhold.integerValue = Int(blitterInfo.dhold)
        bltAold.integerValue = Int(blitterInfo.aold)
        bltBold.integerValue = Int(blitterInfo.bold)
        bltAnew.integerValue = Int(blitterInfo.anew)
        bltBnew.integerValue = Int(blitterInfo.bnew)
        bltBZERO.state = blitterInfo.bzero ? .on : .off
        
        bltMaskIn.integerValue = Int(blitterInfo.anew)
        bltAFWM.integerValue = Int(blitterInfo.bltafwm)
        bltALWM.integerValue = Int(blitterInfo.bltalwm)
        bltMaskOut.integerValue = Int(blitterInfo.aold)

        bltFirstWord.state = blitterInfo.firstWord ? .on : .off
        bltLastWord.state = blitterInfo.lastWord ? .on : .off

        bltBarrelAIn.integerValue = Int(blitterInfo.barrelAin)
        bltBarrelAShift.integerValue = Int(blitterInfo.ash)
        bltBarrelAOut.integerValue = Int(blitterInfo.barrelAout)
        bltBarrelBIn.integerValue = Int(blitterInfo.barrelBin)
        bltBarrelBShift.integerValue = Int(blitterInfo.bsh)
        bltBarrelBOut.integerValue = Int(blitterInfo.barrelBout)

        bltFillIn.integerValue = Int(blitterInfo.fillIn)
        bltFillOut.integerValue = Int(blitterInfo.fillOut)

        let a = Int(blitterInfo.ahold)
        let b = Int(blitterInfo.bhold)
        let c = Int(blitterInfo.chold)
        let d = Int(blitterInfo.dhold)
        let lf7 = bltcon0 & 0x80 != 0
        let lf6 = bltcon0 & 0x40 != 0
        let lf5 = bltcon0 & 0x20 != 0
        let lf4 = bltcon0 & 0x10 != 0
        let lf3 = bltcon0 & 0x08 != 0
        let lf2 = bltcon0 & 0x04 != 0
        let lf1 = bltcon0 & 0x02 != 0
        let lf0 = bltcon0 & 0x01 != 0
        bltLFA.integerValue = a
        bltLFB.integerValue = b
        bltLFC.integerValue = c
        bltLFD.integerValue = d
        bltLF7.state = lf7 ? .on : .off
        bltLF6.state = lf6 ? .on : .off
        bltLF5.state = lf5 ? .on : .off
        bltLF4.state = lf4 ? .on : .off
        bltLF3.state = lf3 ? .on : .off
        bltLF2.state = lf2 ? .on : .off
        bltLF1.state = lf1 ? .on : .off
        bltLF0.state = lf0 ? .on : .off
        bltLF7Val.integerValue = ( a &  b &  c)
        bltLF6Val.integerValue = ( a &  b & ~c)
        bltLF5Val.integerValue = ( a & ~b &  c)
        bltLF4Val.integerValue = ( a & ~b & ~c)
        bltLF3Val.integerValue = (~a &  b &  c)
        bltLF2Val.integerValue = (~a &  b & ~c)
        bltLF1Val.integerValue = (~a & ~b &  c)
        bltLF0Val.integerValue = (~a & ~b & ~c)
    }
}
