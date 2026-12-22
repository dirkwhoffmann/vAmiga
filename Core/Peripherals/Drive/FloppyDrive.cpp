// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "FloppyDrive.h"
#include "Amiga.h"
#include "FileSystems/Amiga/FSBootBlockImage.h"
#include "Codecs.h"
#include "DiskController.h"
#include "Media.h"
#include "MsgQueue.h"
#include "CmdQueue.h"
#include "OSDescriptors.h"
#include "utl/io.h"

namespace vamiga {

using namespace retro::vault;
using namespace amiga;

FloppyDrive::FloppyDrive(Amiga& ref, isize nr) : Drive(ref, nr)
{
    info.bind([this] { return cacheInfo(); } );
}

FloppyDrive&
FloppyDrive::operator= (const FloppyDrive& other) {

    auto clone = [&](std::unique_ptr<FloppyDisk> &disk, const std::unique_ptr<FloppyDisk> &other) {

        if (other) {
            if (disk == nullptr) disk = std::make_unique<FloppyDisk>();
            *disk = *other;
        } else {
            disk = nullptr;
        }
    };

    clone(disk, other.disk);
    clone(diskToInsert, other.diskToInsert);

    CLONE(config)

    CLONE(head)
    CLONE(motor)
    CLONE(switchCycle)
    CLONE(switchSpeed)
    CLONE(idCount)
    CLONE(idBit)
    CLONE(latestStepUp)
    CLONE(latestStepDown)
    CLONE(latestStep)
    CLONE(latestStepCompleted)
    CLONE(dskchange)
    CLONE(dsklen)
    CLONE(prb)
    CLONE(cylinderHistory)

    return *this;
}

void
FloppyDrive::_initialize()
{

}

void
FloppyDrive::_didReset(bool hard)
{
    if (hard) assert(diskToInsert == nullptr);
}

i64
FloppyDrive::getOption(Opt option) const
{
    switch (option) {

        case Opt::DRIVE_CONNECT:         return (i64)config.connected;
        case Opt::DRIVE_TYPE:            return (i64)config.type;
        case Opt::DRIVE_MECHANICS:       return (i64)config.mechanics;
        case Opt::DRIVE_RPM:             return (i64)config.rpm;
        case Opt::DRIVE_SWAP_DELAY:      return (i64)config.diskSwapDelay;
        case Opt::DRIVE_PAN:             return (i64)config.pan;
        case Opt::DRIVE_STEP_VOLUME:     return (i64)config.stepVolume;
        case Opt::DRIVE_POLL_VOLUME:     return (i64)config.pollVolume;
        case Opt::DRIVE_INSERT_VOLUME:   return (i64)config.insertVolume;
        case Opt::DRIVE_EJECT_VOLUME:    return (i64)config.ejectVolume;

        default:
            fatalError;
    }
}

void
FloppyDrive::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::DRIVE_CONNECT:

            return;

        case Opt::DRIVE_TYPE:

            if (!FloppyDriveTypeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, FloppyDriveTypeEnum::keyList());
            }
            return;

        case Opt::DRIVE_MECHANICS:

            if (!DriveMechanicsEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, DriveMechanicsEnum::keyList());
            }
            return;

        case Opt::DRIVE_RPM:
        case Opt::DRIVE_SWAP_DELAY:
        case Opt::DRIVE_PAN:
        case Opt::DRIVE_STEP_VOLUME:
        case Opt::DRIVE_POLL_VOLUME:
        case Opt::DRIVE_EJECT_VOLUME:
        case Opt::DRIVE_INSERT_VOLUME:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
FloppyDrive::setOption(Opt option, i64 value)
{
    switch (option) {

        case Opt::DRIVE_CONNECT:

            // We don't allow the internal drive to be disconnected (the CD32 has none)
            if (objid == 0 && value == false && !motherboard.isCD32()) return;

            // Connect or disconnect the drive
            config.connected = value;

            // Inform the GUI
            msgQueue.put(Msg::DRIVE_CONNECT, DriveMsg { i16(objid), i16(value), 0, 0 } );
            break;

        case Opt::DRIVE_TYPE:

            config.type = (FloppyDriveType)value;
            break;

        case Opt::DRIVE_MECHANICS:

            config.mechanics = (DriveMechanics)value;
            break;

        case Opt::DRIVE_RPM:

            config.rpm = (isize)value;
            break;

        case Opt::DRIVE_SWAP_DELAY:

            config.diskSwapDelay = (Cycle)value;
            break;

        case Opt::DRIVE_PAN:

            config.pan = (i16)value;
            break;

        case Opt::DRIVE_STEP_VOLUME:

            config.stepVolume = (u8)value;
            break;

        case Opt::DRIVE_POLL_VOLUME:

            config.pollVolume = (u8)value;
            break;

        case Opt::DRIVE_EJECT_VOLUME:

            config.ejectVolume = (u8)value;
            break;

        case Opt::DRIVE_INSERT_VOLUME:

            config.insertVolume = (u8)value;
            break;

        default:
            fatalError;
    }
}

