// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------
/// @file

#pragma once

#include "ThreadTypes.h"
#include "Aliases.h"
#include "utl/abilities/Compressible.h"

namespace vamiga {

//
// Enumerations
//

/// Video standard.
enum class TV : long
{
    PAL,
    NTSC
};

struct TVEnum : utl::Reflectable<TVEnum, TV>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TV::NTSC);

    static const char *_key(TV value)
    {
        switch (value) {

            case TV::PAL:   return "PAL";
            case TV::NTSC:  return "NTSC";
        }
        return "???";
    }
    static const char *help(TV value)
    {
        switch (value) {

            case TV::PAL:   return "PAL Video Format";
            case TV::NTSC:  return "NTSC Video Format";
        }
        return "???";
    }
};

/// Display resolution.
enum class Resolution : long
{
    LORES,      // Lores mode
    HIRES,      // Hires mode
    SHRES       // SuperHires mode (ECS only)
};

struct ResolutionEnum : utl::Reflectable<ResolutionEnum, Resolution>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Resolution::SHRES);

    static const char *_key(Resolution value)
    {
        switch (value) {

            case Resolution::LORES:          return "LORES";
            case Resolution::HIRES:          return "HIRES";
            case Resolution::SHRES:          return "SHRES";
        }
        return "???";
    }
    static const char *help(Resolution value)
    {
        switch (value) {

            case Resolution::LORES:          return "Lores Graphics";
            case Resolution::HIRES:          return "Hires Graphics";
            case Resolution::SHRES:          return "Super-Hires Graphics";
        }
        return "???";
    }
};

/// When warp mode is entered automatically.
enum class Warp : long
{
    AUTO,
    NEVER,
    ALWAYS
};

struct WarpEnum : utl::Reflectable<WarpEnum, Warp>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Warp::ALWAYS);

    static const char *_key(Warp value)
    {
        switch (value) {

            case Warp::AUTO:     return "AUTO";
            case Warp::NEVER:    return "NEVER";
            case Warp::ALWAYS:   return "ALWAYS";
        }
        return "???";
    }
    static const char *help(Warp value)
    {
        return "";
    }
};

/// Motherboard of the emulated Amiga.
enum class Motherboard : long
{
    A500,       ///< Amiga 500
    A500P,      ///< Amiga 500+
    A600,       ///< Amiga 600
    A1000,      ///< Amiga 1000
    A2000A,     ///< Amiga 2000 (A1000-style address map)
    A2000B,     ///< Amiga 2000 (A500-style address map)
    A1200,      ///< Amiga 1200
    A3000,      ///< Amiga 3000
    A4000       ///< Amiga 4000
};

struct MotherboardEnum : utl::Reflectable<MotherboardEnum, Motherboard>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Motherboard::A4000);

    static const char *_key(Motherboard value)
    {
        switch (value) {

            case Motherboard::A500:    return "A500";
            case Motherboard::A500P:   return "A500P";
            case Motherboard::A600:    return "A600";
            case Motherboard::A1000:   return "A1000";
            case Motherboard::A2000A:  return "A2000A";
            case Motherboard::A2000B:  return "A2000B";
            case Motherboard::A1200:   return "A1200";
            case Motherboard::A3000:   return "A3000";
            case Motherboard::A4000:   return "A4000";
        }
        return "???";
    }
    static const char *help(Motherboard value)
    {
        switch (value) {

            case Motherboard::A500:    return "Amiga 500";
            case Motherboard::A500P:   return "Amiga 500+";
            case Motherboard::A600:    return "Amiga 600";
            case Motherboard::A1000:   return "Amiga 1000";
            case Motherboard::A2000A:  return "Amiga 2000 (revision A)";
            case Motherboard::A2000B:  return "Amiga 2000 (revision B)";
            case Motherboard::A1200:   return "Amiga 1200";
            case Motherboard::A3000:   return "Amiga 3000";
            case Motherboard::A4000:   return "Amiga 4000";
        }
        return "???";
    }
};

/// Predefined Amiga model.
enum class ModelPreset : long
{
    A500,       ///< Amiga 500
    A1000,      ///< Amiga 1000
    A2000,      ///< Amiga 2000
    A500P,      ///< Amiga 500+
    A600,       ///< Amiga 600
    A1200,      ///< Amiga 1200
    A3000,      ///< Amiga 3000
    A4000       ///< Amiga 4000
};

