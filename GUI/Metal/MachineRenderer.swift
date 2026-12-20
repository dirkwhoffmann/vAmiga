// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* This file adapts the shared Metal renderer (mtlib) to the Amiga. The renderer
 * calls the functions and types defined here for everything that depends on
 * the emulated machine.
 */

// The shared renderer refers to the emulator options as Opt
typealias Opt = Option

enum ScreenshotSource: Int {

    case emulator = 0
    case upscaler = 1
    case framebuffer = 2
}

enum ScreenshotCutout: Int {

    case visible = 0
    case entire = 1
    case automatic = 2
    case custom = 3
}

struct TextureSize {

    static let background = MTLSizeMake(512, 512, 0)
    static let original = MTLSizeMake(2 * VAMIGA.HPIXELS, VAMIGA.VPIXELS, 0)
    static let merged = MTLSizeMake(2 * VAMIGA.HPIXELS, 4 * VAMIGA.VPIXELS, 0)
    static let upscaled = MTLSizeMake(2 * VAMIGA.HPIXELS, 4 * VAMIGA.VPIXELS, 0)
}

//
// Uniforms passed to the merge shader
//

struct MergeUniforms {

    var longFrameScale: Float
    var shortFrameScale: Float

    // X-ray overlay (only used by the kernels that merge the X-ray texture)
    var xrayFgWeight: Float = 0
    var xrayBgWeight: Float = 0
}

//
// Machine-specific kernels
//

class MergeFilter: ComputeKernel {

    convenience init?(device: MTLDevice, library: MTLLibrary, cutout: (Int, Int)) {
        self.init(name: "merge1X4Y",
                  device: device, library: library, cutout: cutout)
    }
}

class MergeFilterXray: ComputeKernel {

    convenience init?(device: MTLDevice, library: MTLLibrary, cutout: (Int, Int)) {
        self.init(name: "merge1X4YXray",
                  device: device, library: library, cutout: cutout)
    }
}

class ScaleFilter: ComputeKernel {

    convenience init?(device: MTLDevice, library: MTLLibrary, cutout: (Int, Int)) {
        self.init(name: "scale1X4Y",
                  device: device, library: library, cutout: cutout)
    }
}

class ScaleFilterXray: ComputeKernel {

    convenience init?(device: MTLDevice, library: MTLLibrary, cutout: (Int, Int)) {
        self.init(name: "scale1X4YXray",
                  device: device, library: library, cutout: cutout)
    }
}

class InPlaceEpxScaler: ComputeKernel {

    convenience init?(device: MTLDevice, library: MTLLibrary, cutout: (Int, Int)) {
        self.init(name: "inPlaceEpx",
                  device: device, library: library, cutout: cutout)
    }
}

class InPlaceXbrScaler: ComputeKernel {

    convenience init?(device: MTLDevice, library: MTLLibrary, cutout: (Int, Int)) {
        self.init(name: "inPlaceXbr",
                  device: device, library: library, cutout: cutout)
    }
}

@MainActor
class MachineKernels {

    // Merge and scale filters (long frame + short frame -> merge texture)
    var mergeFilter: MergeFilter! = nil
    var scaleFilter: ScaleFilter! = nil
    var mergeFilterXray: MergeFilterXray! = nil
    var scaleFilterXray: ScaleFilterXray! = nil

    // Enhancers (first-pass, in-texture upscaling)
    var enhancerGallery = [ComputeKernel?](repeating: nil, count: 3)
    var enhancer: ComputeKernel!

    init(device: MTLDevice, library: MTLLibrary) {

        let mc = (TextureSize.merged.width, TextureSize.merged.height)

        mergeFilter = MergeFilter(device: device, library: library, cutout: mc)
        scaleFilter = ScaleFilter(device: device, library: library, cutout: mc)
        mergeFilterXray = MergeFilterXray(device: device, library: library, cutout: mc)
        scaleFilterXray = ScaleFilterXray(device: device, library: library, cutout: mc)

        enhancerGallery[0] = BypassFilter(device: device, library: library, cutout: mc)
        enhancerGallery[1] = InPlaceEpxScaler(device: device, library: library, cutout: mc)
        enhancerGallery[2] = InPlaceXbrScaler(device: device, library: library, cutout: mc)
        enhancer = enhancerGallery[0]
    }

    @discardableResult
    func selectEnhancer(_ nr: Int) -> Bool {

        if nr >= 0 && nr < enhancerGallery.count && enhancerGallery[nr] != nil {
            enhancer = enhancerGallery[nr]!
            return true
        }
        print("\(#function): Failed to select enhancer \(nr)")
        return false
    }
}

//
// Renderer hooks
//

@MainActor
extension Renderer {

    // Name of the render pipeline
    static let pipelineLabel = "vAmiga Metal pipeline"

    // Part of the background image shown by the splash screen
    static let splashCutout = NSRect(x: 0.025, y: 0.025, width: 0.95, height: 0.95)

    // Processes all pending messages from the emulator
    func processMessages() {

        var msg = Message()
        let exception = ExceptionWrapper()
        while emu?.amiga.getMessage(&msg, exception: exception) == true {

            // A message that reports a failure comes with a description
            let failed = exception.fault != 0 || exception.what != ""
            parent.process(message: msg,
                           attachment: msg.str.map { String(cString: $0) } ?? "",
                           exception: failed ? exception : nil)
            if failed { exception.fault = 0; exception.what = "" }
        }
    }

    // Checks if a monitor option changes the visible texture area
    func affectsTextureRect(_ option: Opt) -> Bool {

        switch option {
        case .MON_CENTER, .MON_HCENTER, .MON_VCENTER, .MON_ZOOM, .MON_HZOOM, .MON_VZOOM:
            return true
        default:
            return false
        }
    }

    // Applies all machine-specific shader options
    func updateMachineShaderOptions() {

        updateShaderOption(.MON_FLICKER_FIXER, value: Int64(config.flickerFixer))
        updateShaderOption(.MON_FLICKER_JITTER, value: Int64(config.flickerJitter))
    }

    // Applies a shader option the shared renderer doesn't know about
    func updateMachineShaderOption(_ option: Opt, value: Int64) {

        switch option {

        case .MON_ENHANCER:
            ressourceManager.machineKernels.selectEnhancer(Int(value))
        case .MON_FLICKER_FIXER:
            shaderOptions.flickerFixer = Int32(value)
        case .MON_FLICKER_JITTER:
            shaderOptions.flickerJitter = Float(min(max(value, 0), 1000)) / 1000.0
        default:
            break
        }
    }

    // Called at the end of each draw cycle
    func didDraw() {

        if parent.statusBarIsDirty && frames % 4 == 0 {
            parent.refreshStatusBar()
        }
    }
}