Diameter
FloppyDrive::diameter() const
{
    switch(config.type) {

        case FloppyDriveType::DD_35:    return Diameter::INCH_35;
        case FloppyDriveType::HD_35:    return Diameter::INCH_35;
        case FloppyDriveType::DD_525:   return Diameter::INCH_525;

        default:
            fatalError;
    }
}

Density
FloppyDrive::density() const
{
    switch(config.type) {

        case FloppyDriveType::DD_35:    return Density::DD;
        case FloppyDriveType::HD_35:    return Density::HD;
        case FloppyDriveType::DD_525:   return Density::DD;

        default:
            fatalError;
    }
}

FloppyDriveInfo
FloppyDrive::cacheInfo() const
{
    FloppyDriveInfo info;

    info.nr = objid;
    info.head = head;
    info.isConnected = isConnected();
    info.hasDisk = hasDisk();
    info.hasModifiedDisk = hasModifiedDisk();
    info.hasUnmodifiedDisk = hasUnmodifiedDisk();
    info.hasProtectedDisk = hasProtectedDisk();
    info.hasUnprotectedDisk = hasUnprotectedDisk();
    info.motor = getMotor();
    info.writing = isWriting();

    return info;
}

void
FloppyDrive::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);

        os << std::endl;
        os << tab("Start delay");
        os << dec(AS_MSEC(getStartDelay())) << " msec" << std::endl;
        os << tab("Stop delay");
        os << dec(AS_MSEC(getStopDelay())) << " msec" << std::endl;
        os << tab("Step pulse delay");
        os << dec(AS_USEC(getStepPulseDelay())) << " usec" << std::endl;
        os << tab("Reverse step pulse delay");
        os << dec(AS_USEC(getRevStepPulseDelay())) << " usec" << std::endl;
        os << tab("Track to track delay");
        os << dec(AS_MSEC(getTrackToTrackDelay())) << " msec" << std::endl;
        os << tab("Head settle time");
        os << dec(AS_MSEC(getHeadSettleTime())) << " msec" << std::endl;
    }

    if (category == Category::State) {

        os << tab("Nr");
        os << dec(objid) << std::endl;
        os << tab("dskchange");
        os << dec(dskchange) << std::endl;
        os << tab("dsklen");
        os << dec(dsklen) << std::endl;
        os << tab("prb");
        os << hex(prb) << std::endl;
        os << tab("Drive head");
        os << dec(head.cylinder) << ":";
        os << dec(head.head) << ":";
        os << dec(head.offset) << std::endl;
        os << tab("Disk");
        os << bol(disk != nullptr) << std::endl;
        os << tab("Modified");
        os << bol(hasModifiedDisk()) << std::endl;
        os << tab("Id count");
        os << dec(idCount) << std::endl;
        os << tab("Id bit");
        os << dec(idBit) << std::endl;

        os << std::endl;
        os << tab("latestStepUp");
        os << dec(latestStepUp) << std::endl;
        os << tab("latestStepDown");
        os << dec(latestStepDown) << std::endl;
        os << tab("latestStep");
        os << dec(latestStep) << std::endl;
        os << tab("latestStepCompleted");
        os << dec(latestStepCompleted) << std::endl;
        os << tab("cylinderHistory");
        os << hex(cylinderHistory) << std::endl;

        os << std::endl;
        os << tab("motorSpeed()");
        os << motorSpeed() << std::endl;
        os << tab("getMotor()");
        os << bol(getMotor()) << std::endl;
        os << tab("motorSpeedingUp()");
        os << bol(motorSpeedingUp()) << std::endl;
        os << tab("motorAtFullSpeed()");
        os << bol(motorAtFullSpeed()) << std::endl;
        os << tab("motorSlowingDown()");
        os << bol(motorSlowingDown()) << std::endl;
        os << tab("motorStopped()");
        os << bol(motorStopped()) << std::endl;
        os << tab("readyToStepUp()");
        os << bol(readyToStepUp()) << std::endl;
        os << tab("readyToStepDown()");
        os << bol(readyToStepDown()) << std::endl;
    }

    if (category == Category::Disk) {

        if (hasDisk()) {

            disk->_dump(Category::State, os);

        } else {

            os << "No disk in drive" << std::endl;
        }
    }
}

void
FloppyDrive::operator << (SerChecker &worker)
{
    serialize(worker);

    if (hasDisk()) disk->serialize(worker);
    if (diskToInsert) diskToInsert->serialize(worker);
}

void
FloppyDrive::operator << (SerCounter &worker)
{
    serialize(worker);

    // Add the size of a boolean indicating whether a disk is inserted
    worker.count += sizeof(bool);

    if (hasDisk()) {

        auto diameter = disk->getDiameter();
        auto density = disk->getDensity();

        // Write the disk type
        worker << diameter << density;

        // Write the disk
        disk->serialize(worker);
    }
}