struct ModelPresetEnum : utl::Reflectable<ModelPresetEnum, ModelPreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ModelPreset::A4000);

    static const char *_key(ModelPreset value)
    {
        switch (value) {

            case ModelPreset::A500:   return "A500";
            case ModelPreset::A1000:  return "A1000";
            case ModelPreset::A2000:  return "A2000";
            case ModelPreset::A500P:  return "A500P";
            case ModelPreset::A600:   return "A600";
            case ModelPreset::A1200:  return "A1200";
            case ModelPreset::A3000:  return "A3000";
            case ModelPreset::A4000:  return "A4000";
        }
        return "???";
    }
    static const char *help(ModelPreset value)
    {
        switch (value) {

            case ModelPreset::A500:   return "Amiga 500";
            case ModelPreset::A1000:  return "Amiga 1000";
            case ModelPreset::A2000:  return "Amiga 2000";
            case ModelPreset::A500P:  return "Amiga 500+";
            case ModelPreset::A600:   return "Amiga 600";
            case ModelPreset::A1200:  return "Amiga 1200";
            case ModelPreset::A3000:  return "Amiga 3000";
            case ModelPreset::A4000:  return "Amiga 4000";
        }
        return "???";
    }
};

/// Predefined monitor.
enum class MonitorPreset : long
{
    TFT,        ///< Modern flat panel display
    CRT         ///< Cathode ray tube monitor
};

struct MonitorPresetEnum : utl::Reflectable<MonitorPresetEnum, MonitorPreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(MonitorPreset::CRT);

    static const char *_key(MonitorPreset value)
    {
        switch (value) {

            case MonitorPreset::TFT:  return "TFT";
            case MonitorPreset::CRT:  return "CRT";
        }
        return "???";
    }
    static const char *help(MonitorPreset value)
    {
        switch (value) {

            case MonitorPreset::TFT:  return "Flat panel display";
            case MonitorPreset::CRT:  return "Cathode ray tube monitor";
        }
        return "???";
    }
};

/// Predefined usage profile.
enum class ProfilePreset : long
{
    DEFAULT,        ///< Standard settings
    GAMING,         ///< Optimized for games
    PRODUCTIVITY    ///< Optimized for Workbench and applications
};

struct ProfilePresetEnum : utl::Reflectable<ProfilePresetEnum, ProfilePreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ProfilePreset::PRODUCTIVITY);

    static const char *_key(ProfilePreset value)
    {
        switch (value) {

            case ProfilePreset::DEFAULT:       return "DEFAULT";
            case ProfilePreset::GAMING:        return "GAMING";
            case ProfilePreset::PRODUCTIVITY:  return "PRODUCTIVITY";
        }
        return "???";
    }
    static const char *help(ProfilePreset value)
    {
        switch (value) {

            case ProfilePreset::DEFAULT:       return "Standard settings";
            case ProfilePreset::GAMING:        return "Optimized for games";
            case ProfilePreset::PRODUCTIVITY:  return "Optimized for Workbench and applications";
        }
        return "???";
    }
};

