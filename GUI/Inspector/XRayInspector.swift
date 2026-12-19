// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class XRayInspector: Inspector {

    // Outlets
    @IBOutlet weak var busEnable: NSButton!
    @IBOutlet weak var busCopper: NSButton!
    @IBOutlet weak var busBlitter: NSButton!
    @IBOutlet weak var busDisk: NSButton!
    @IBOutlet weak var busAudio: NSButton!
    @IBOutlet weak var busSprites: NSButton!
    @IBOutlet weak var busBitplanes: NSButton!
    @IBOutlet weak var busCPU: NSButton!
    @IBOutlet weak var busRefresh: NSButton!
    @IBOutlet weak var busOverlay: NSButton!
    @IBOutlet weak var busOpacity: NSSlider!
    @IBOutlet weak var busDisplayMode: NSPopUpButton!
    @IBOutlet weak var busGPU: NSButton!
    
    @IBOutlet weak var colCopper: NSColorWell!
    @IBOutlet weak var colBlitter: NSColorWell!
    @IBOutlet weak var colDisk: NSColorWell!
    @IBOutlet weak var colAudio: NSColorWell!
    @IBOutlet weak var colSprites: NSColorWell!
    @IBOutlet weak var colBitplanes: NSColorWell!
    @IBOutlet weak var colCPU: NSColorWell!
    @IBOutlet weak var colRefresh: NSColorWell!

    @IBOutlet weak var busDmaView: DmaView!

    override var displayedPanel: Panel { return .xray }

    override func refreshPanel(count: Int, full: Bool) {

        refreshBus(count: count, full: full)
    }

    func refreshBus(count: Int = 0, full: Bool = false) {

        let bus = emu.get(.XRAY_MODE) == XRayMode.DMA.rawValue
        let overlay = emu.get(.XRAY_OVERLAY) != 0
        let opacity = emu.get(.XRAY_OVERLAY_OPACITY)
        let mode = emu.get(.XRAY_OVERLAY_STYLE)
        let info = emu.xray.info
        
        busEnable.state = bus ? .on : .off
        busCopper.state = info.visualizeCopper ? .on : .off
        busBlitter.state = info.visualizeBlitter ? .on : .off
        busDisk.state = info.visualizeDisk ? .on : .off
        busAudio.state = info.visualizeAudio ? .on : .off
        busSprites.state = info.visualizeSprites ? .on : .off
        busBitplanes.state = info.visualizeBitplanes ? .on : .off
        busCPU.state = info.visualizeCpu ? .on : .off
        busRefresh.state = info.visualizeRefresh ? .on : .off
        busOverlay.state = overlay ? .on : .off
        busOpacity.integerValue = opacity
        busDisplayMode.selectItem(withTag: mode)
        busGPU.state = emu.get(.XRAY_COMPOSITOR) != 0 ? .on : .off
        busBlitter.isEnabled = bus
        busCopper.isEnabled = bus
        busDisk.isEnabled = bus
        busAudio.isEnabled = bus
        busSprites.isEnabled = bus
        busBitplanes.isEnabled = bus
        busCPU.isEnabled = bus
        busRefresh.isEnabled = bus
        busOverlay.isEnabled = bus
        busOpacity.isEnabled = bus
        busDisplayMode.isEnabled = bus
        
        colCopper.setColor(info.copperColor)
        colBlitter.setColor(info.blitterColor)
        colDisk.setColor(info.diskColor)
        colAudio.setColor(info.audioColor)
        colSprites.setColor(info.spriteColor)
        colBitplanes.setColor(info.bitplaneColor)
        colCPU.setColor(info.cpuColor)
        colRefresh.setColor(info.refreshColor)

        busDmaView.update()
    }

    //
    // Action methods
    //
        
    @IBAction func colorAction(_ sender: NSColorWell!) {
        
        let r = Int(sender.color.redComponent * 255.0)
        let g = Int(sender.color.greenComponent * 255.0)
        let b = Int(sender.color.blueComponent * 255.0)
        let rgb = (r << 24) | (g << 16) | (b << 8)

        switch sender.tag {
        case 0:  emu.setAsync(.XRAY_COLOR0, value: rgb)
        case 1:  emu.setAsync(.XRAY_COLOR1, value: rgb)
        case 2:  emu.setAsync(.XRAY_COLOR2, value: rgb)
        case 3:  emu.setAsync(.XRAY_COLOR3, value: rgb)
        case 4:  emu.setAsync(.XRAY_COLOR4, value: rgb)
        case 5:  emu.setAsync(.XRAY_COLOR5, value: rgb)
        case 6:  emu.setAsync(.XRAY_COLOR6, value: rgb)
        case 7:  emu.setAsync(.XRAY_COLOR7, value: rgb)
        default: break
        }

        fullRefresh()
    }

    @IBAction func busEnableAction(_ sender: NSButton!) {
        
        emu.setAsync(.XRAY_MODE, value: Int(sender.state == .on ? XRayMode.DMA.rawValue : XRayMode.NONE.rawValue))
        emu.setAsync(.XRAY_OVERLAY, enable: sender.state == .on)
        fullRefresh()
    }
    
    @IBAction func busDisplayAction(_ sender: NSButton!) {
        
        switch sender.tag {
        case 0:  emu.setAsync(.XRAY_DMA_CHANNEL0, enable: sender.state == .on)
        case 1:  emu.setAsync(.XRAY_DMA_CHANNEL1, enable: sender.state == .on)
        case 2:  emu.setAsync(.XRAY_DMA_CHANNEL2, enable: sender.state == .on)
        case 3:  emu.setAsync(.XRAY_DMA_CHANNEL3, enable: sender.state == .on)
        case 4:  emu.setAsync(.XRAY_DMA_CHANNEL4, enable: sender.state == .on)
        case 5:  emu.setAsync(.XRAY_DMA_CHANNEL5, enable: sender.state == .on)
        case 6:  emu.setAsync(.XRAY_DMA_CHANNEL6, enable: sender.state == .on)
        case 7:  emu.setAsync(.XRAY_DMA_CHANNEL7, enable: sender.state == .on)
        default: break
        }
        fullRefresh()
    }
    
    @IBAction func busOverlayAction(_ sender: NSButton!) {

        emu.setAsync(.XRAY_OVERLAY, enable: sender.state == .on)
        fullRefresh()
    }

    @IBAction func busDisplayModeAction(_ sender: NSPopUpButton!) {
        
        emu.setAsync(.XRAY_OVERLAY_STYLE, value: sender.selectedTag())
        fullRefresh()
    }
    
    @IBAction func busOpacityAction(_ sender: NSSlider!) {

        emu.setAsync(.XRAY_OVERLAY_OPACITY, value: sender.integerValue)
        fullRefresh()
    }
    
    @IBAction func busGPUAction(_ sender: NSButton!) {
        
        emu.setAsync(.XRAY_COMPOSITOR, value: sender.state == .on ? 1 : 0)
        fullRefresh()
    }
}