void
FloppyDrive::operator << (SerReader &worker)
{
    serialize(worker);

    // Check if the snapshot includes a disk
    bool diskInSnapshot; worker << diskInSnapshot;

    // If yes, recreate the disk
    if (diskInSnapshot) {

        Diameter type;
        Density density;

        // Read the disk type
        worker << type << density;

        // Recreate the disk
        disk = std::make_unique<FloppyDisk>(worker, type, density);

    } else {

        disk = nullptr;
    }
}

void
FloppyDrive::operator << (SerWriter &worker)
{
    serialize(worker);

    // Indicate whether this drive has a disk is inserted
    worker << hasDisk();

    if (hasDisk()) {

        // Write the disk type
        auto diameter = disk->getDiameter();
        auto density = disk->getDensity();
        worker << diameter << density;

        // Write the disk's state
        disk->serialize(worker);
    }
}

bool
FloppyDrive::isConnected() const
{
    return config.connected;
}

bool
FloppyDrive::hasDisk() const
{
    return disk != nullptr;
}

bool
FloppyDrive::hasModifiedDisk() const
{
    return hasDisk() ? disk->isModified() : false;
}

bool
FloppyDrive::hasProtectedDisk() const
{
    return hasDisk() ? disk->isWriteProtected() : false;
}

bool
FloppyDrive::getFlag(DiskFlags mask) const
{
    return disk ? disk->getFlag(mask) : false;
}

void
FloppyDrive::setFlag(DiskFlags mask, bool value)
{
    if (disk) disk->setFlag(mask, value);
}

void
FloppyDrive::setModificationFlag(bool value)
{
    if (disk) disk->setModified(value);
}

void
FloppyDrive::setProtectionFlag(bool value)
{
    if (disk) {

        if (value && !disk->isWriteProtected()) {

            disk->setWriteProtection(true);
            msgQueue.put(Msg::DISK_PROTECTED, true);
        }
        if (!value && disk->isWriteProtected()) {

            disk->setWriteProtection(false);
            msgQueue.put(Msg::DISK_PROTECTED, false);
        }
    }
}

isize
FloppyDrive::size() const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    return disk->size();
}

void
FloppyDrive::read(u8 *dst, isize offset, isize count) const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    disk->read(dst, offset, count);
}

void
FloppyDrive::write(const u8 *src, isize offset, isize count)
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    disk->write(src, offset, count);
}

isize
FloppyDrive::capacity() const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    return disk->capacity();
}

isize
FloppyDrive::bsize() const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    return disk->bsize();
}

void
FloppyDrive::readBlocks(u8 *dst, Range<isize> range) const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    disk->readBlocks(dst, range);
}

void
FloppyDrive::writeBlocks(const  u8 *src, Range<isize> range)
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    disk->writeBlocks(src, range);
}

isize
FloppyDrive::numCyls() const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    return disk->numCyls();
}

isize
FloppyDrive::numHeads() const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    return disk->numHeads();
}

isize
FloppyDrive::numSectors(isize t) const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    return disk->numSectors(t);
}

void
FloppyDrive::readTrack(u8 *dst, isize nr) const
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    disk->readTrack(dst, nr);
}

void
FloppyDrive::writeTrack(const u8 *src, isize nr)
{
    if (!disk) throw DeviceError(DeviceError::DSK_MISSING);
    disk->writeTrack(src, nr);
}

u32
FloppyDrive::getDriveId() const
{
    if (objid > 0) {
        
        // External floopy drives identify themselve as follows:
        //
        //     3.5" DD: 0xFFFFFFFF
        //     3.5" HD: 0xAAAAAAAA if an HD disk is inserted
        //              0xFFFFFFFF if no disk or a DD disk is inserted
        //     5.25"DD: 0x55555555
        
        switch(config.type) {
                
            case FloppyDriveType::DD_35:
                return 0xFFFFFFFF;
                
            case FloppyDriveType::HD_35:
                if (disk && disk->getDensity() == Density::HD) return 0xAAAAAAAA;
                return 0xFFFFFFFF;
                
            case FloppyDriveType::DD_525:
                return 0x55555555;
                
            default:
                fatalError;
        }
    }
    
    // The internal floppy drive identifies itself as 0x00000000
    return 0x00000000;
}

bool
FloppyDrive::idMode() const
{
    return motorStopped() || motorSpeedingUp();
}

bool
FloppyDrive::isWriting() const
{
    return motor && isSelected() && diskController.getState() == DriveDmaState::WRITE;
}

Cycle
FloppyDrive::getStartDelay() const
{
    switch (config.mechanics) {

        case DriveMechanics::NONE:    return 0;
        case DriveMechanics::A1010:   return MSEC(380);

        default:
            fatalError;
    }
}

Cycle
FloppyDrive::getStopDelay() const
{
    switch (config.mechanics) {

        case DriveMechanics::NONE:    return 0;
        case DriveMechanics::A1010:   return MSEC(80);

        default:
            fatalError;
    }
}

