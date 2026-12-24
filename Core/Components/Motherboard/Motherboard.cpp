// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Motherboard.h"
#include "Amiga.h"
#include "Emulator.h"
#include "utl/io.h"

namespace vamiga {

Motherboard::Motherboard(Amiga& ref) : SubComponent(ref)
{
    subComponents = std::vector<CoreComponent *> {

        &akiko,
        &batteryRam,
        &dmac,
        &fatGary,
        &gayle,
        &ramsey,
        &sdmac,
        &ide,
        &ata
    };
}

i64
Motherboard::getOption(Opt option) const
{
    switch (option) {

        case Opt::MOBO_MODEL:  return (i64)config.model;

        default:
            fatalError;
    }
}

void
Motherboard::checkOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::MOBO_MODEL:

            if (!isPoweredOff()) {
                throw CoreError(CoreError::OPT_LOCKED);
            }
            if (!MotherboardModelEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, MotherboardModelEnum::keyList());
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
Motherboard::setOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::MOBO_MODEL:

            config.model = MotherboardModel(value);
            mem.updateMemSrcTables();

            // Most models have an internal floppy drive
            if (hasInternalDrive() && !df0.getConfig().connected) df0.setOption(Opt::DRIVE_CONNECT, true);
            return;

        default:
            fatalError;
    }
}

void
Motherboard::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("Model");
        os << MotherboardModelEnum::help(config.model) << std::endl;
        os << tab("Fat Gary");
        os << (hasFatGary() ? "Yes" : "-") << std::endl;
        os << tab("Ramsey");
        os << (hasRamsey() ? RamseyRevisionEnum::help(ramseyRevision()) : "-") << std::endl;
        os << tab("SuperDMAC");
        os << (hasSdmac() ? SDMACRevisionEnum::help(sdmacRevision()) : "-") << std::endl;
        os << tab("IDE controller");
        os << (hasIde() ? "Yes" : "-") << std::endl;
        os << tab("Gayle");
        os << (hasGayle() ? "Yes" : "-") << std::endl;
        os << tab("Akiko");
        os << (hasAkiko() ? "Yes" : "-") << std::endl;
        os << tab("Battery-backed memory");
        os << (isCDTV() ? "Yes" : "-") << std::endl;
        os << tab("CDTV DMA controller");
        os << (isCDTV() ? "Yes" : "-") << std::endl;
        os << tab("Zorro III");
        os << (hasZorro3() ? "Yes" : "-") << std::endl;
    }
}

void
Motherboard::_didReset(bool hard)
{
    ovlLatch = true;
    updateDriveInfo();
}

void
Motherboard::_didLoad()
{
    updateDriveInfo();
}

void
Motherboard::_powerOff()
{
    updateDriveInfo();
}

bool
Motherboard::hasFatGary() const
{
    return config.model == MotherboardModel::A3000 || config.model == MotherboardModel::A4000;
}

bool
Motherboard::hasRamsey() const
{
    return config.model == MotherboardModel::A3000 || config.model == MotherboardModel::A4000;
}

bool
Motherboard::hasSdmac() const
{
    return config.model == MotherboardModel::A3000;
}

bool
Motherboard::hasIde() const
{
    return config.model == MotherboardModel::A4000;
}

bool
Motherboard::hasGayle() const
{
    return config.model == MotherboardModel::A600 || config.model == MotherboardModel::A1200;
}

bool
Motherboard::hasZorro3() const
{
    return config.model == MotherboardModel::A3000 || config.model == MotherboardModel::A4000;
}

RamseyRevision
Motherboard::ramseyRevision() const
{
    return config.model == MotherboardModel::A4000 ? RamseyRevision::REV07 : RamseyRevision::REV04;
}

SDMACRevision
Motherboard::sdmacRevision() const
{
    return SDMACRevision::REV04;
}

u8
Motherboard::peek8(u32 addr)
{
    // Reading the Gayle ID has a side effect
    if (hasGayleId()) return gayle.peekId8(addr);

    return spypeek8(addr);
}

u8
Motherboard::spypeek8(u32 addr) const
{
    if (hasGayleId()) return gayle.spypeekId8(addr);

    // Byte 3 of each group of four belongs to Ramsey, the others to Fat Gary
    if ((addr & 3) == 3) {
        return hasRamsey() ? ramsey.spypeek8(addr) : 0xFF;
    } else {
        return hasFatGary() ? fatGary.spypeek8(addr) : 0x7F;
    }
}

