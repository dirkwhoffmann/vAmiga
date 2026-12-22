// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "ControlPort.h"
#include "CIA.h"
#include "CmdQueue.h"
#include "Paula.h"
#include "utl/io.h"

namespace vamiga {

ControlPort::ControlPort(Amiga& ref, isize nr) : SubComponent(ref, nr)
{
    assert(nr >= 0 && nr <= 1);
    subComponents = std::vector<CoreComponent *> {

        &mouse,
        &joystick
    };

    info.bind([this] { return cacheInfo(); } );
}

ControlPortInfo
ControlPort::cacheInfo() const
{
    ControlPortInfo info;

    info.joydat = joydat();

    // Extract pin values from joydat value
    bool x0 = GET_BIT(info.joydat, 0);
    bool x1 = GET_BIT(info.joydat, 1);
    bool y0 = GET_BIT(info.joydat, 8);
    bool y1 = GET_BIT(info.joydat, 9);
    info.m0v = y0 ^ !y1;
    info.m0h = x0 ^ !x1;
    info.m1v = !y1;
    info.m1h = !x1;

    info.potgo = paula.potgo;
    info.potgor = paula.peekPOTGOR();
    info.potdat = (objid == 0) ? paula.peekPOTxDAT<0>() : paula.peekPOTxDAT<1>();
    
    return info;
}

void
ControlPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {
        
        os << tab("Control port");
        os << dec(objid) << std::endl;
        os << tab("Detected device type");
        os << ControlPortDeviceEnum::key(device) << std::endl;

        if (objid == 0) {

            os << tab("potCntX0") << dec(paula.potCntX0) << std::endl;
            os << tab("potCntY0") << dec(paula.potCntY0) << std::endl;
            os << tab("chargeX0") << flt(paula.chargeX0) << std::endl;
            os << tab("chargeY0") << flt(paula.chargeY0) << std::endl;
        }
        if (objid == 1) {

            os << tab("potCntX1") << dec(paula.potCntX1) << std::endl;
            os << tab("potCntY1") << dec(paula.potCntY1) << std::endl;
            os << tab("chargeX1") << flt(paula.chargeX1) << std::endl;
            os << tab("chargeY1") << flt(paula.chargeY1) << std::endl;
        }
        os << tab("Charge DX");
        os << flt(chargeDX) << std::endl;
        os << tab("Charge DY");
        os << flt(chargeDY) << std::endl;

        os << tab("Mouse X counter");
        os << dec(mouseCounterX) << std::endl;
        os << tab("Mouse Y counter");
        os << dec(mouseCounterY) << std::endl;
    }
}

void
ControlPort::updateMouseXY(i64 x, i64 y)
{
    // Compute the delta movement
    i64 dx = x - mouseX;
    i64 dy = y - mouseY;
    
    // Store the mouse position
    mouseX = x;
    mouseY = y;
    
    // Update the mouse position counters
    mouseCounterX += dx;
    mouseCounterY += dy;
}

u16
ControlPort::joydat() const
{
    // Compose the register bits
    u16 xxxxxx__xxxxxx__ = HI_LO(mouseCounterY & 0xFC, mouseCounterX & 0xFC);
    u16 ______xx______xx = 0;

    if (device == ControlPortDevice::MOUSE) {
        ______xx______xx = HI_LO(mouseCounterY & 0x03, mouseCounterX & 0x03);
    }
    if (hasJoystick()) {
        ______xx______xx = joystick.joydat();
    }
    return xxxxxx__xxxxxx__ | ______xx______xx;
}

void
ControlPort::pokeJOYTEST(u16 value)
{
    {   SYNCHRONIZED
        
        mouseCounterY &= 0b00000011;
        mouseCounterY |= HI_BYTE(value) & 0b11111100;
        
        mouseCounterX &= 0b00000011;
        mouseCounterX |= LO_BYTE(value) & 0b11111100;
    }
}

void
ControlPort::updatePins()
{
    // Pin 5 is controlled by POTGO, pin 6 is connected to CIA A
    u16 dat5 = isPort1() ? 0x0100 : 0x1000;
    u16 out5 = isPort1() ? 0x0200 : 0x2000;
    u8 mask6 = isPort1() ? 0x40 : 0x80;

    // Pins that are not driven by the Amiga are pulled up
    bool pin5 = !(paula.potgo & out5) || (paula.potgo & dat5);
    bool pin6 = !(ciaa.getDDRA() & mask6) || (ciaa.getPRA() & mask6);

    joystick.updatePins(pin5, pin6);
}

void
ControlPort::changePotgo(u16 &potgo) const
{
    if (device == ControlPortDevice::MOUSE) mouse.changePotgo(potgo);
    if (hasJoystick()) joystick.changePotgo(potgo);
}

void
ControlPort::changePra(u8 &pra) const
{
    if (device == ControlPortDevice::MOUSE) mouse.changePra(pra);
    if (hasJoystick()) joystick.changePra(pra);
}

void
ControlPort::processCommand(const Command &cmd)
{
    switch (cmd.type) {

        case Cmd::MOUSE_MOVE_ABS:    mouse.setXY(cmd.coord.x, cmd.coord.y); break;
        case Cmd::MOUSE_MOVE_REL:    mouse.setDxDy(cmd.coord.x, cmd.coord.y); break;
        case Cmd::MOUSE_BUTTON:      mouse.trigger(cmd.action.action); break;
        case Cmd::JOY_EVENT:         joystick.trigger(cmd.action.action); break;
        case Cmd::JOY_STATE:
        {
            auto unpack = [&](u32 shift) {

                auto bit = [&](u32 i) { return bool((cmd.joyState.state >> (shift + i)) & 1); };
                return std::array<bool, 5> { bit(0), bit(1), bit(2), bit(3), bit(4) };
            };
            joystick.trigger(unpack(0), unpack(8));
            break;
        }

        default:
            fatalError;
    }
}

}