Cycle
FloppyDrive::getStepPulseDelay() const
{
    switch (config.mechanics) {

        case DriveMechanics::NONE:    return 0;
        case DriveMechanics::A1010:   return USEC(40);

        default:
            fatalError;
    }
}

Cycle
FloppyDrive::getRevStepPulseDelay() const
{
    switch (config.mechanics) {

        case DriveMechanics::NONE:    return 0;
        case DriveMechanics::A1010:   return USEC(40);

        default:
            fatalError;
    }
}

Cycle
FloppyDrive::getTrackToTrackDelay() const
{
    switch (config.mechanics) {

        case DriveMechanics::NONE:    return 0;
        case DriveMechanics::A1010:   return MSEC(3);

        default:
            fatalError;
    }
}

Cycle
FloppyDrive::getHeadSettleTime() const
{
    switch (config.mechanics) {

        case DriveMechanics::NONE:    return 0;
        case DriveMechanics::A1010:   return MSEC(9);

        default:
            fatalError;
    }
}

u8
FloppyDrive::driveStatusFlags() const
{
    u8 result = 0xFF;
    
    if (isConnected() && isSelected()) {

        // PA5: /DSKRDY
        if (idMode()) {
            if (idBit) result &= 0b11011111;
        } else if (hasDisk()) {
            if (motorAtFullSpeed() || motorSlowingDown()) result &= 0b11011111;
        }
        
        // PA4: /DSKTRACK0
        if (head.cylinder == 0) { result &= 0b11101111; }
        
        // PA3: /DSKPROT
        if (!hasUnprotectedDisk()) { result &= 0b11110111; }
        
        /* PA2: /DSKCHANGE
         * "Disk has been removed from the drive. The signal goes low whenever
         *  a disk is removed. It remains low until a disk is inserted AND a
         *  step pulse is received." [HRM]
         */
        if (!dskchange) result &= 0b11111011;
    }
    
    return result;
}

double
FloppyDrive::motorSpeed() const
{
    if (motor) {

        // Case 1: Motor speeds up

        auto startDelay = getStartDelay();
        if (startDelay == 0) return 100.0;

        Cycle elapsed = agnus.clock - switchCycle;
        return std::min(switchSpeed + 100.0 * (double(elapsed) / double(startDelay)), 100.0);

    } else {

        // Case 2: Motor slows down

        auto stopDelay = getStopDelay();
        if (stopDelay == 0) return 0.0;

        Cycle elapsed = agnus.clock - switchCycle;
        return std::max(switchSpeed - 100.0 * (double(elapsed) / double(stopDelay)), 0.0);
    }
}

void
FloppyDrive::setMotor(bool value)
{
    // Only proceed if motor state will change
    if (motor == value) return;
    
    // Switch motor state
    switchSpeed = motorSpeed();
    switchCycle = agnus.clock;
    motor = value;
    
    // Reset the identification bit counter if motor has been turned off
    idCount = 0;
    
    // Inform the GUI
    msgQueue.put(Msg::DRIVE_LED, DriveMsg { i16(objid), value, 0, 0 });
    msgQueue.put(Msg::DRIVE_MOTOR, DriveMsg { i16(objid), value, 0, 0 });

    logmsg(LOG_DSK, "Motor %s [%d]\n", motor ? "on" : "off", idCount);
}

bool
FloppyDrive::motorSpeedingUp() const
{
    return motor && motorSpeed() < 100.0;
}

bool
FloppyDrive::motorAtFullSpeed() const
{
    return motorSpeed() == 100.0;
}

bool
FloppyDrive::motorSlowingDown() const
{
    return !motor && motorSpeed() > 0.0;
}

bool
FloppyDrive::motorStopped() const
{
    return motorSpeed() == 0.0;
}

void
FloppyDrive::selectSide(HeadNr h)
{
    assert(h == 0 || h == 1);
    head.head = h;
}

u8
FloppyDrive::read8() const
{
    // Case 1: No disk is inserted
    if (!disk) return 0xFF;

    // Case 2: A step operation is in progress
    if (agnus.clock < latestStepCompleted) return u8(amiga.random() & 0x55);

    // Case 3: Normal operation
    return disk->read8(head.cylinder, head.head, head.offset);
}

u8
FloppyDrive::read8AndRotate()
{
    u8 result = read8();
    if (motor) rotate();
    return result;
}

u16
FloppyDrive::read16AndRotate()
{
    u8 byte1 = read8AndRotate();
    u8 byte2 = read8AndRotate();
    
    return HI_LO(byte1, byte2);
}

void
FloppyDrive::write8(u8 value)
{
    if (disk) {
        disk->write8(head.cylinder, head.head, head.offset, value);
    }
}

void
FloppyDrive::write8AndRotate(u8 value)
{
    write8(value);
    if (motor) rotate();
}

