// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class EventInspector: Inspector {

    // Outlets
    @IBOutlet weak var evCpuProgress: NSTextField!
    @IBOutlet weak var evCpuProgress2: NSTextField!
    @IBOutlet weak var evDmaProgress: NSTextField!
    @IBOutlet weak var evDmaProgress2: NSTextField!
    @IBOutlet weak var evCiaAProgress: NSTextField!
    @IBOutlet weak var evCiaAProgress2: NSTextField!
    @IBOutlet weak var evCiaBProgress: NSTextField!
    @IBOutlet weak var evCiaBProgress2: NSTextField!

    @IBOutlet weak var evTableView: EventTableView!

    override var displayedPanel: Panel { return .events }

    override func refreshPanel(count: Int, full: Bool) {

        refreshEvents(count: count, full: full)
    }

    private func cacheEvents() {

        // eventInfo = emu.agnus.eventInfo
        agnusInfo = emu.paused ? emu.agnus.info : emu.agnus.cachedInfo
        // eventInfo = agnusInfo.eventInfo
    }

    func refreshEvents(count: Int = 0, full: Bool = false) {

        cacheEvents()

        evCpuProgress.integerValue = Int(agnusInfo.eventInfo.cpuClock)
        evCpuProgress2.integerValue = Int(agnusInfo.eventInfo.cpuCycles)
        evDmaProgress.integerValue = Int(agnusInfo.eventInfo.dmaClock)
        evDmaProgress2.integerValue = Int(agnusInfo.eventInfo.dmaClock / 8)
        evCiaAProgress.integerValue = Int(agnusInfo.eventInfo.ciaAClock)
        evCiaAProgress2.integerValue = Int(agnusInfo.eventInfo.ciaAClock / 40)
        evCiaBProgress.integerValue = Int(agnusInfo.eventInfo.ciaBClock)
        evCiaBProgress2.integerValue = Int(agnusInfo.eventInfo.ciaBClock / 40)

        evTableView.refresh(count: count, full: full)
    }
}