void
Motherboard::poke8(u32 addr, u8 value)
{
    // Gayle restarts its ID sequence on any write
    if (hasGayleId()) { gayle.pokeId8(addr, value); return; }

    // The registers are mapped into the lower half of the bank
    if ((addr & 0xFFFF) >= 0x8000) return;

    if ((addr & 3) == 3) {
        if (hasRamsey()) ramsey.poke8(addr, value);
    } else {
        if (hasFatGary()) fatGary.poke8(addr, value);
    }
}

bool
Motherboard::romOverlay() const
{
    // The CD32 uses port pin PA0 of CIA-A to mute the CD audio
    return isCD32() ? ovlLatch : ciaa.getPA() & 1;
}

void
Motherboard::willPokeCIAA()
{
    if (isCD32() && ovlLatch) {

        ovlLatch = false;
        mem.updateMemSrcTables();
    }
}

void
Motherboard::insertDisc(const fs::path &path)
{
    auto disc = std::make_shared<CdImage>(path);
    akiko.setDisc(disc);
    dmac.setDisc(disc);

    // Have the run-ahead instance recreated, so that it sees the change
    emulator.markAsDirty();

    updateDriveInfo();
    msgQueue.put(Msg::CD_INSERT);
}

void
Motherboard::ejectDisc()
{
    if (!getDisc()) return;

    akiko.setDisc(nullptr);
    dmac.setDisc(nullptr);
    emulator.markAsDirty();

    updateDriveInfo();
    msgQueue.put(Msg::CD_EJECT);
}

void
Motherboard::switchDisc(const fs::path &copy)
{
    auto disc = std::make_shared<CdImage>(copy);
    akiko.switchDisc(disc);
    dmac.switchDisc(disc);
}

CdDriveInfo
Motherboard::getDriveInfo() const
{
    auto result = driveInfo.backed();
    result.isConnected = hasCdDrive();
    return result;
}

void
Motherboard::updateDriveInfo()
{
    if (isRunAheadInstance()) return;

    auto old = driveInfo.value;
    auto &now = driveInfo.value;

    now.hasDisc = getDisc();
    now.led = (isCDTV() ? dmac.getDrive().getLED() : akiko.getDrive().getLED()) && isPoweredOn();
    now.state = isCDTV() ? dmac.pollDriveState() : akiko.pollDriveState();
    if (now.hasDisc && isPoweredOff()) now.state = CdDriveState::IDLE;

    auto active = now.hasDisc && now.state != CdDriveState::IDLE;
    auto pos = isCDTV() ? dmac.getDrive().getHead() : akiko.getDrive().getPosition();
    auto *track = active ? getDisc()->trackAt(pos) : nullptr;
    now.track = track ? track->number : 0;

    driveInfo.record();

    if (now.led != old.led || now.state != old.state || now.track != old.track) {
        msgQueue.put(Msg::CD_STATE, i64(now.state));
    }
}

void
Motherboard::playSector(const u8 *sector, double age, isize sectorsPerSecond, float vol1, float vol2)
{
    // Determine when the sector has reached the pickup and how long it takes
    auto pal = agnus.isPAL();
    auto cyclesPerLine = (pal ? 227.0 : 227.5) * double(DMA_CYCLES(1));
    auto start = double(agnus.clock) - age * cyclesPerLine;
    auto duration = double(pal ? 15625 : 15734) / double(sectorsPerSecond) * cyclesPerLine;

    audioPort.cdSampler.append(start, duration, sector, vol1, vol2);
}

bool
Motherboard::int2Line() const
{
    if (hasIde()) return ata.irqLine();
    if (hasGayle()) return gayle.ideIrqActive();
    if (hasSdmac()) return sdmac.irqLine();
    if (hasAkiko()) return akiko.irqLine();
    if (isCDTV()) return dmac.irqLine();

    return false;
}

void
Motherboard::updateAtaIrq()
{
    auto line = ata.irqLine();

    // Gayle latches the interrupt and decides on its own whether to raise it
    if (hasGayle()) { gayle.setIdeIrq(line); return; }

    // The A4000 IDE controller is wired to INT2 directly
    if (hasIde() && line) paula.raiseIrq(IrqSource::PORTS);
}

}