/// Custom chip register.
enum class Reg : long
{
    BLTDDAT,    DMACONR,    VPOSR,      VHPOSR,     DSKDATR,
    JOY0DAT,    JOY1DAT,    CLXDAT,     ADKCONR,    POT0DAT,
    POT1DAT,    POTGOR,     SERDATR,    DSKBYTR,    INTENAR,
    INTREQR,    DSKPTH,     DSKPTL,     DSKLEN,     DSKDAT,
    REFPTR,     VPOSW,      VHPOSW,     COPCON,     SERDAT,
    SERPER,     POTGO,      JOYTEST,    STREQU,     STRVBL,
    STRHOR,     STRLONG,    BLTCON0,    BLTCON1,    BLTAFWM,
    BLTALWM,    BLTCPTH,    BLTCPTL,    BLTBPTH,    BLTBPTL,
    BLTAPTH,    BLTAPTL,    BLTDPTH,    BLTDPTL,    BLTSIZE,
    BLTCON0L,   BLTSIZV,    BLTSIZH,    BLTCMOD,    BLTBMOD,
    BLTAMOD,    BLTDMOD,    REG_0x68,   REG_0x6A,   REG_0x6C,
    REG_0x6E,   BLTCDAT,    BLTBDAT,    BLTADAT,    REG_0x76,
    SPRHDAT,    BPLHDAT,    DENISEID,   DSKSYNC,    COP1LCH,
    COP1LCL,    COP2LCH,    COP2LCL,    COPJMP1,    COPJMP2,
    COPINS,     DIWSTRT,    DIWSTOP,    DDFSTRT,    DDFSTOP,
    DMACON,     CLXCON,     INTENA,     INTREQ,     ADKCON,
    AUD0LCH,    AUD0LCL,    AUD0LEN,    AUD0PER,    AUD0VOL,
    AUD0DAT,    REG_0xAC,   REG_0xAE,   AUD1LCH,    AUD1LCL,
    AUD1LEN,    AUD1PER,    AUD1VOL,    AUD1DAT,    REG_0xBC,
    REG_0xBE,   AUD2LCH,    AUD2LCL,    AUD2LEN,    AUD2PER,
    AUD2VOL,    AUD2DAT,    REG_0xCC,   REG_0xCE,   AUD3LCH,
    AUD3LCL,    AUD3LEN,    AUD3PER,    AUD3VOL,    AUD3DAT,
    REG_0xDC,   REG_0xDE,   BPL1PTH,    BPL1PTL,    BPL2PTH,
    BPL2PTL,    BPL3PTH,    BPL3PTL,    BPL4PTH,    BPL4PTL,
    BPL5PTH,    BPL5PTL,    BPL6PTH,    BPL6PTL,    BPL7PTH,
    BPL7PTL,    BPL8PTH,    BPL8PTL,    BPLCON0,    BPLCON1,
    BPLCON2,    BPLCON3,    BPL1MOD,    BPL2MOD,    BPLCON4,
    CLXCON2,    BPL1DAT,    BPL2DAT,    BPL3DAT,    BPL4DAT,
    BPL5DAT,    BPL6DAT,    BPL7DAT,    BPL8DAT,    SPR0PTH,
    SPR0PTL,    SPR1PTH,    SPR1PTL,    SPR2PTH,    SPR2PTL,
    SPR3PTH,    SPR3PTL,    SPR4PTH,    SPR4PTL,    SPR5PTH,
    SPR5PTL,    SPR6PTH,    SPR6PTL,    SPR7PTH,    SPR7PTL,
    SPR0POS,    SPR0CTL,    SPR0DATA,   SPR0DATB,   SPR1POS,
    SPR1CTL,    SPR1DATA,   SPR1DATB,   SPR2POS,    SPR2CTL,
    SPR2DATA,   SPR2DATB,   SPR3POS,    SPR3CTL,    SPR3DATA,
    SPR3DATB,   SPR4POS,    SPR4CTL,    SPR4DATA,   SPR4DATB,
    SPR5POS,    SPR5CTL,    SPR5DATA,   SPR5DATB,   SPR6POS,
    SPR6CTL,    SPR6DATA,   SPR6DATB,   SPR7POS,    SPR7CTL,
    SPR7DATA,   SPR7DATB,   COLOR00,    COLOR01,    COLOR02,
    COLOR03,    COLOR04,    COLOR05,    COLOR06,    COLOR07,
    COLOR08,    COLOR09,    COLOR10,    COLOR11,    COLOR12,
    COLOR13,    COLOR14,    COLOR15,    COLOR16,    COLOR17,
    COLOR18,    COLOR19,    COLOR20,    COLOR21,    COLOR22,
    COLOR23,    COLOR24,    COLOR25,    COLOR26,    COLOR27,
    COLOR28,    COLOR29,    COLOR30,    COLOR31,    HTOTAL,
    HSSTOP,     HBSTRT,     HBSTOP,     VTOTAL,     VSSTOP,
    VBSTRT,     VBSTOP,     REG_0x1D0,  REG_0x1D2,  REG_0x1D4,
    REG_0x1D6,  HHPOSW,     HHPOSR,     BEAMCON0,   HSSTRT,
    VSSTRT,     HCENTER,    DIWHIGH,    REG_0x1E6,  REG_0x1E8,
    REG_0x1EA,  REG_0x1EC,  REG_0x1EE,  REG_0x1F0,  REG_0x1F2,
    REG_0x1F4,  REG_0x1F6,  REG_0x1F8,  REG_0x1FA,  FMODE,
    NO_OP
};

