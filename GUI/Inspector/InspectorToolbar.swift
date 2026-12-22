// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

extension NSToolbarItem.Identifier {

    static let progress = NSToolbarItem.Identifier("Inspector.Progress")
    static let execution = NSToolbarItem.Identifier("Inspector.Execution")
    static let format = NSToolbarItem.Identifier("Inspector.Format")
}

/* Toolbar of an inspector window. The execution controls are on the left, the
 * beam position and the number format on the right. The window title is
 * hidden, because a compact toolbar places all items right of a visible title.
 */
@MainActor
class InspectorToolbar: NSToolbar, NSToolbarDelegate {

    var inspector: Inspector!
    var emu: EmulatorProxy! { return inspector.parent.emu }

    var progress: MyToolbarItem!
    var execution: MyToolbarItemGroup!
    var format: MyToolbarMenuItem!

    override init(identifier: NSToolbar.Identifier) {

        super.init(identifier: identifier)
        self.delegate = self
        self.allowsUserCustomization = false
        self.displayMode = .iconOnly
    }

    convenience init(inspector: Inspector) {

        self.init(identifier: "InspectorToolbar")
        self.inspector = inspector
    }

    func toolbarAllowedItemIdentifiers(_ toolbar: NSToolbar) -> [NSToolbarItem.Identifier] {

        return toolbarDefaultItemIdentifiers(toolbar)
    }

    func toolbarDefaultItemIdentifiers(_ toolbar: NSToolbar) -> [NSToolbarItem.Identifier] {

        // The space keeps macOS from merging the counter and the format button
        return [ .execution,
                 .flexibleSpace,
                 .progress,
                 .space,
                 .format ]
    }

    func toolbar(_ toolbar: NSToolbar,
                 itemForItemIdentifier itemIdentifier: NSToolbarItem.Identifier,
                 willBeInsertedIntoToolbar flag: Bool) -> NSToolbarItem? {

        switch itemIdentifier {

        case .progress:

            progress = MyToolbarItem(identifier: .progress,
                                     image: nil,
                                     action: nil,
                                     target: self,
                                     size: CGSize(width: 128, height: 26),
                                     label: "Progress")
            progress.button.toolTip = "Frame : Line : Cycle"
            return progress

        case .execution:

            let images: [Symbol] = [

                .pause,
                .stepInto,
                .stepOver,
                .stepLine,
                .stepFrame
            ]

            let actions: [Selector] = [

                #selector(pauseAction),
                #selector(stepIntoAction),
                #selector(stepOverAction),
                #selector(finishLineAction),
                #selector(finishFrameAction)
            ]

            execution = MyToolbarItemGroup(identifier: .execution,
                                           images: images,
                                           actions: actions,
                                           target: self,
                                           label: "Execution")
            execution.setToolTip("Step into", forSegment: 1)
            execution.setToolTip("Step over", forSegment: 2)
            execution.setToolTip("Finish line", forSegment: 3)
            execution.setToolTip("Finish frame", forSegment: 4)
            return execution

        case .format:

            let menuItems = [ (Symbol.bulletlist, "Hexadecimal", 0),
                              (Symbol.bulletlist, "Hexadecimal, zero padded", 1),
                              (Symbol.bulletlist, "Decimal", 2),
                              (Symbol.bulletlist, "Decimal, zero padded", 3) ]

            format = MyToolbarMenuItem(identifier: .format,
                                       menuItems: menuItems,
                                       image: .bulletlist,
                                       action: #selector(formatAction(_:)),
                                       target: self,
                                       label: "Format")
            format.button.toolTip = "Number format"
            return format

        default:
            return nil
        }
    }

    override func validateVisibleItems() {

        // Remove the text-only representations (shown in overflow menus)
        for item in items { item.menuFormRepresentation = nil }
    }

    func updateToolbar(full: Bool) {

        guard let inspector = inspector, let emu = inspector.parent.emu, progress != nil else { return }

        if full {

            progress.button.font = NSFont.monospacedSystemFont(ofSize: 14, weight: .regular)
            format.selectItem(withTag: inspector.format)
            format.button.image = Symbol.get(.bulletlist)

            let running = emu.running

            execution.setToolTip(running ? "Pause" : "Run", forSegment: 0)
            execution.setImage(Symbol.get(running ? .pause : .play), forSegment: 0)
            for segment in 1...4 { execution.setEnabled(!running, forSegment: segment) }
        }

        let frame = inspector.agnusInfo.frame
        let vpos = inspector.agnusInfo.vpos
        let hpos = inspector.agnusInfo.hpos

        var format = ""
        if inspector.hex {
            format = inspector.padding ? "%X:%03X:%03X" : "%X:%X:%X"
        } else {
            format = inspector.padding ? "%d:%03d:%03d" : "%d:%d:%d"
        }
        progress.button.title = String(format: format, frame, vpos, hpos)
    }

    //
    // Action methods
    //

    @objc private func pauseAction() {

        emu.running ? emu.pauseAsync() : try? emu.runAsync()
    }

    @objc private func stepIntoAction() {

        emu.stepInto()
    }

    @objc private func stepOverAction() {

        emu.stepOver()
    }

    @objc private func finishLineAction() {

        emu.finishLine()
    }

    @objc private func finishFrameAction() {

        emu.finishFrame()
    }

    @objc private func formatAction(_ sender: NSMenuItem) {

        inspector.format = sender.tag
    }
}

extension NSWindow {

    // Adds the toolbar without changing the size of the content view
    func addInspectorToolbar(_ toolbar: NSToolbar) {

        guard let size = contentView?.frame.size else { return }
        let top = frame.maxY

        // Choose the style first, or the window grows for a tall toolbar
        titleVisibility = .hidden
        toolbarStyle = .unifiedCompact
        self.toolbar = toolbar

        // Restore the content size and keep the title bar in place
        setContentSize(size)
        setFrameTopLeftPoint(NSPoint(x: frame.minX, y: top))
    }
}