void
FloppyDrive::write16AndRotate(u16 value)
{
    write8AndRotate(HI_BYTE(value));
    write8AndRotate(LO_BYTE(value));
}

void
FloppyDrive::rotate()
{
    isize last = disk ? disk->track[head.track()].size() : 12668 * 8;

    head.offset += 8;

    if (head.offset >= last) {

        // Start over at the beginning of the current cylinder
        head.offset %= 8;

        // If this drive is selected, we emulate a falling edge on the flag pin
        // of CIA B. This causes the CIA to trigger the INDEX interrupt if the
        // corresponding enable bit is set.
        if (isSelected()) ciab.emulateFallingEdgeOnFlagPin();
    }
}

void
FloppyDrive::findSyncMark()
{
    isize length = disk ? disk->track[head.track()].size() / 8 : 0;

    for (isize i = 0; i < length; i++) {

        if (read8AndRotate() != 0x44) continue;
        if (read8AndRotate() != 0x89) continue;
        break;
    }

    logmsg(LOG_DSK, "Moving to SYNC mark at offset %td\n", head.offset);
}

bool
FloppyDrive::readyToStepUp() const
{
    // Check step delay
    if (agnus.clock - latestStep < getStepPulseDelay()) {

        if CONSTEXPR (DSK_CHECKSUM) logmsg(LOG_DEBUG, "Ignoring head step\n");
        return false;
    }

    // If the step direction reverses, some extra-time is needed (?)
    if (agnus.clock - latestStepDown < getRevStepPulseDelay()) {

        if CONSTEXPR (DSK_CHECKSUM) logmsg(LOG_DEBUG, "Ignoring reverse head step\n");
        return false;
    }

    return true;
}

bool
FloppyDrive::readyToStepDown() const
{
    // Check step delay
    if (agnus.clock - latestStep < getStepPulseDelay()) {

        if CONSTEXPR (DSK_CHECKSUM) logmsg(LOG_DEBUG, "Ignoring head step\n");
        return false;
    }

    // If the step direction reverses, some extra-time is needed (?)
    if (agnus.clock - latestStepUp < getRevStepPulseDelay()) {

        if CONSTEXPR (DSK_CHECKSUM) logmsg(LOG_DEBUG, "Ignoring reverse head step\n");
        return false;
    }

    return true;
}

void
FloppyDrive::step(isize dir)
{
    bool didStep = false;

    // Update the disk change signal
    if (hasDisk()) dskchange = true;

    if (dir) {

        // Only proceed if the last head step was a while ago
        if (!readyToStepDown()) return;

        // Move drive head outwards (towards the lower tracks)
        if (head.cylinder > 0) {

            head.cylinder--;
            didStep = true;
            recordCylinder(head.cylinder);

            // Determine when the step will be completed
            latestStepCompleted = agnus.clock + getTrackToTrackDelay() + getHeadSettleTime();

            // Remember the step cycle
            latestStep = latestStepDown = agnus.clock;
        }

        if CONSTEXPR (DSK_CHECKSUM) logmsg(LOG_DEBUG, "Stepping down to cylinder %td\n", head.cylinder);

    } else {

        // Only proceed if the last head step was a while ago
        if (!readyToStepUp()) return;

        // Move drive head inwards (towards the upper tracks)
        if (head.cylinder < 83) {

            head.cylinder++;
            didStep = true;
            recordCylinder(head.cylinder);

            // Determine when the step will be completed
            latestStepCompleted = agnus.clock + getTrackToTrackDelay() + getHeadSettleTime();

            // Remember the step cycle
            latestStep = latestStepUp = agnus.clock;
        }

        if CONSTEXPR (DSK_CHECKSUM) logmsg(LOG_DEBUG, "Stepping up to cylinder %td\n", head.cylinder);
    }
    
    if (didStep) {

        // Push drive head forward
        if CONSTEXPR (ALIGN_HEAD) head.offset = 0;

        // Notify the GUI
        if (pollsForDisk()) {

            msgQueue.put(Msg::DRIVE_POLL, DriveMsg {
                i16(objid), i16(head.cylinder), config.pollVolume, config.pan
            });

        } else {

            msgQueue.put(Msg::DRIVE_STEP, DriveMsg {
                i16(objid), i16(head.cylinder), config.stepVolume, config.pan
            });
        }
    }
}