static_assert(Reg::NO_OP == Reg(0x1FE >> 1));
struct RegEnum : utl::Reflectable<RegEnum, Reg>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Reg::NO_OP);

    static const char *_key(Reg value)
    {
        static const char *name[] = {

            "BLTDDAT",        "DMACONR",        "VPOSR",
            "VHPOSR",         "DSKDATR",        "JOY0DAT",
            "JOY1DAT",        "CLXDAT",         "ADKCONR",
            "POT0DAT",        "POT1DAT",        "POTGOR",
            "SERDATR",        "DSKBYTR",        "INTENAR",
            "INTREQR",        "DSKPTH",         "DSKPTL",
            "DSKLEN",         "DSKDAT",         "REFPTR",
            "VPOSW",          "VHPOSW",         "COPCON",
            "SERDAT",         "SERPER",         "POTGO",
            "JOYTEST",        "STREQU",         "STRVBL",
            "STRHOR",         "STRLONG",        "BLTCON0",
            "BLTCON1",        "BLTAFWM",        "BLTALWM",
            "BLTCPTH",        "BLTCPTL",        "BLTBPTH",
            "BLTBPTL",        "BLTAPTH",        "BLTAPTL",
            "BLTDPTH",        "BLTDPTL",        "BLTSIZE",
            "BLTCON0L (ECS)", "BLTSIZV (ECS)",  "BLTSIZH (ECS)",
            "BLTCMOD",        "BLTBMOD",        "BLTAMOD",
            "BLTDMOD",        "unused",         "unused",
            "unused",         "unused",         "BLTCDAT",
            "BLTBDAT",        "BLTADAT",        "unused",
            "SPRHDAT (ECS)",  "BPLHDAT (AGA)",  "DENISEID (ECS)",
            "DSKSYNC",        "COP1LCH",        "COP1LCL",
            "COP2LCH",        "COP2LCL",        "COPJMP1",
            "COPJMP2",        "COPINS",         "DIWSTRT",
            "DIWSTOP",        "DDFSTRT",        "DDFSTOP",
            "DMACON",         "CLXCON",         "INTENA",
            "INTREQ",         "ADKCON",         "AUD0PTH",
            "AUD0PTL",        "AUD0LEN",        "AUD0PER",
            "AUD0VOL",        "AUD0DAT",        "unused",
            "UNUSED",         "AUD1PTH",        "AUD1PTL",
            "AUD1LEN",        "AUD1PER",        "AUD1VOL",
            "AUD1DAT",        "unused",         "unused",
            "AUD2PTH",        "AUD2PTL",        "AUD2LEN",
            "AUD2PER",        "AUD2VOL",        "AUD2DAT",
            "unused",         "unused",         "AUD3PTH",
            "AUD3PTL",        "AUD3LEN",        "AUD3PER",
            "AUD3VOL",        "AUD3DAT",        "unused",
            "UNUSED",         "BPL1PTH",        "BPL1PTL",
            "BPL2PTH",        "BPL2PTL",        "BPL3PTH",
            "BPL3PTL",        "BPL4PTH",        "BPL4PTL",
            "BPL5PTH",        "BPL5PTL",        "BPL6PTH",
            "BPL6PTL",        "BPL7PTH (AGA)",  "BPL7PTL (AGA)",
            "BPL8PTH (AGA)",  "BPL8PTL (AGA)",  "BPLCON0",
            "BPLCON1",        "BPLCON2",        "BPLCON3 (ECS)",
            "BPL1MOD",        "BPL2MOD",        "BPLCON4 (AGA)",
            "CLXCON2 (AGA)",  "BPL1DAT",        "BPL2DAT",
            "BPL3DAT",        "BPL4DAT",        "BPL5DAT",
            "BPL6DAT",        "BPL7DAT (AGA)",  "BPL8DAT (AGA)",
            "SPR0PTH",        "SPR0PTL",        "SPR1PTH",
            "SPR1PTL",        "SPR2PTH",        "SPR2PTL",
            "SPR3PTH",        "SPR3PTL",        "SPR4PTH",
            "SPR4PTL",        "SPR5PTH",        "SPR5PTL",
            "SPR6PTH",        "SPR6PTL",        "SPR7PTH",
            "SPR7PTL",        "SPR0POS",        "SPR0CTL",
            "SPR0DATA",       "SPR0DATB",       "SPR1POS",
            "SPR1CTL",        "SPR1DATA",       "SPR1DATB",
            "SPR2POS",        "SPR2CTL",        "SPR2DATA",
            "SPR2DATB",       "SPR3POS",        "SPR3CTL",
            "SPR3DATA",       "SPR3DATB",       "SPR4POS",
            "SPR4CTL",        "SPR4DATA",       "SPR4DATB",
            "SPR5POS",        "SPR5CTL",        "SPR5DATA",
            "SPR5DATB",       "SPR6POS",        "SPR6CTL",
            "SPR6DATA",       "SPR6DATB",       "SPR7POS",
            "SPR7CTL",        "SPR7DATA",       "SPR7DATB",
            "COLOR00",        "COLOR01",        "COLOR02",
            "COLOR03",        "COLOR04",        "COLOR05",
            "COLOR06",        "COLOR07",        "COLOR08",
            "COLOR09",        "COLOR10",        "COLOR11",
            "COLOR12",        "COLOR13",        "COLOR14",
            "COLOR15",        "COLOR16",        "COLOR17",
            "COLOR18",        "COLOR19",        "COLOR20",
            "COLOR21",        "COLOR22",        "COLOR23",
            "COLOR24",        "COLOR25",        "COLOR26",
            "COLOR27",        "COLOR28",        "COLOR29",
            "COLOR30",        "COLOR31",        "HTOTAL (ECS)",
            "HSSTOP (ECS)",   "HBSTRT (ECS)",   "HBSTOP (ECS)",
            "VTOTAL (ECS)",   "VSSTOP (ECS)",   "VBSTRT (ECS)",
            "VBSTOP (ECS)",   "unused",         "unused",
            "unused",         "unused",         "HHPOSW (AGA)",
            "HHPOSR (AGA)",   "BEAMCON0 (ECS)", "HSSTRT (ECS)",
            "VSSTRT (ECS)",   "HCENTER (ECS)",  "DIWHIGH (ECS)",
            "unused",         "unused",         "unused",
            "unused",         "unused",         "unused",
            "unused",         "unused",         "unused",
            "unused",         "unused",         "FMODE (AGA)",
            "NO-OP"
        };

        return isValid(value) ? name[isize(value)] : "???";
    }
    static const char *help(Reg value)
    {
        return "";
    }
};


