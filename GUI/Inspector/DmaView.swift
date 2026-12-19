// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* Shows the most recent X-Ray texture, i.e., the bus accesses of the last
 * frame in the colors of the X-Ray panel.
 */
@MainActor
class DmaView: NSImageView {

    @IBOutlet weak var inspector: Inspector!

    // Canvas size
    let size = NSSize(width: 2 * VAMIGA.HPIXELS, height: VAMIGA.VPIXELS)
    var wordCount: Int { return Int(size.width) * Int(size.height) }

    // Copy of the texture
    var buffer: UnsafeMutablePointer<UInt32>!

    required init?(coder decoder: NSCoder) {

        super.init(coder: decoder)
        commonInit()
    }

    required override init(frame frameRect: NSRect) {

        super.init(frame: frameRect)
        commonInit()
    }

    func commonInit() {

        buffer = UnsafeMutablePointer<UInt32>.allocate(capacity: wordCount)
        buffer.initialize(repeating: 0, count: wordCount)
    }

    func update() {

        needsDisplay = true
    }

    override func draw(_ dirtyRect: NSRect) {

        if let videoPort = inspector?.emu?.videoPort {

            // The emulator thread swaps the textures at the end of a frame
            videoPort.lockTexture()
            if let texture = videoPort.xrayTexture() { buffer.update(from: texture, count: wordCount) }
            videoPort.unlockTexture()
        }

        image = NSImage.make(data: buffer, rect: CGSize(width: size.width, height: size.height))
        super.draw(dirtyRect)
    }
}