void
FloppyDrive::recordCylinder(CylNr cylinder)
{
    cylinderHistory = (cylinderHistory & 0x00FF'FFFF'FFFF'FFFF) << 8 | cylinder;
}

bool
FloppyDrive::pollsForDisk() const
{
    // Disk polling is only performed if no disk is inserted
    if (hasDisk()) return false;

    /* Head polling is detected by analyzing the movement history that
     * has been recorded by recordCylinder(). A click is considered a polling
     * click if the cylinder sequence follows the scheme xx-yy-xx-yy-xx-yy.
     */
    return
    GET_BYTE(cylinderHistory, 0) == GET_BYTE(cylinderHistory, 2) &&
    GET_BYTE(cylinderHistory, 0) == GET_BYTE(cylinderHistory, 4) &&
    GET_BYTE(cylinderHistory, 1) == GET_BYTE(cylinderHistory, 3) &&
    GET_BYTE(cylinderHistory, 1) == GET_BYTE(cylinderHistory, 5) ;
    
    /*
    static constexpr u64 signature[4] = {

        // Kickstart 1.2 and 1.3
        0x010001000100,
        0x000100010001,

        // Kickstart 2.0
        0x020302030203,
        0x030203020302
    };

    u64 mask = 0xFFFFFFFF;
    for (isize i = 0; i < 4; i++) {
        if ((cylinderHistory & mask) == (signature[i] & mask)) return true;
    }

    return false;
    */
}

/*
FloppyDisk&
FloppyDrive::getDisk()
{
    if (disk) return disk;
    throw DeviceError(DeviceError::DSK_MISSING);
}
*/

bool
FloppyDrive::isInsertable(Diameter t, Density d) const
{
    logmsg(LOG_DSK,
          "isInsertable(%s, %s)\n", DiameterEnum::key(t), DensityEnum::key(d));
    
    switch (config.type) {
            
        case FloppyDriveType::DD_35:
            return t == Diameter::INCH_35 && d == Density::DD;
            
        case FloppyDriveType::HD_35:
            return t == Diameter::INCH_35;
            
        case FloppyDriveType::DD_525:
            return t == Diameter::INCH_525 && d == Density::DD;

        default:
            fatalError;
    }
}

bool
FloppyDrive::isInsertable(const FloppyDiskImage &file) const
{
    return isInsertable(file.getDiameter(), file.getDensity());
}

bool
FloppyDrive::isInsertable(const FloppyDisk &disk) const
{
    return isInsertable(disk.diameter, disk.density);
}

template <EventSlot s> void
FloppyDrive::ejectDisk(Cycle delay)
{
    logmsg(LOG_DSK, "ejectDisk <%ld> (%lld)\n", s, delay);
    
    // Schedule an ejection event
    agnus.scheduleRel <s> (delay, DCH_EJECT);
    
    // If there is no delay, service the event immediately
    if (delay == 0) serviceDiskChangeEvent <s> ();
}

void
FloppyDrive::ejectDisk(Cycle delay)
{
    logmsg(LOG_DSK, "ejectDisk(%lld)\n", delay);
    
    if (objid == 0) ejectDisk <SLOT_DC0> (delay);
    if (objid == 1) ejectDisk <SLOT_DC1> (delay);
    if (objid == 2) ejectDisk <SLOT_DC2> (delay);
    if (objid == 3) ejectDisk <SLOT_DC3> (delay);
}

template <EventSlot s> void
FloppyDrive::insertDisk(std::unique_ptr<FloppyDisk> disk, Cycle delay)
{
    assert(disk != nullptr);
    
    logmsg(LOG_DSK, "insertDisk <%ld> (%lld)\n", s, delay);

    // Only proceed if the provided disk is compatible with this drive
    if (!isInsertable(*disk)) throw DeviceError(DeviceError::DSK_INCOMPATIBLE);
    
    // Get ownership of the disk
    diskToInsert = std::move(disk);
    
    // Schedule an insertion event
    agnus.scheduleRel <s> (delay, DCH_INSERT);
    
    // If there is no delay, service the event immediately
    if (delay == 0) serviceDiskChangeEvent <s> ();
}

void
FloppyDrive::writeToFile(const fs::path& path) const
{
    if (!hasDisk()) throw DeviceError(DeviceError::DSK_MISSING);
    disk->writeToFile(path);
}

void
FloppyDrive::writeToFile(const fs::path& path, ImageFormat fmt) const
{
    if (!hasDisk()) throw DeviceError(DeviceError::DSK_MISSING);
    disk->writeToFile(path, fmt);
}

std::unique_ptr<FloppyDiskImage>
FloppyDrive::exportDisk(ImageFormat fmt) const
{
    switch (fmt) {

        case ImageFormat::ADF:  return Codec::makeADF(*this);
        case ImageFormat::EADF: return Codec::makeEADF(*this);
        case ImageFormat::IMG:  return Codec::makeIMG(*this);
        case ImageFormat::ST:   return Codec::makeST(*this);

        default:
            throw IOError(IOError::FILE_TYPE_UNSUPPORTED);
    }
}

void
FloppyDrive::catchFile(const fs::path &path)
{
    // Export the drive to an ADF
    auto adf = Codec::makeADF(*this);

    // Mount file system on top of the ADF
    auto vol = Volume(*adf);
    auto fs = FileSystem(vol);

    // Extract the file system
    // auto dev = make_unique<Device>(GeometryDescriptor(diameter(), density()));
    // auto fs = FileSystemFactory::fromFloppyDrive(*dev, *this);

    // Seek file
    auto blockNr = fs.trySeek(path);
    if (!blockNr.has_value()) throw FSError(FSError::FS_NOT_A_FILE, path.string());

    // Extract file
    Buffer<u8> buffer;
    auto &file = fs.fetch(*blockNr).mutate();
    file.extractData(buffer);

    // Parse hunks
    auto descr = ProgramUnitDescriptor(buffer);
    
    // Seek the code section and read the first instruction word
    auto offset = descr.seek(HUNK_CODE);
    if (!offset) throw CoreError(CoreError::HUNK_CORRUPTED);
    u16 instr = HI_LO(buffer[*offset + 8], buffer[*offset + 9]);
    
    // Replace the first instruction word by a software trap
    auto trap = cpu.debugger.swTraps.create(instr);
    buffer[*offset + 8] = HI_BYTE(trap);
    buffer[*offset + 9] = LO_BYTE(trap);
    
    // Write the modification back to the file system
    file.overwriteData(buffer);

    // Replace the old disk
    fs.flush();
    swapDisk(*adf);
}

void
FloppyDrive::insertDisk(std::unique_ptr<FloppyDisk> disk, Cycle delay)
{
    logmsg(LOG_DSK, "insertDisk(%lld)\n", delay);
    
    if (objid == 0) insertDisk <SLOT_DC0> (std::move(disk), delay);
    if (objid == 1) insertDisk <SLOT_DC1> (std::move(disk), delay);
    if (objid == 2) insertDisk <SLOT_DC2> (std::move(disk), delay);
    if (objid == 3) insertDisk <SLOT_DC3> (std::move(disk), delay);
}

void
FloppyDrive::insertNew(FSFormat dos, BootBlockId bb, string name, const fs::path &path)
{
    try {

        insertNewUnreported(dos, bb, name, path);

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Message { .type = Msg::DISK_INSERT, .drive = DriveMsg { i16(objid), 0, 0, 0 } },
                     "", std::current_exception());
        throw;
    }
}

