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
    @IBOutlet weak var xrayMode: NSPopUpButton!

    @IBOutlet weak var xrayChannel0: NSButton!
    @IBOutlet weak var xrayChannel1: NSButton!
    @IBOutlet weak var xrayChannel2: NSButton!
    @IBOutlet weak var xrayChannel3: NSButton!
    @IBOutlet weak var xrayChannel4: NSButton!
    @IBOutlet weak var xrayChannel5: NSButton!
    @IBOutlet weak var xrayChannel6: NSButton!
    @IBOutlet weak var xrayChannel7: NSButton!
    @IBOutlet weak var xrayChannel8: NSButton!
    @IBOutlet weak var xrayChannel9: NSButton!

    @IBOutlet weak var xrayColor0: NSColorWell!
    @IBOutlet weak var xrayColor1: NSColorWell!
    @IBOutlet weak var xrayColor2: NSColorWell!
    @IBOutlet weak var xrayColor3: NSColorWell!
    @IBOutlet weak var xrayColor4: NSColorWell!
    @IBOutlet weak var xrayColor5: NSColorWell!
    @IBOutlet weak var xrayColor6: NSColorWell!
    @IBOutlet weak var xrayColor7: NSColorWell!
    @IBOutlet weak var xrayColor8: NSColorWell!
    @IBOutlet weak var xrayColor9: NSColorWell!

    @IBOutlet weak var xrayOverlay: NSButton!
    @IBOutlet weak var xrayDisplayMode: NSPopUpButton!
    @IBOutlet weak var xrayOpacity: NSSlider!
    @IBOutlet weak var xrayGPU: NSButton!
    @IBOutlet weak var xrayZoomOut: NSButton!
    @IBOutlet weak var xrayChannelBox: NSBox!

    @IBOutlet weak var xrayDmaView: DmaView!

    // The DMA channels (same order as XRAY_DMA_CHANNEL0 ...)
    static let channelNames = [ "Copper DMA", "Blitter DMA", "Disk DMA", "Audio DMA",
                                "Sprite DMA", "Bitplane DMA", "CPU", "Refresh Cycles" ]

    // The layers that can be cut out. Row n uses color n and bit n.
    static let layerNames = [ "Sprite 0", "Sprite 1", "Sprite 2", "Sprite 3", "Sprite 4",
                              "Sprite 5", "Sprite 6", "Sprite 7", "Playfield 1", "Playfield 2" ]

    var channels: [NSButton] {
        [xrayChannel0, xrayChannel1, xrayChannel2, xrayChannel3, xrayChannel4, xrayChannel5, xrayChannel6, xrayChannel7, xrayChannel8, xrayChannel9]
    }

    var colors: [NSColorWell] {
        [xrayColor0, xrayColor1, xrayColor2, xrayColor3, xrayColor4, xrayColor5, xrayColor6, xrayColor7, xrayColor8, xrayColor9]
    }

    override var displayedPanel: Panel { return .xray }

    func channelOption(_ nr: Int) -> Opt { Opt(rawValue: Opt.XRAY_DMA_CHANNEL0.rawValue + nr)! }
    func colorOption(_ nr: Int) -> Opt { Opt(rawValue: Opt.XRAY_COLOR0.rawValue + nr)! }

    override func refreshPanel(count: Int, full: Bool) {

        let mode = emu.get(.XRAY_MODE)
        let dma = mode == XRayMode.DMA.rawValue
        let layers = mode == XRayMode.LAYERS.rawValue
        let active = mode != XRayMode.NONE.rawValue
        let overlay = emu.get(.XRAY_OVERLAY) != 0
        let cut = emu.get(.DENISE_HIDDEN_LAYERS)

        xrayMode.selectItem(withTag: mode)

        // The channels only exist in the DMA debugger and the layer inspector
        xrayChannelBox.isHidden = !dma && !layers
        xrayChannelBox.title = layers ? "Cut Layers" : "DMA Channels"

        // The rows show the DMA channels or the layers. Both share the colors.
        let names = layers ? XRayInspector.layerNames : XRayInspector.channelNames
        for (nr, button) in channels.enumerated() {

            button.isHidden = nr >= names.count
            colors[nr].isHidden = nr >= names.count
            if nr >= names.count { continue }

            button.title = names[nr]
            button.state = (layers ? (cut >> nr) & 1 : emu.get(channelOption(nr))) != 0 ? .on : .off

            // Colors are stored as 0xRRGGBB00
            let rgb = emu.get(colorOption(nr))
            colors[nr].setColor((Double((rgb >> 24) & 0xFF) / 255.0,
                                 Double((rgb >> 16) & 0xFF) / 255.0,
                                 Double((rgb >> 8) & 0xFF) / 255.0))
        }

        xrayOverlay.state = overlay ? .on : .off
        xrayOverlay.isEnabled = active
        xrayDisplayMode.selectItem(withTag: emu.get(.XRAY_OVERLAY_STYLE))
        xrayDisplayMode.isEnabled = active && overlay
        xrayOpacity.integerValue = emu.get(.XRAY_OVERLAY_OPACITY)
        xrayOpacity.isEnabled = xrayDisplayMode.isEnabled
        xrayGPU.state = emu.get(.XRAY_COMPOSITOR) != 0 ? .on : .off
        xrayGPU.isEnabled = xrayDisplayMode.isEnabled
        xrayZoomOut.state = parent.renderer.canvas.zoomedOut ? .on : .off

        xrayDmaView.update()
    }

    //
    // Action methods
    //

    @IBAction func modeAction(_ sender: NSPopUpButton!) {

        emu.setAsync(.XRAY_MODE, value: sender.selectedTag())
        fullRefresh()
    }

    @IBAction func channelAction(_ sender: NSButton!) {

        if emu.get(.XRAY_MODE) == XRayMode.LAYERS.rawValue {

            let cut = emu.get(.DENISE_HIDDEN_LAYERS)
            let mask = 1 << sender.tag
            emu.setAsync(.DENISE_HIDDEN_LAYERS, value: sender.state == .on ? cut | mask : cut & ~mask)

        } else {

            emu.setAsync(channelOption(sender.tag), enable: sender.state == .on)
        }
        fullRefresh()
    }

    @IBAction func colorAction(_ sender: NSColorWell!) {

        let r = Int(sender.color.redComponent * 255.0)
        let g = Int(sender.color.greenComponent * 255.0)
        let b = Int(sender.color.blueComponent * 255.0)
        let rgb = (r << 24) | (g << 16) | (b << 8)

        emu.setAsync(colorOption(sender.tag), value: rgb)
        fullRefresh()
    }

    @IBAction func overlayAction(_ sender: NSButton!) {

        emu.setAsync(.XRAY_OVERLAY, enable: sender.state == .on)
        fullRefresh()
    }

    @IBAction func displayModeAction(_ sender: NSPopUpButton!) {

        emu.setAsync(.XRAY_OVERLAY_STYLE, value: sender.selectedTag())
        fullRefresh()
    }

    @IBAction func opacityAction(_ sender: NSSlider!) {

        emu.setAsync(.XRAY_OVERLAY_OPACITY, value: sender.integerValue)
        fullRefresh()
    }

    @IBAction func gpuAction(_ sender: NSButton!) {

        emu.setAsync(.XRAY_COMPOSITOR, value: sender.state == .on ? 1 : 0)
        fullRefresh()
    }

    // Shows the entire texture, including the blank areas
    @IBAction func zoomOutAction(_ sender: NSButton!) {

        parent.renderer.canvas.zoomedOut = sender.state == .on
        if sender.state == .on {
            parent.renderer.zoomTextureOut()
        } else {
            parent.renderer.zoomTextureIn()
        }
    }
}
