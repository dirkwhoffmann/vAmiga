// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import Carbon.HIToolbox

class ControlsSettingsViewController: SettingsViewController {

    // Tag of the button that is currently being recorded
    var recordedKey: Int?

    // Emulation keys
    @IBOutlet weak var left1: NSTextField!
    @IBOutlet weak var left1button: NSButton!
    @IBOutlet weak var right1: NSTextField!
    @IBOutlet weak var right1button: NSButton!
    @IBOutlet weak var up1: NSTextField!
    @IBOutlet weak var up1button: NSButton!
    @IBOutlet weak var down1: NSTextField!
    @IBOutlet weak var down1button: NSButton!
    @IBOutlet weak var fire1: NSTextField!
    @IBOutlet weak var fire1button: NSButton!

    @IBOutlet weak var left2: NSTextField!
    @IBOutlet weak var left2button: NSButton!
    @IBOutlet weak var right2: NSTextField!
    @IBOutlet weak var right2button: NSButton!
    @IBOutlet weak var up2: NSTextField!
    @IBOutlet weak var up2button: NSButton!
    @IBOutlet weak var down2: NSTextField!
    @IBOutlet weak var down2button: NSButton!
    @IBOutlet weak var fire2: NSTextField!
    @IBOutlet weak var fire2button: NSButton!

    @IBOutlet weak var mouseLeft: NSTextField!
    @IBOutlet weak var mouseLeftButton: NSButton!
    @IBOutlet weak var mouseMiddle: NSTextField!
    @IBOutlet weak var mouseMiddleButton: NSButton!
    @IBOutlet weak var mouseRight: NSTextField!
    @IBOutlet weak var mouseRightButton: NSButton!

    @IBOutlet weak var blue1: NSTextField!
    @IBOutlet weak var blue1button: NSButton!
    @IBOutlet weak var green1: NSTextField!
    @IBOutlet weak var green1button: NSButton!
    @IBOutlet weak var yellow1: NSTextField!
    @IBOutlet weak var yellow1button: NSButton!
    @IBOutlet weak var rewind1: NSTextField!
    @IBOutlet weak var rewind1button: NSButton!
    @IBOutlet weak var forward1: NSTextField!
    @IBOutlet weak var forward1button: NSButton!
    @IBOutlet weak var play1: NSTextField!
    @IBOutlet weak var play1button: NSButton!

    @IBOutlet weak var blue2: NSTextField!
    @IBOutlet weak var blue2button: NSButton!
    @IBOutlet weak var green2: NSTextField!
    @IBOutlet weak var green2button: NSButton!
    @IBOutlet weak var yellow2: NSTextField!
    @IBOutlet weak var yellow2button: NSButton!
    @IBOutlet weak var rewind2: NSTextField!
    @IBOutlet weak var rewind2button: NSButton!
    @IBOutlet weak var forward2: NSTextField!
    @IBOutlet weak var forward2button: NSButton!
    @IBOutlet weak var play2: NSTextField!
    @IBOutlet weak var play2button: NSButton!

    @IBOutlet weak var disconnectKeys: NSButton!
    @IBOutlet weak var amigaKeysCombEnable: NSButton!
    @IBOutlet weak var amigaKeysCombButton: NSPopUpButton!

    //
    // Methods from SettingsViewController
    //

    override func refresh() {

        super.refresh()
        
        // Mouse button keyset
        refreshKey(map: 0, dir: .PRESS_LEFT, button: mouseLeftButton, txt: mouseLeft)
        refreshKey(map: 0, dir: .PRESS_MIDDLE, button: mouseMiddleButton, txt: mouseMiddle)
        refreshKey(map: 0, dir: .PRESS_RIGHT, button: mouseRightButton, txt: mouseRight)

        // First joystick keyset
        refreshKey(map: 1, dir: .PULL_UP, button: up1button, txt: up1)
        refreshKey(map: 1, dir: .PULL_DOWN, button: down1button, txt: down1)
        refreshKey(map: 1, dir: .PULL_LEFT, button: left1button, txt: left1)
        refreshKey(map: 1, dir: .PULL_RIGHT, button: right1button, txt: right1)
        refreshKey(map: 1, dir: .PRESS_FIRE, button: fire1button, txt: fire1)

        // Second joystick keyset
        refreshKey(map: 2, dir: .PULL_UP, button: up2button, txt: up2)
        refreshKey(map: 2, dir: .PULL_DOWN, button: down2button, txt: down2)
        refreshKey(map: 2, dir: .PULL_LEFT, button: left2button, txt: left2)
        refreshKey(map: 2, dir: .PULL_RIGHT, button: right2button, txt: right2)
        refreshKey(map: 2, dir: .PRESS_FIRE, button: fire2button, txt: fire2)

        // Additional CD32 pad buttons (first keyset)
        refreshKey(map: 1, dir: .PRESS_FIRE2, button: blue1button, txt: blue1)
        refreshKey(map: 1, dir: .PRESS_GREEN, button: green1button, txt: green1)
        refreshKey(map: 1, dir: .PRESS_YELLOW, button: yellow1button, txt: yellow1)
        refreshKey(map: 1, dir: .PRESS_REWIND, button: rewind1button, txt: rewind1)
        refreshKey(map: 1, dir: .PRESS_FORWARD, button: forward1button, txt: forward1)
        refreshKey(map: 1, dir: .PRESS_PLAY, button: play1button, txt: play1)

        // Additional CD32 pad buttons (second keyset)
        refreshKey(map: 2, dir: .PRESS_FIRE2, button: blue2button, txt: blue2)
        refreshKey(map: 2, dir: .PRESS_GREEN, button: green2button, txt: green2)
        refreshKey(map: 2, dir: .PRESS_YELLOW, button: yellow2button, txt: yellow2)
        refreshKey(map: 2, dir: .PRESS_REWIND, button: rewind2button, txt: rewind2)
        refreshKey(map: 2, dir: .PRESS_FORWARD, button: forward2button, txt: forward2)
        refreshKey(map: 2, dir: .PRESS_PLAY, button: play2button, txt: play2)

        disconnectKeys.state = pref.disconnectJoyKeys ? .on : .off
        amigaKeysCombEnable.state = pref.amigaKeysCombEnable ? .on : .off
        amigaKeysCombButton.selectItem(withTag: pref.amigaKeysComb)
    }