//
// Structures
//

/// Configuration options of the Amiga.
typedef struct
{
    //! Machine type (PAL or NTSC)
    TV type;

    //! Motherboard
    Motherboard motherboard;

    //! After a reset, the emulator runs in warp mode for this amout of seconds
    isize warpBoot;

    //! Warp mode
    Warp warpMode;

    //! Emulator speed in percent (100 is native speed)
    isize speedBoost;

    //! Vertical Synchronization
    bool vsync;

    //! Number of run-ahead frames (0 = run-ahead is disabled)
    isize runAhead;

}
AmigaConfig;

/// State of the Amiga (clock and frame counters).
typedef struct
{
    Cycle cpuClock;                         ///< CPU clock (in master cycles)
    Cycle dmaClock;                         ///< Agnus (DMA) clock (in master cycles)
    Cycle ciaAClock;                        ///< Clock of CIA A (in master cycles)
    Cycle ciaBClock;                        ///< Clock of CIA B (in master cycles)
    i64 frame;                              ///< Frame number
    isize vpos;                             ///< Vertical beam position
    isize hpos;                             ///< Horizontal beam position
}
AmigaInfo;


//
// Private data types
//

typedef u32 RunLoopFlags;               ///< Bit mask of RL flags

namespace RL
{
constexpr u32 STOP               = (1 << 0);  ///< Stop the emulator
constexpr u32 SOFTSTOP_REACHED   = (1 << 1);  ///< A soft stop (end of the current instruction or frame) has been reached
constexpr u32 EOL_REACHED        = (1 << 2);  ///< The end of a scanline has been reached
constexpr u32 EOF_REACHED        = (1 << 3);  ///< The end of a frame has been reached
constexpr u32 BREAKPOINT_REACHED = (1 << 4);  ///< A CPU breakpoint has been reached
constexpr u32 WATCHPOINT_REACHED = (1 << 5);  ///< A CPU watchpoint has been reached
constexpr u32 CATCHPOINT_REACHED = (1 << 6);  ///< A CPU catchpoint has been reached
constexpr u32 SWTRAP_REACHED     = (1 << 7);  ///< A software trap has been reached
constexpr u32 BEAMTRAP_REACHED   = (1 << 8);  ///< A beam trap has been reached
constexpr u32 COPPERBP_REACHED   = (1 << 9);  ///< A Copper breakpoint has been reached
constexpr u32 COPPERWP_REACHED   = (1 << 10);  ///< A Copper watchpoint has been reached
constexpr u32 AUTO_SNAPSHOT      = (1 << 11);  ///< An automatic snapshot is due
constexpr u32 USER_SNAPSHOT      = (1 << 12);  ///< A snapshot has been requested by the user
constexpr u32 SYNC_THREAD        = (1 << 13);  ///< The emulator thread needs to synchronize with the timer
};

}
