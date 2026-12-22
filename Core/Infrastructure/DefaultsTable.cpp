// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "Defaults.h"
#include "Amiga.h"
#include "utl/io.h"
#include "utl/support.h"

namespace vamiga {

void
Defaults::registerFallbacks()
{
    registerFallback(Opt::HOST_REFRESH_RATE,         60);
    registerFallback(Opt::HOST_SAMPLE_RATE,          0);
    registerFallback(Opt::HOST_TEX_FORMAT,           (i64)TexFormat::RGBA);
    registerFallback(Opt::HOST_FRAMEBUF_WIDTH,       0);
    registerFallback(Opt::HOST_FRAMEBUF_HEIGHT,      0);

    registerFallback(Opt::AMIGA_VIDEO_FORMAT,        (i64)TV::PAL);
    registerFallback(Opt::AMIGA_WARP_BOOT,           0);
    registerFallback(Opt::AMIGA_WARP_MODE,           (i64)Warp::NEVER);
    registerFallback(Opt::AMIGA_VSYNC,               false);
    registerFallback(Opt::AMIGA_SPEED_BOOST,         100);
    registerFallback(Opt::AMIGA_RUN_AHEAD,           0);


    registerFallback(Opt::AGNUS_REVISION,            (i64)AgnusRevision::ECS_1MB);
    registerFallback(Opt::AGNUS_PTR_DROPS,           true);

    registerFallback(Opt::DENISE_REVISION,           (i64)DeniseRev::OCS);
    registerFallback(Opt::DENISE_VIEWPORT_TRACKING,  true);
    registerFallback(Opt::DENISE_FRAME_SKIPPING,     16);

    registerFallback(Opt::MON_PALETTE,               (i64)Palette::COLOR);
    registerFallback(Opt::MON_GAMMA_IN,              280);
    registerFallback(Opt::MON_GAMMA_OUT,             220);
    registerFallback(Opt::MON_BRIGHTNESS,            50);
    registerFallback(Opt::MON_BRIGHTNESS,            50);
    registerFallback(Opt::MON_CONTRAST,              100);
    registerFallback(Opt::MON_SATURATION,            50);
    registerFallback(Opt::MON_CENTER,                (i64)Center::AUTO);
    registerFallback(Opt::MON_HCENTER,               600);
    registerFallback(Opt::MON_VCENTER,               470);
    registerFallback(Opt::MON_ZOOM,                  (i64)Zoom::WIDE);
    registerFallback(Opt::MON_HZOOM,                 1000);
    registerFallback(Opt::MON_VZOOM,                 270);
    registerFallback(Opt::MON_ENHANCER,              (i64)Upscaler::NONE);
    registerFallback(Opt::MON_UPSCALER,              (i64)Upscaler::NONE);
    registerFallback(Opt::MON_BLUR,                  true);
    registerFallback(Opt::MON_BLUR_RADIUS,           0);
    registerFallback(Opt::MON_BLOOM,                 false);
    registerFallback(Opt::MON_BLOOM_RADIUS,          200);
    registerFallback(Opt::MON_BLOOM_BRIGHTNESS,      200);
    registerFallback(Opt::MON_BLOOM_WEIGHT,          100);
    registerFallback(Opt::MON_DOTMASK,               (i64)Dotmask::NONE);
    registerFallback(Opt::MON_DOTMASK_BRIGHTNESS,    550);
    registerFallback(Opt::MON_SCANLINES,             (i64)Scanlines::NONE);
    registerFallback(Opt::MON_SCANLINE_BRIGHTNESS,   550);
    registerFallback(Opt::MON_SCANLINE_WEIGHT,       110);
    registerFallback(Opt::MON_DISALIGNMENT,          0);
    registerFallback(Opt::MON_DISALIGNMENT_H,        250);
    registerFallback(Opt::MON_DISALIGNMENT_V,        250);
    registerFallback(Opt::MON_FLICKER_FIXER,         false);
    registerFallback(Opt::MON_FLICKER_JITTER,        250);

    registerFallback(Opt::XRAY_MODE,                 (i64)XRayMode::NONE);
    registerFallback(Opt::XRAY_OVERLAY,              false);
    registerFallback(Opt::XRAY_OVERLAY_STYLE,        (i64)DmaDisplayMode::FG_LAYER);
    registerFallback(Opt::XRAY_OVERLAY_OPACITY,      50);
    registerFallback(Opt::XRAY_DMA_CHANNEL0,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL1,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL2,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL3,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL4,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL5,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL6,         false);
    registerFallback(Opt::XRAY_DMA_CHANNEL7,         true);
    registerFallback(Opt::XRAY_COLOR0,               0xFFFF0000);
    registerFallback(Opt::XRAY_COLOR1,               0xFFCC0000);
    registerFallback(Opt::XRAY_COLOR2,               0x00FF0000);
    registerFallback(Opt::XRAY_COLOR3,               0xFF00FF00);
    registerFallback(Opt::XRAY_COLOR4,               0x0088FF00);
    registerFallback(Opt::XRAY_COLOR5,               0x00FFFF00);
    registerFallback(Opt::XRAY_COLOR6,               0xFFFFFF00);
    registerFallback(Opt::XRAY_COLOR7,               0xFF000000);
    registerFallback(Opt::XRAY_COLOR8,               0xFFFF00FF);
    registerFallback(Opt::XRAY_COLOR9,               0xFF00FFFF);
    registerFallback(Opt::XRAY_COMPOSITOR,           (i64)XRayCompositor::CPU);

    registerFallback(Opt::LA_CONNECT,                false);
    registerFallback(Opt::LA_PROBE0,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_PROBE1,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_PROBE2,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_PROBE3,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_ADDR0,                  0);
    registerFallback(Opt::LA_ADDR1,                  0);
    registerFallback(Opt::LA_ADDR2,                  0);
    registerFallback(Opt::LA_ADDR3,                  0);

    registerFallback(Opt::VID_WHITE_NOISE,           true);

    registerFallback(Opt::CPU_REVISION,              (i64)CPURev::M68000);
    registerFallback(Opt::CPU_COPROCESSOR,           (i64)Copro::NONE);
    registerFallback(Opt::CPU_DASM_REVISION,         (i64)CPURev::M68000);
    registerFallback(Opt::CPU_DASM_SYNTAX,           (i64)DasmSyntax::MOIRA);
    registerFallback(Opt::CPU_DASM_NUMBERS,          (i64)DasmNumbers::HEX);
    registerFallback(Opt::CPU_OVERCLOCKING,          0);
    registerFallback(Opt::CPU_RESET_VAL,             0);
    registerFallback(Opt::CPU_START_DELAY,           30);
    
    registerFallback(Opt::RTC_MODEL,                 (i64)RTCRevision::OKI);

    registerFallback(Opt::MOBO_MODEL,                (i64)MotherboardModel::A2000B);

    registerFallback(Opt::MEM_CHIP_RAM,              512);
    registerFallback(Opt::MEM_SLOW_RAM,              512);
    registerFallback(Opt::MEM_FAST_RAM,              0);
    registerFallback(Opt::MEM_MOBO_RAM,              0);
    registerFallback(Opt::MEM_Z3_RAM,                0);
    registerFallback(Opt::MEM_EXT_START,             0xE0);
    registerFallback(Opt::MEM_SLOW_RAM_DELAY,        true);
    registerFallback(Opt::MEM_SLOW_RAM_MIRROR,       true);
    registerFallback(Opt::MEM_UNMAPPING_TYPE,        (i64)UnmappedMemory::FLOATING);
    registerFallback(Opt::MEM_RAM_INIT_PATTERN,      (i64)RamInitPattern::ALL_ZEROES);
    registerFallback(Opt::MEM_SAVE_ROMS,             true);

    registerFallback(Opt::DC_SPEED,                  1);
    registerFallback(Opt::DC_LOCK_DSKSYNC,           false);
    registerFallback(Opt::DC_AUTO_DSKSYNC,           false);

    registerFallback(Opt::DRIVE_CONNECT,             true,                   { 0, 1 });
    registerFallback(Opt::DRIVE_CONNECT,             false,                  { 2, 3 });
    registerFallback(Opt::DRIVE_TYPE,                (i64)FloppyDriveType::DD_35, { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_MECHANICS,           (i64)DriveMechanics::A1010, { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_RPM,                 300,                    { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_SWAP_DELAY,          SEC(1.8),               { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_PAN,                 100,                    { 0, 2 });
    registerFallback(Opt::DRIVE_PAN,                 300,                    { 1, 3 });
    registerFallback(Opt::DRIVE_STEP_VOLUME,         50,                     { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_POLL_VOLUME,         0,                      { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_INSERT_VOLUME,       50,                     { 0, 1, 2, 3 });
    registerFallback(Opt::DRIVE_EJECT_VOLUME,        50,                     { 0, 1, 2, 3 });
    registerFallback(Opt::HDC_CONNECT,               false,                  { 0, 1, 2, 3 });
    registerFallback(Opt::HDC_MB_LIMIT,              16384,                  { 0, 1, 2, 3 });
    registerFallback(Opt::HDC_TYPE,                  (i64)HdcType::ZORRO,    { 0, 1, 2, 3 });
    registerFallback(Opt::HDC_RDB_EMULATION,         true,                   { 0, 1, 2, 3 });
    registerFallback(Opt::HDR_TYPE,                  (i64)HardDriveType::GENERIC, { 0, 1, 2, 3 });
    registerFallback(Opt::HDR_WRITE_THROUGH,         (i64)WriteThroughMode::NEVER, { 0, 1, 2, 3 });
    registerFallback(Opt::HDR_SNAPSHOT,              true,                   { 0, 1, 2, 3 });
    registerFallback(Opt::HDR_MEM_LIMIT,             256,                    { 0, 1, 2, 3 });
    registerFallback(Opt::HDR_PAN,                   300,                    { 0, 2 });
    registerFallback(Opt::HDR_PAN,                   100,                    { 1, 3 });
    registerFallback(Opt::HDR_STEP_VOLUME,           50,                     { 0, 1, 2, 3 });

    registerFallback(Opt::SER_DEVICE,                 (i64)SerialPortDevice::NONE);
    registerFallback(Opt::SER_VERBOSE,                0);
    registerFallback(Opt::SER_HANDSHAKE,              0);

    registerFallback(Opt::DENISE_HIDDEN_BITPLANES,    0);
    registerFallback(Opt::DENISE_HIDDEN_SPRITES,      0);
    registerFallback(Opt::DENISE_HIDDEN_LAYERS,       0);
    registerFallback(Opt::DENISE_SHRES_BLEND,         false);
    registerFallback(Opt::DENISE_CLX_SPR_SPR,         false);
    registerFallback(Opt::DENISE_CLX_SPR_PLF,         false);
    registerFallback(Opt::DENISE_CLX_PLF_PLF,         false);

    registerFallback(Opt::BLITTER_ACCURACY,           2);

    registerFallback(Opt::CIA_REVISION,              (i64)CIARev::MOS_8520_DIP, { 0, 1} );
    registerFallback(Opt::CIA_TODBUG,                true,                   { 0, 1} );
    registerFallback(Opt::CIA_ECLOCK_SYNCING,        true,                   { 0, 1} );
    registerFallback(Opt::CIA_IDLE_SLEEP,            true,                   { 0, 1} );

    registerFallback(Opt::KBD_ACCURACY,               true);

    registerFallback(Opt::MOUSE_PULLUP_RESISTORS,    true,                   { 0, 1} );
    registerFallback(Opt::MOUSE_SHAKE_DETECTION,     true,                   { 0, 1} );
    registerFallback(Opt::MOUSE_VELOCITY,            100,                    { 0, 1} );

    registerFallback(Opt::JOY_TYPE,                  (i64)JoystickType::STANDARD, { 0, 1} );
    registerFallback(Opt::JOY_AUTOFIRE,              false,                  { 0, 1} );
    registerFallback(Opt::JOY_AUTOFIRE_BURSTS,       false,                  { 0, 1} );
    registerFallback(Opt::JOY_AUTOFIRE_BULLETS,      3,                      { 0, 1} );
    registerFallback(Opt::JOY_AUTOFIRE_DELAY,        5,                      { 0, 1} );

    registerFallback(Opt::AUD_PAN0,                   50);
    registerFallback(Opt::AUD_PAN1,                   350);
    registerFallback(Opt::AUD_PAN2,                   350);
    registerFallback(Opt::AUD_PAN3,                   50);
    registerFallback(Opt::AUD_VOL0,                   100);
    registerFallback(Opt::AUD_VOL1,                   100);
    registerFallback(Opt::AUD_VOL2,                   100);
    registerFallback(Opt::AUD_VOL3,                   100);
    registerFallback(Opt::AUD_VOLL,                   50);
    registerFallback(Opt::AUD_VOLR,                   50);
    registerFallback(Opt::AUD_FILTER_TYPE,            (i64)FilterType::A500);
    registerFallback(Opt::AUD_BUFFER_SIZE,            4096);
    registerFallback(Opt::AUD_SAMPLING_METHOD,        (i64)SamplingMethod::NONE);
    registerFallback(Opt::AUD_ASR,                    true);
    registerFallback(Opt::AUD_FASTPATH,               true);

    registerFallback(Opt::DIAG_BOARD,                 false);

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::RSH });
    registerFallback(Opt::SRV_PORT,                  8081,                   { (i64)ServerType::RSH });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::RSH });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::RSH });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::RPC });
    registerFallback(Opt::SRV_PORT,                  8082,                   { (i64)ServerType::RPC });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::RPC });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::RPC });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::GDB });
    registerFallback(Opt::SRV_PORT,                  8083,                   { (i64)ServerType::GDB });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::GDB });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::GDB });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::PROM });
    registerFallback(Opt::SRV_PORT,                  8084,                   { (i64)ServerType::PROM });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::HTTP, { (i64)ServerType::PROM });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::PROM });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::SER });
    registerFallback(Opt::SRV_PORT,                  8085,                   { (i64)ServerType::SER });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::SER });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::SER });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::MCP });
    registerFallback(Opt::SRV_PORT,                  8086,                   { (i64)ServerType::MCP });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::HTTP, { (i64)ServerType::MCP });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::MCP });

    registerFallback("ROM_CRC", "");
    registerFallback("EXT_CRC", "");
    registerFallback("HD0_PATH", "");
    registerFallback("HD1_PATH", "");
    registerFallback("HD2_PATH", "");
    registerFallback("HD3_PATH", "");
}

}
