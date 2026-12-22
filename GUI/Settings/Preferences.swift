// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import Carbon.HIToolbox

/* This class stores all emulator settings that belong to the application level.
 * There is a single object of this class stored in the application delegate.
 * The object is shared among all emulator instances.
 *
 * See class "Configuration" for instance specific settings.
 */

public enum CaptureSource: Int {

    case visible = 0
    case entire = 1
}

@MainActor
class Preferences {
    
    //
    // General
    //

    // Fullscreen
    var keepAspectRatio = false
    var exitOnEsc = false

    // Misc
    var ejectWithoutAsking = false
    var closeWithoutAsking = false
    var pauseInBackground = false
    var preventSleepWhileRunning = false {
        didSet { (NSApp.delegate as? MyAppDelegate)?.updateSleepPrevention() }
    }

    //
    // Captures
    //

    // Snapshots
    var snapshotCompressor = Compressor.NONE
    var snapshotCompressorIntValue: Int {
        get { return Int(snapshotCompressor.rawValue) }
        set { snapshotCompressor = Compressor(rawValue: newValue) ?? snapshotCompressor }
    }
    var snapshotAutoDelete: Bool = true

    // Screenshots
    var screenshotFormat = NSBitmapImageRep.FileType.png
    var screenshotFormatIntValue: Int {
        get { return Int(screenshotFormat.rawValue) }
        set { screenshotFormat = NSBitmapImageRep.FileType(rawValue: UInt(newValue)) ?? screenshotFormat }
    }

    var screenshotSource = ScreenshotSource.emulator
    var screenshotSourceIntValue: Int {
        get { return Int(screenshotSource.rawValue) }
        set { screenshotSource = ScreenshotSource(rawValue: newValue) ?? screenshotSource }
    }
    var screenshotCutout = ScreenshotCutout.visible
    var screenshotCutoutIntValue: Int {
        get { return Int(screenshotCutout.rawValue) }
        set { screenshotCutout = ScreenshotCutout(rawValue: newValue) ?? screenshotCutout }
    }
    var screenshotWidth = 1200 {
        didSet {
            screenshotWidth = max(screenshotWidth, 0)
            screenshotWidth = min(screenshotWidth, TextureSize.merged.width)
        }
    }
    var screenshotHeight = 900 {
        didSet {
            screenshotHeight = max(screenshotHeight, 0)
            screenshotHeight = min(screenshotHeight, TextureSize.merged.height)
        }
    }

    //
    // Controls
    //
    
    // Emulation keys
    var keyMaps: [[MacKey: Int]] = [ [:], [:], [:] ]

    // Joystick
    var autofire: Bool! {
        didSet {
            for emu in myAppDelegate.proxies {
                emu?.setAsync(.JOY_AUTOFIRE, enable: autofire)
            }
        }
    }
    var autofireBursts: Bool! {
        didSet {
            for emu in myAppDelegate.proxies {
                emu?.setAsync(.JOY_AUTOFIRE_BURSTS, enable: autofireBursts)
            }
        }
    }
    var autofireBullets: Int! {
        didSet {
            for emu in myAppDelegate.proxies {
                emu?.setAsync(.JOY_AUTOFIRE_BULLETS, value: autofireBullets)
            }
        }
    }
    var autofireFrequency: Int! {
        didSet {
            autofireFrequency = autofireFrequency.clamped(4, 50)
            for emu in myAppDelegate.proxies {
                emu?.setAsync(.JOY_AUTOFIRE_DELAY, value: autofireFrequency)
            }
        }
    }

    // Keyboard
    var disconnectJoyKeys: Bool!
    var amigaKeysCombEnable: Bool!
    var amigaKeysComb: Int!

    // Mouse
    var mouseHotkey = 0 { didSet { applyMouseHotkey() } }
    var retainMouseByPressing: Bool!
    var retainMouseByClick: Bool!
    var retainMouseByDoubleClick: Bool!
    var releaseMouseByPressing: Bool!
    var releaseMouseByShaking: Bool!

    // The key which, together with Command, captures or releases the mouse
    var mouseHotkeyCharacter: String { return mouseHotkey == 1 ? "m" : "g" }
    var mouseHotkeyName: String { return "\u{2318}" + mouseHotkeyCharacter.uppercased() }

    // Assigns the hotkey to the menu item
    func applyMouseHotkey() {

        let action = #selector(MyController.grabMouseAction(_:))

        for menu in NSApp.mainMenu?.items.compactMap({ $0.submenu }) ?? [] {
            for item in menu.items where item.action == action {
                item.keyEquivalent = mouseHotkeyCharacter
            }
        }
    }
}