void
FloppyDrive::insertNewUnreported(FSFormat dos, BootBlockId bb, string name, const fs::path &path)
{
    logmsg(LOG_DSK,
          "insertNew(%s, %s, %s, %s)\n",
          FSFormatEnum::key(dos), BootBlockIdEnum::key(bb), name.c_str(), path.string().c_str());


    // Create a suitable ADF
    auto adf = ADFFile(GeometryDescriptor(diameter(), density()));

    // Mount a file system on top of the ADF
    auto vol = Volume(adf);
    auto fs = FileSystem(vol);

    // Format the file system and name it
    fs.format(dos);
    fs.setName(FSName(name));

    // If a path is given, import files
    if (!path.empty()) fs.importer.import(path);

    // Create a file system and import the directory
    // auto dev = make_unique<Device>(GeometryDescriptor(diameter(), density()));
    // auto fs = FileSystemFactory::createLowLevel(*dev, diameter(), density(), dos, path);

    /* Make the volume bootable
     *
     * Only a formatted volume has boot blocks to write to -- format() leaves
     * an unformatted disk untouched, so asking for one here would walk into
     * makeBootable()'s own assertion about block 0 and 1.
     */
    if (dos != FSFormat::NODOS) fs.makeBootable(bb);

    // Check file system consistency
    if CONSTEXPR (FS_VERIFY) fs.doctor.xray(true, std::cout, false);

    // Force the ADF to update
    fs.flush();

    // Insert the ADF
    swapDisk(adf);

}

void
FloppyDrive::swapDisk(std::unique_ptr<FloppyDisk> disk)
{
    logmsg(LOG_DSK, "swapDisk()\n");
    
    // Only proceed if the provided disk is compatible with this drive
    if (!isInsertable(*disk)) throw DeviceError(DeviceError::DSK_INCOMPATIBLE);
    
    // Determine delay (in pause mode, we insert immediately)
    auto delay = isRunning() ? config.diskSwapDelay : 0;
    
    if (hasDisk()) {
        
        // Eject the old disk first
        ejectDisk();
        
    } else {
        
        // Insert the new disk immediately
        delay = 0;
    }
    
    // Insert the new disk with a delay
    insertDisk(std::move(disk), delay);
}

void
FloppyDrive::swapDisk(class FloppyDiskImage &file)
{
    swapDisk(std::make_unique<FloppyDisk>(file));
}

void
FloppyDrive::swapDisk(const fs::path &path)
{
    try {

        if (!fs::is_directory(path)) {

            auto file = FloppyDiskImage::make(path);
            swapDisk(*file);
            return;
        }

        try {

            insertNewUnreported(FSFormat::OFS, BootBlockId::AMIGADOS_13, path.filename().string(), path);

        }  catch (FSError &err) {

            if (err.fault() == FSError::FS_OUT_OF_SPACE) {

                err.set_msg(string("The directory is too large. ") +
                            string("The files do not fit onto a single ") +
                            DensityEnum::key(density()) + " disk.");
            }
            throw;
        }

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Message { .type = Msg::DISK_INSERT, .drive = DriveMsg { i16(objid), 0, 0, 0 } },
                     "", std::current_exception());
        throw;
    }
}