    func refreshKey(map: Int, dir: GamePadAction, button: NSButton, txt: NSTextField) {

        var keyDesc = ""
        var keyCode = ""

        // Which MacKey is assigned to this joystick action?
        for (key, direction) in pref.keyMaps[map] where direction == dir.rawValue {

            keyCode = NSString(format: "%02X", key.keyCode) as String
            keyDesc = key.stringValue
            break
        }

        // Update text and button image
        if button.tag == recordedKey {

            button.title = ""
            button.image = NSImage(named: "recordKeyRed")
            button.imageScaling = .scaleAxesIndependently

        } else {

            button.image = NSImage(named: "recordKey")
            button.imageScaling = .scaleAxesIndependently
        }
        button.title = keyCode
        txt.stringValue = keyDesc
    }

    // Translates a button tag back to the related slot and gamepad action
    func gamePadAction(for tag: Int) -> (Int, GamePadAction) {

        switch tag {
        case 7...9:   return (0, GamePadAction(rawValue: tag)!)      // Mouse
        case 0...4:   return (1, GamePadAction(rawValue: tag)!)      // Joy 1
        case 10...14: return (2, GamePadAction(rawValue: tag - 10)!) // Joy 2
        case 100...199: return (1, GamePadAction(rawValue: tag - 100)!) // CD32 pad 1
        case 200...299: return (2, GamePadAction(rawValue: tag - 200)!) // CD32 pad 2
        default:      fatalError()
        }
    }
    
    //
    // Keyboard events
    //

    override func keyDown(with event: NSEvent) {

        if keyDown(with: MacKey(event: event)) {
            return
        }

        // The controller wasn't interested. Process it as usual
        interpretKeyEvents([event])
    }

    override func flagsChanged(with event: NSEvent) {

        switch Int(event.keyCode) {

        case kVK_Shift where event.modifierFlags.contains(.shift):
            keyDown(with: MacKey.shift)
        case kVK_RightShift where event.modifierFlags.contains(.shift):
            keyDown(with: MacKey.rightShift)
        case kVK_Option where event.modifierFlags.contains(.option):
            keyDown(with: MacKey.option)
        case kVK_RightOption where event.modifierFlags.contains(.option):
            keyDown(with: MacKey.rightOption)

        default:
            break
        }
    }

    @discardableResult
    func keyDown(with macKey: MacKey) -> Bool {

        // Only proceed if a recording sessing is in progress
        guard let key = recordedKey else { return false }

        // Record the key if it is not the ESC key
        if macKey != MacKey.escape {

            let (slot, action) = gamePadAction(for: key)
            gamePadManager?.gamePads[slot]!.bind(key: macKey, action: action)
        }

        recordedKey = nil
        refresh()
        return true
    }

    //
    // Action methods
    //

    @IBAction func recordKeyAction(_ sender: NSButton!) {

        recordedKey = sender.tag
        refresh()
    }

    @IBAction func deleteKeysetAction(_ sender: NSButton!) {

        assert(sender.tag >= 0 && sender.tag <= 2)

        pref.keyMaps[sender.tag] = [:]
        refresh()
    }

    @IBAction func disconnectKeysAction(_ sender: NSButton!) {

        pref.disconnectJoyKeys = (sender.state == .on)
        refresh()
    }

    @IBAction func amigaKeysCombEnableAction(_ sender: NSButton!) {

        pref.amigaKeysCombEnable = sender.state == .on
        refresh()
    }

    @IBAction func amigaKeysCombPopupAction(_ sender: NSButton!) {

        pref.amigaKeysComb = sender.selectedTag()
        refresh()
    }

    override func preset(tag: Int) {

        // Revert to standard settings
        EmulatorProxy.defaults.removeControlsUserDefaults()

        // Apply the new settings
        pref.applyControlsUserDefaults()
    }

    override func save() {

        pref.saveControlsUserDefaults()
    }
}
