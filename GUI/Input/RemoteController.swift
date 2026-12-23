// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* Remote control of the CDTV. The tags of the buttons tell what they do: A tag
 * below 128 is an Amiga key code, all others are listed in RemoteButton.Pad.
 *
 * The digits, Enter, and Escape are sent as ordinary keys. The direction pad
 * and the buttons A and B act as a joystick in port 2 or as a mouse in port 1.
 * The assignment of A and B is an assumption.
 */
@MainActor
class RemoteController: DialogController {

    @IBOutlet weak var modeSwitch: NSSegmentedControl!

    // Indicates if the direction pad acts as a mouse
    var mouseMode: Bool { modeSwitch.selectedSegment == 1 }

    // The function to call when the pressed button is released
    private var releaseAction: (() -> Void)?

    // Counts the pressed buttons (used to detect outdated release requests)
    private(set) var pressCount = 0

    // Moves the mouse as long as a direction is held down
    private var timer: Timer?
    private var direction = NSPoint.zero
    private var speed = 0.0

    // Indicates if the window has been opened and not been closed yet
    private(set) var isOpen = false

    override func dialogWillShow() {

        super.dialogWillShow()

        // Leave the keyboard focus in the emulator window
        if let panel = window as? NSPanel {
            panel.becomesKeyOnlyIfNeeded = true
            panel.isFloatingPanel = true
        }
    }

    override func dialogDidShow() {

        super.dialogDidShow()
        isOpen = true
    }

    func closeIfOpen() {

        if isOpen { close() }
    }

    override func windowWillClose(_ notification: Notification) {

        isOpen = false
        release()
        super.windowWillClose(notification)
    }

    func press(tag: Int) {

        // There is a single mouse pointer. Hence, only one button can be down.
        release()
        pressCount += 1

        guard let emu = parent.emu, emu.running else { return }

        if let button = RemoteButton.Pad(rawValue: tag) {
            mouseMode ? pressMouse(button, emu: emu) : pressJoystick(button, emu: emu)
        } else {
            emu.keyboard.press(tag)
            releaseAction = { emu.keyboard.release(tag) }
        }
    }

    func release() {

        timer?.invalidate()
        timer = nil

        releaseAction?()
        releaseAction = nil
    }

    private func pressJoystick(_ button: RemoteButton.Pad, emu: EmulatorProxy) {

        guard let joystick = emu.controlPort2.joystick else { return }

        let actions: (GamePadAction, GamePadAction)

        switch button {
        case .up: actions = (.PULL_UP, .RELEASE_Y)
        case .down: actions = (.PULL_DOWN, .RELEASE_Y)
        case .left: actions = (.PULL_LEFT, .RELEASE_X)
        case .right: actions = (.PULL_RIGHT, .RELEASE_X)
        case .a: actions = (.PRESS_FIRE, .RELEASE_FIRE)
        case .b: actions = (.PRESS_FIRE2, .RELEASE_FIRE2)
        }

        joystick.trigger(actions.0)
        releaseAction = { joystick.trigger(actions.1) }
    }

    private func pressMouse(_ button: RemoteButton.Pad, emu: EmulatorProxy) {

        guard let mouse = emu.controlPort1.mouse else { return }

        switch button {
        case .up: startMoving(direction: NSPoint(x: 0, y: -1))
        case .down: startMoving(direction: NSPoint(x: 0, y: 1))
        case .left: startMoving(direction: NSPoint(x: -1, y: 0))
        case .right: startMoving(direction: NSPoint(x: 1, y: 0))

        case .a:
            mouse.trigger(.PRESS_LEFT)
            releaseAction = { mouse.trigger(.RELEASE_LEFT) }

        case .b:
            mouse.trigger(.PRESS_RIGHT)
            releaseAction = { mouse.trigger(.RELEASE_RIGHT) }
        }
    }

    // Moves the mouse until the button is released. The speed increases over time.
    private func startMoving(direction: NSPoint) {

        self.direction = direction
        speed = 2.0
        moveMouse()

        let timer = Timer(timeInterval: 0.02, target: self, selector: #selector(moveMouse),
                          userInfo: nil, repeats: true)
        RunLoop.main.add(timer, forMode: .common)
        self.timer = timer
    }

    @objc private func moveMouse() {

        parent.emu?.controlPort1.mouse.setDxDy(NSPoint(x: speed * direction.x, y: speed * direction.y))
        speed = min(speed + 0.2, 8.0)
    }
}

/* Button of the remote control. In contrast to a standard button, it reports
 * when it is pressed and when it is released.
 */
@MainActor
class RemoteButton: NSButton {

    // Tags of the direction pad and the two buttons
    enum Pad: Int {

        case up = 200
        case down = 201
        case left = 202
        case right = 203
        case a = 204
        case b = 205
    }

    // A tap may be shorter than a frame. Buttons are held down for this time at least.
    static let minimumTime = 0.06

    private var pressTime = 0.0

    private var controller: RemoteController? { window?.delegate as? RemoteController }

    // React to the first click, even if the window has no keyboard focus
    override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }

    override func mouseDown(with event: NSEvent) {

        pressTime = event.timestamp
        highlight(true)
        controller?.press(tag: tag)
    }

    override func mouseUp(with event: NSEvent) {

        highlight(false)

        let remaining = RemoteButton.minimumTime - (event.timestamp - pressTime)
        if remaining <= 0 { controller?.release(); return }

        // Pressing any button in the meantime releases this one, too
        guard let controller = controller else { return }
        let nr = controller.pressCount
        DispatchQueue.main.asyncAfter(deadline: .now() + remaining) {
            if controller.pressCount == nr { controller.release() }
        }
    }
}

/* Switches between the joystick and the mouse. The class makes sure that the
 * switch reacts to the first click, too.
 */
@MainActor
class RemoteSwitch: NSSegmentedControl {

    override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }
}