namespace {

/* The library only offers a path-based factory for FloppyDiskImage
 * (FloppyDiskImage::make(path)), which infers the format from the file
 * itself. There is no buffer-based equivalent, so we replicate the format
 * dispatch here for the in-memory case (e.g., disks dropped from the GUI or
 * inserted via the public API without going through the file system).
 */
unique_ptr<FloppyDiskImage>
makeFloppyDiskImage(const u8 *buf, isize len, ImageFormat fmt)
{
    switch (fmt) {

        case ImageFormat::ADF:  return make_unique<ADFFile>(buf, len);
        case ImageFormat::EADF: return make_unique<EADFFile>(buf, len);
        case ImageFormat::IMG:  return make_unique<IMGFile>(buf, len);
        case ImageFormat::ST:   return make_unique<STFile>(buf, len);
        case ImageFormat::DMS:  return make_unique<DMSFile>(buf, len);
        case ImageFormat::EXE:  return make_unique<EXEFile>(buf, len);
        case ImageFormat::D64:  return make_unique<D64File>(buf, len);

        default:
            break;
    }

    throw IOError(IOError::FILE_TYPE_UNSUPPORTED);
}

}

void
FloppyDrive::swapDisk(const u8 *buf, isize len, ImageFormat fmt)
{
    auto file = makeFloppyDiskImage(buf, len, fmt);
    swapDisk(*file);
}

void
FloppyDrive::insertImage(const class FloppyDiskImage& image, bool wp)
{
    swapDisk(std::make_unique<FloppyDisk>(image, wp));
}

template <EventSlot s> void
FloppyDrive::serviceDiskChangeEvent()
{
    // Check if we need to eject the current disk
    if (agnus.id[s] == DCH_EJECT || agnus.id[s] == DCH_INSERT) {
        
        if (disk) {
            
            // Flag disk change in CIAA::PA
            dskchange = false;
            
            // Get rid of the disk
            disk = nullptr;
            
            // Notify the GUI
            msgQueue.put(Msg::DISK_EJECT,
                         DriveMsg { i16(objid), 0, config.ejectVolume, config.pan });
        }
    }
    
    // Check if we need to insert a new disk
    if (agnus.id[s] == DCH_INSERT) {
        
        if (diskToInsert) {
            
            // Insert the new disk
            disk = std::move(diskToInsert);
            
            // Remove indeterminism by repositioning the drive head
            head.offset = 0;
            
            // Notify the GUI
            msgQueue.put(Msg::DISK_INSERT, DriveMsg {
                i16(objid), 0, config.insertVolume, config.pan
            });
        }
    }

    // Remove the event
    agnus.cancel <s> ();
}

void
FloppyDrive::processCommand(const Command &cmd)
{

    switch (cmd.type) {

        case Cmd::DSK_TOGGLE_WP:     toggleWriteProtection(); break;
        case Cmd::DSK_MODIFIED:      markDiskAsModified(); break;
        case Cmd::DSK_UNMODIFIED:    markDiskAsUnmodified(); break;

        default:
            fatalError;
    }
}

void
FloppyDrive::PRBdidChange(u8 oldValue, u8 newValue)
{
    // -----------------------------------------------------------------
    // | /MTR  | /SEL3 | /SEL2 | /SEL1 | /SEL0 | /SIDE |  DIR  | STEP  |
    // -----------------------------------------------------------------

    bool oldMtr = oldValue & 0x80;
    bool oldSel = oldValue & (0b1000 << objid);
    bool oldStep = oldValue & 0x01;

    bool newMtr = newValue & 0x80;
    bool newSel = newValue & (0b1000 << objid);
    bool newStep = newValue & 0x01;
    
    bool newDir = newValue & 0x02;
    
    // Store a copy of the new PRB value
    prb = newValue;
    
    //
    // Drive motor
    //

    // The motor state can only change on a falling edge on the select line
    if (FALLING_EDGE(oldSel, newSel)) {
        
        // Emulate the identification shift register
        idCount = (idCount + 1) % 32;
        idBit = GET_BIT(getDriveId(), 31 - idCount);
        
        // Drive motor logic from SAE / UAE
        if (!oldMtr || !newMtr) {
            switchMotorOn();
        } else if (oldMtr) {
            switchMotorOff();
        }
    }
    
    //
    // Drive head
    //
    
    // Move head if STEP goes high and drive was selected
    if (RISING_EDGE(oldStep, newStep) && !oldSel) step(newDir);
    
    // Evaluate the side selection bit
    selectSide((newValue & 0b100) ? 0 : 1);
}

string
FloppyDrive::readTrackBits(isize track)
{
    return hasDisk() ? disk->readTrackBits(track) : "";
}

}
