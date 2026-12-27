// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#import "vaconfig.h"
#import "VAmigaTypes.h"
#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>

using namespace vamiga;
using namespace retro::vault;
using namespace retro::vault::amiga;


//
// Forward declarations
//

@class ExceptionWrapper;

/* Receives the messages of the emulator.
 *
 * Messages are delivered on the main thread (hence the main actor on the Swift
 * side), in the order they were sent. The string that a message may carry is
 * passed on as an attachment, because the pointer in the message itself is
 * only valid while the emulator thread is delivering it. A message that
 * reports a failure carries the exception, which is nil otherwise.
 */
NS_SWIFT_UI_ACTOR
@protocol MessageListener <NSObject>

- (void)processMessage:(Message)msg attachment:(NSString *)attachment exception:(ExceptionWrapper *)exception;

@end

@class AudioPortProxy;
@class AgnusProxy;
@class AmigaProxy;
@class AnyFileProxy;
@class BlitterProxy;
@class RVMProxy;
@class ZipArchiveProxy;
@class CIAProxy;
@class ControlPortProxy;
@class CopperProxy;
@class CPUProxy;
@class DeniseProxy;
@class DiskControllerProxy;
@class DiskFileProxy;
@class XRayProxy;
@class FloppyDiskImageProxy;
@class FloppyDriveProxy;
@class GuardsProxy;
@class CdDriveProxy;
@class HardDiskImageProxy;
@class HardDriveProxy;
@class HdControllerProxy;
@class JoystickProxy;
@class KeyboardProxy;
@class LogicAnalyzerProxy;
@class MemProxy;
@class MidiManagerProxy;
@class MouseProxy;
@class PaulaProxy;
@class DefaultsProxy;
@class RemoteManagerProxy;
@class RetroShellProxy;
@class RtcProxy;
@class SerialPortProxy;
@class VideoPortProxy;


//
// Constants
//

typedef struct {
    
    struct {
        
        struct {
            NSInteger CLK;
            NSInteger DMA;
            NSInteger CPU;
        } FREQUENCY;
        
        struct {
            NSInteger CNT_LF;
            NSInteger CNT_SF;
            NSInteger CNT;
            NSInteger MAX_LF;
            NSInteger MAX_SF;
            NSInteger MAX;
        } VPOS;
        
        struct {
            NSInteger CNT_LL;
            NSInteger CNT_SL;
            NSInteger CNT;
            NSInteger MAX_LL;
            NSInteger MAX_SL;
            NSInteger MAX;
        } HPOS;
        
        struct {
            NSInteger MIN;
            NSInteger MAX;
            NSInteger CNT;
        } VBLANK;
    } PAL, NTSC;
    
    struct {
        NSInteger CNT;
        NSInteger MAX;
    } VPOS;
    
    struct {
        NSInteger CNT;
        NSInteger MAX;
    } HPOS;
    
    struct {
        NSInteger MIN;
        NSInteger MAX;
        NSInteger CNT;
    } HBLANK;
    
    NSInteger VPIXELS;
    NSInteger HPIXELS;
    NSInteger PIXELS;
    
    struct {
        NSInteger C_MIN;
        NSInteger C_MAX;
        NSInteger H_MIN;
        NSInteger H_MAX;
        NSInteger S_MIN;
        NSInteger S_MAX;
    } HDR;
    
} VAmigaConstants;

extern const VAmigaConstants VAMIGA;


//
// Helper functions
//

NSString *EventSlotName(EventSlot slot);
ImageInfo scan(const fs::path &url);


//
// Exception wrapper
//

@interface ExceptionWrapper : NSObject {
    
    long fault;
    NSString *what;
}

@property long fault;
@property NSString *what;

@end


//
// Base proxies
//

@interface Proxy : NSObject {
    
    // Reference to the wrapped C++ object
    @public void *obj;    
}

- (instancetype) initWith:(void *)ref;

@end

@interface CoreComponentProxy : Proxy { }

@end


//
// Emulator
//

@interface EmulatorProxy : Proxy {
        
    AudioPortProxy *audioPort;
    AgnusProxy *agnus;
    AmigaProxy *amiga;
    CIAProxy *ciaA;
    CIAProxy *ciaB;
    ControlPortProxy *controlPort1;
    ControlPortProxy *controlPort2;
    CopperProxy *copper;
    CPUProxy *cpu;
    DeniseProxy *denise;
    DiskControllerProxy *diskController;
    XRayProxy *xray;
    FloppyDriveProxy *df0;
    FloppyDriveProxy *df1;
    FloppyDriveProxy *df2;
    FloppyDriveProxy *df3;
    GuardsProxy *breakpoints;
    GuardsProxy *watchpoints;
    GuardsProxy *beamtraps;
    CdDriveProxy *cd0;
    HardDriveProxy *hd0;
    HardDriveProxy *hd1;
    HardDriveProxy *hd2;
    HardDriveProxy *hd3;
    KeyboardProxy *keyboard;
    LogicAnalyzerProxy *logicAnalyzer;
    MemProxy *mem;
    MidiManagerProxy *midiManager;
    PaulaProxy *paula;
    DefaultsProxy *properties;
    RemoteManagerProxy *remoteManager;
    RetroShellProxy *retroShell;
    RtcProxy *rtc;
    SerialPortProxy *serialPort;
    VideoPortProxy *videoPort;
}

@property (readonly, strong) AudioPortProxy *audioPort;
@property (readonly, strong) AgnusProxy *agnus;
@property (readonly, strong) AmigaProxy *amiga;
@property (readonly, strong) BlitterProxy *blitter;
@property (readonly, strong) CIAProxy *ciaA;
@property (readonly, strong) CIAProxy *ciaB;
@property (readonly, strong) ControlPortProxy *controlPort1;
@property (readonly, strong) ControlPortProxy *controlPort2;
@property (readonly, strong) CopperProxy *copper;
@property (readonly, strong) CPUProxy *cpu;
@property (readonly, strong) DeniseProxy *denise;
@property (readonly, strong) DiskControllerProxy *diskController;
@property (readonly, strong) XRayProxy *xray;
@property (readonly, strong) FloppyDriveProxy *df0;
@property (readonly, strong) FloppyDriveProxy *df1;
@property (readonly, strong) FloppyDriveProxy *df2;
@property (readonly, strong) FloppyDriveProxy *df3;
@property (readonly, strong) GuardsProxy *breakpoints;
@property (readonly, strong) GuardsProxy *watchpoints;
@property (readonly, strong) GuardsProxy *beamtraps;
@property (readonly, strong) GuardsProxy *copperBreakpoints;
@property (readonly, strong) CdDriveProxy *cd0;
@property (readonly, strong) HardDriveProxy *hd0;
@property (readonly, strong) HardDriveProxy *hd1;
@property (readonly, strong) HardDriveProxy *hd2;
@property (readonly, strong) HardDriveProxy *hd3;
@property (readonly, strong) KeyboardProxy *keyboard;
@property (readonly, strong) LogicAnalyzerProxy *logicAnalyzer;
@property (readonly, strong) MemProxy *mem;
@property (readonly, strong) MidiManagerProxy *midiManager;
@property (readonly, strong) PaulaProxy *paula;
@property (readonly, strong) RemoteManagerProxy *remoteManager;
@property (readonly, strong) RetroShellProxy *retroShell;
@property (readonly, strong) RtcProxy *rtc;
@property (readonly, strong) SerialPortProxy *serialPort;
@property (readonly, strong) VideoPortProxy *videoPort;

@property (class, readonly, strong) DefaultsProxy *defaults;

- (void)dealloc;
- (void)kill;

@property (class, readonly) NSString *build;
@property (class, readonly) NSString *version;

@property (readonly) EmulatorInfo info;
@property (readonly) EmulatorInfo cachedInfo;
@property (readonly) EmulatorMetrics stats;

@property (readonly) BOOL poweredOn;
@property (readonly) BOOL poweredOff;
@property (readonly) BOOL paused;
@property (readonly) BOOL running;
@property (readonly) BOOL suspended;
@property (readonly) BOOL halted;
@property (readonly) BOOL warping;
@property (readonly) BOOL tracking;

- (void)launch:(ExceptionWrapper *)ex;
- (void)launch:(id<MessageListener>)listener exception:(ExceptionWrapper *)ex;
- (void)wakeUp;

- (void)checkReady:(ExceptionWrapper *)ex;
- (void)powerOnAsync;
- (void)powerOffAsync;
- (void)runAsync:(ExceptionWrapper *)ex;
- (void)pauseAsync;
- (void)halt;
- (void)suspend;
- (void)resume;
- (void)warpOnAsync;
- (void)warpOnAsync:(NSInteger)source;
- (void)warpOffAsync;
- (void)warpOffAsync:(NSInteger)source;
- (void)trackOnAsync;
- (void)trackOnAsync:(NSInteger)source;
- (void)trackOffAsync;
- (void)trackOffAsync:(NSInteger)source;

- (void)hardResetAsync;
- (void)softResetAsync;

- (void)stepInto;
- (void)stepOver;
- (void)finishLine;
- (void)finishFrame;

- (NSInteger)get:(Opt)opt;
- (NSInteger)get:(Opt)opt id:(NSInteger)id;
- (NSInteger)get:(Opt)opt drive:(NSInteger)id;
- (BOOL)setAsync:(Opt)opt value:(NSInteger)val;
- (BOOL)setAsync:(Opt)opt enable:(BOOL)val;
- (BOOL)setAsync:(Opt)opt id:(NSInteger)id value:(NSInteger)val;
- (BOOL)setAsync:(Opt)opt id:(NSInteger)id enable:(BOOL)val;
- (BOOL)setAsync:(Opt)opt drive:(NSInteger)id value:(NSInteger)val;
- (BOOL)setAsync:(Opt)opt drive:(NSInteger)id enable:(BOOL)val;
- (void)exportConfig:(NSURL *)url exception:(ExceptionWrapper *)ex;

// Presets
- (void)setModel:(ModelPreset)model;
- (void)setAsyncModel:(ModelPreset)model;
- (void)setAsyncMonitor:(MonitorPreset)monitor;
- (void)setAsyncProfile:(ProfilePreset)profile;
// Preset options as [option, id, value] triples (id -1 = all components)
+ (NSArray<NSArray<NSNumber *> *> *)optionsForModel:(ModelPreset)model;
+ (NSArray<NSArray<NSNumber *> *> *)optionsForMonitor:(MonitorPreset)monitor;
+ (NSArray<NSArray<NSNumber *> *> *)optionsForProfile:(ProfilePreset)profile;
// The CRC32 checksums of the Roms a model shipped with, in order of preference
+ (NSArray<NSNumber *> *)shippedRomsForModel:(ModelPreset)model;

// Rom database
// Returns the Rom file with this checksum, as found by the most recent folder scan
+ (NSURL *)romURLForCRC32:(uint32_t)crc;
// Returns the database entry for this checksum
+ (RomTraits)romTraitsForCRC32:(uint32_t)crc;
// Returns the CRC32s of the Amiga Roms the most recent folder scan located,
// either the extension Roms or all others, in database order
+ (NSArray<NSNumber *> *)availableRoms:(BOOL)extensions;
// Adds a folder to the list of folders searched for Rom files
+ (void)addRomFolder:(NSURL *)url;
// Rescans all Rom folders and returns the number of Roms located
+ (NSInteger)scanRomFolders;

- (void)putAsync:(Cmd)cmd;
- (void)putAsync:(Cmd)type value:(NSInteger)value;
- (void)putAsync:(Cmd)type value:(NSInteger)value value2:(NSInteger)value2;
- (void)putAsync:(Cmd)type key:(KeyCmd)cmd;
- (void)putAsync:(Cmd)type action:(GamePadCmd)cmd;
- (void)putAsync:(Cmd)type coord:(CoordCmd)cmd;


// Returns the name of a configuration option (e.g., for error messages)
+ (NSString *)keyForOption:(NSInteger)opt;

@end


//
// Defaults
//

@interface DefaultsProxy : Proxy { }
    
- (void)load:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)save:(NSURL *)url exception:(ExceptionWrapper *)ex;

- (void)register:(NSString *)key value:(NSString *)value;

- (NSString *)getString:(NSString *)key;
- (NSInteger)getInt:(NSString *)key;
- (NSInteger)getOpt:(Opt)option;
- (NSInteger)getOpt:(Opt)option nr:(NSInteger)nr;

- (void)setKey:(NSString *)key value:(NSString *)value;
- (void)setOpt:(Opt)option value:(NSInteger)value;
- (void)setOpt:(Opt)option nr:(NSInteger)nr value:(NSInteger)value;

- (void)removeAll;
- (void)removeKey:(NSString *)key;
- (void)remove:(Opt)option;
- (void)remove:(Opt) option nr:(NSInteger)nr;

@end


//
// Guards
//

@interface GuardsProxy : Proxy { }
    
@property (readonly) NSInteger count;
- (NSInteger)addr:(NSInteger)nr;

- (BOOL)isSet:(NSInteger)nr;
- (BOOL)isSetAt:(NSInteger)addr;
- (void)setAt:(NSInteger)addr;
- (void)remove:(NSInteger)nr;
- (void)removeAt:(NSInteger)addr;
- (void)removeAll;

- (void)replace:(NSInteger)nr addr:(NSInteger)addr;

- (BOOL)isEnabled:(NSInteger)nr;
- (BOOL)isEnabledAt:(NSInteger)addr;
- (BOOL)isDisabled:(NSInteger)nr;
- (BOOL)isDisabledAt:(NSInteger)addr;

- (void)enable:(NSInteger)nr;
- (void)enableAt:(NSInteger)addr;
- (void)disable:(NSInteger)nr;
- (void)disableAt:(NSInteger)addr;

@end


//
// Amiga
//

@interface AmigaProxy : CoreComponentProxy { }

@property (readonly) AmigaInfo info;
@property (readonly) AmigaInfo cachedInfo;
@property NSInteger autoInspectionMask;
@property (readonly) NSString *stateString;

- (void)loadSnapshotFromUrl:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)saveSnapshotToUrl:(NSURL *)url compressor:(Compressor)c exception:(ExceptionWrapper *)ex;

- (void)loadWorkspace:(NSURL *)url exception:(ExceptionWrapper *)ex;

// The RVM the machine is stored in (a copy of its details), or nil
@property (readonly) RVMProxy *rvm;
- (BOOL)isWorkspaceOption:(NSInteger)opt;
- (void)loadVm:(NSURL *)url snapshot:(NSString *)uuid exception:(ExceptionWrapper *)ex;
- (void)saveVmAsAsync:(NSURL *)url NS_SWIFT_NAME(saveVmAsAsync(_:));
- (void)saveSnapshotAsync:(Compressor)c;
- (void)removeSnapshot:(NSString *)uuid exception:(ExceptionWrapper *)ex;
// The number of snapshots an RVM keeps (the GUI leaves the core's default)
@property (class, readonly) NSInteger maxSnapshots;
- (NSString *)saveScreenshot:(NSData *)data extension:(NSString *)ext exception:(ExceptionWrapper *)ex;
- (void)removeScreenshot:(NSString *)uuid exception:(ExceptionWrapper *)ex;

- (BOOL) getMessage:(Message *)msg exception:(ExceptionWrapper *)ex;

@end


//
// CPU
//

@interface CPUProxy : CoreComponentProxy { }
    
@property (readonly) CPUInfo info;
@property (readonly) CPUInfo cachedInfo;

@property (readonly) NSInteger loggedInstructions;
- (void)clearLog;

- (NSString *)disassemble:(NSInteger)addr format:(NSString *)fmt length:(NSInteger *)len numbers:(DasmNumbers)numbers;
- (NSString *)disassembleRecorded:(NSInteger)nr format:(NSString *)fmt length:(NSInteger *)len numbers:(DasmNumbers)numbers;

- (NSString *)vectorName:(NSInteger)nr;

@end


//
// CIA
//

@interface CIAProxy : CoreComponentProxy { }
 
@property (readonly) CIAInfo info;
@property (readonly) CIAInfo cachedInfo;
@property (readonly) CIAMetrics stats;

@end


//
// Memory
//

@interface MemProxy : CoreComponentProxy { }

@property (readonly) MemConfig config;
@property (readonly) MemInfo info;
@property (readonly) MemInfo cachedInfo;
@property (readonly) MemMetrics stats;
@property (readonly) RomTraits romTraits;
@property (readonly) RomTraits womTraits;
@property (readonly) RomTraits extTraits;

- (void)deleteRom;
- (BOOL)isRom:(NSURL *)url;
- (void)loadRomFromBuffer:(NSData *)buffer exception:(ExceptionWrapper *)ex;
- (void)loadRomFromFile:(NSURL *)url exception:(ExceptionWrapper *)ex;

- (void)deleteExt;
- (void)setNvramPath:(NSURL *)url;
- (void)setBatteryRamPath:(NSURL *)url;
- (void)loadExtFromBuffer:(NSData *)buffer exception:(ExceptionWrapper *)ex;
- (void)loadExtFromFile:(NSURL *)url exception:(ExceptionWrapper *)ex;

- (void)saveRom:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)saveWom:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)saveExt:(NSURL *)url exception:(ExceptionWrapper *)ex;

- (MemSrc)memSrc:(Accessor)accessor addr:(NSInteger)addr;
- (NSInteger)spypeek16:(Accessor)accessor addr:(NSInteger)addr;

- (NSString *)regName:(NSInteger)addr;
- (NSString *)ascDump:(Accessor)accessor addr:(NSInteger)addr bytes:(NSInteger)bytes;
- (NSString *)hexDump:(Accessor)accessor addr:(NSInteger)addr bytes:(NSInteger)bytes;

@end


//
// Agnus
//

@interface AgnusProxy : CoreComponentProxy { }

@property (readonly) AgnusInfo info;
@property (readonly) AgnusInfo cachedInfo;
@property (readonly) AgnusMetrics stats;
@property (readonly) AgnusTraits traits;

- (EventSlotInfo)cachedSlotInfo:(NSInteger)slot;

@end


//
// Copper
//

@interface CopperProxy : CoreComponentProxy { }

@property (readonly) CopperInfo info;
@property (readonly) CopperInfo cachedInfo;

- (BOOL)isIllegalInstr:(NSInteger)addr;
- (NSString *)disassemble:(NSInteger)addr symbolic:(BOOL)sym numbers:(DasmNumbers)numbers;
- (NSString *)disassemble:(NSInteger)list instr:(NSInteger)offset symbolic:(BOOL)sym numbers:(DasmNumbers)numbers;

@end


//
// Blitter
//

@interface BlitterProxy : CoreComponentProxy { }

@property (readonly) BlitterInfo info;
@property (readonly) BlitterInfo cachedInfo;

@end


//
// Denise
//

@interface DeniseProxy : CoreComponentProxy { }

@property (readonly) DeniseInfo info;
@property (readonly) DeniseInfo cachedInfo;
- (SpriteInfo)getSpriteInfo:(NSInteger)nr;
- (SpriteInfo)getCachedSpriteInfo:(NSInteger)nr;

@end


//
// Paula
//

@interface PaulaProxy : CoreComponentProxy { }

@property (readonly) PaulaInfo info;
@property (readonly) PaulaInfo cachedInfo;
@property (readonly) StateMachineInfo audioInfo0;
@property (readonly) StateMachineInfo audioInfo1;
@property (readonly) StateMachineInfo audioInfo2;
@property (readonly) StateMachineInfo audioInfo3;
@property (readonly) StateMachineInfo cachedAudioInfo0;
@property (readonly) StateMachineInfo cachedAudioInfo1;
@property (readonly) StateMachineInfo cachedAudioInfo2;
@property (readonly) StateMachineInfo cachedAudioInfo3;
@property (readonly) UARTInfo uartInfo;
@property (readonly) UARTInfo cachedUartInfo;
// @property (readonly) AudioPortStats audioPortStats;

@end


//
// RTC
//

@interface RtcProxy : CoreComponentProxy { }

- (void)update;

@end


//
// Audio port
//

@interface AudioPortProxy : CoreComponentProxy {

    // Highest amplitudes seen by the waveform drawing functions (auto-scaling)
    float maxAmpL;
    float maxAmpR;
}

@property (readonly) AudioPortMetrics stats;

- (NSInteger)copyMono:(float *)target size:(NSInteger)n;
- (NSInteger)copyStereo:(float *)target1 buffer2:(float *)target2 size:(NSInteger)n;
- (NSInteger)copyInterleaved:(float *)target size:(NSInteger)n;

- (void)drawWaveformL:(u32 *)buffer w:(NSInteger)w h:(NSInteger)h color:(u32)c;
- (void)drawWaveformL:(u32 *)buffer size:(NSSize)size color:(u32)c;
- (void)drawWaveformR:(u32 *)buffer w:(NSInteger)w h:(NSInteger)h color:(u32)c;
- (void)drawWaveformR:(u32 *)buffer size:(NSSize)size color:(u32)c;

@end


//
// Video port
//

@interface VideoPortProxy : CoreComponentProxy { }

- (void)lockTexture;
- (void)unlockTexture;
- (void)texture:(const u32 **)ptr nr:(NSInteger *)nr lof:(bool *)lof prevlof:(bool *)prevlof;
- (const u32 *)xrayTexture;
- (void)innerArea:(NSInteger *)x1 x2:(NSInteger *)x2 y1:(NSInteger *)y1 y2:(NSInteger *)y2;
- (void)innerAreaNormalized:(double *)x1 x2:(double *)x2 y1:(double *)y1 y2:(double *)y2;

@end


//
// Control port
//

@interface ControlPortProxy : CoreComponentProxy {
        
    MouseProxy *mouse;
    JoystickProxy *joystick;
}

@property (readonly, strong) MouseProxy *mouse;
@property (readonly, strong) JoystickProxy *joystick;

@property (readonly) ControlPortInfo info;
@property (readonly) ControlPortInfo cachedInfo;

@end


//
// Serial port
//

@interface SerialPortProxy : CoreComponentProxy { }

@property (readonly) SerialPortConfig config;
@property (readonly) SerialPortInfo info;
@property (readonly) SerialPortInfo cachedInfo;

- (NSInteger)readIncomingPrintableByte;
- (NSInteger)readOutgoingPrintableByte;

@end


//
// MIDI manager
//

@interface MidiManagerProxy : CoreComponentProxy { }

// Device enumeration
+ (NSInteger)outputCount;
+ (NSInteger)inputCount;
+ (NSString *)outputDeviceName:(NSInteger)index;
+ (NSString *)inputDeviceName:(NSInteger)index;

// Current selection
@property (readonly) NSInteger selectedOutputDevice;
@property (readonly) NSInteger selectedInputDevice;

// Set device
- (void)setOutputDevice:(NSInteger)index;
- (void)setInputDevice:(NSInteger)index;

@end


//
// Keyboard
//

@interface KeyboardProxy : CoreComponentProxy { }

- (BOOL)isPressed:(NSInteger)keycode;
- (void)press:(NSInteger)keycode;
- (void)press:(NSInteger)keycode delay:(double)delay;
- (void)press:(NSInteger)keycode delay:(double)delay duration:(double)duration;
- (void)release:(NSInteger)keycode;
- (void)release:(NSInteger)keycode delay:(double)delay;
- (void)toggle:(NSInteger)keycode;
- (void)releaseAll;

- (BOOL)isLocked:(NSInteger)keycode;
- (void)lock:(NSInteger)keycode;
- (void)lock:(NSInteger)keycode delay:(double)delay;
- (void)unlock:(NSInteger)keycode;
- (void)unlock:(NSInteger)keycode delay:(double)delay;

@end


//
// Mouse
//

@interface MouseProxy : CoreComponentProxy { }

- (void)setXY:(NSPoint)pos;
- (void)setDxDy:(NSPoint)pos;
- (void)trigger:(GamePadAction)event;
- (BOOL)detectShakeAbs:(NSPoint)pos;
- (BOOL)detectShakeRel:(NSPoint)pos;

@end


//
// Joystick
//

@interface JoystickProxy : CoreComponentProxy { }

@property (readonly) JoystickInfo info;
@property (readonly) JoystickInfo cachedInfo;

- (void)trigger:(GamePadAction)event;

@end


//
// Disk controller
//

@interface DiskControllerProxy : CoreComponentProxy { }

@property (readonly) DiskControllerConfig config;
@property (readonly) DiskControllerInfo info;
@property (readonly) DiskControllerInfo cachedInfo;

@end


//
// Floppy drive
//

@interface FloppyDriveProxy : CoreComponentProxy {

    // The emulator this drive belongs to
    @public void *emu;
}

@property (readonly) FloppyDriveConfig config;
@property (readonly) FloppyDriveInfo info;
@property (readonly) FloppyDriveInfo cachedInfo;

- (BOOL)getFlag:(DiskFlags)mask;
- (void)setFlag:(DiskFlags)mask value:(BOOL)value;

- (BOOL)isInsertable:(Diameter)type density:(Density)density;
- (void)insertBlankDisk:(FSFormat)fs bootBlock:(BootBlockId)bb name:(NSString *)name url:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)insertFile:(NSURL *)url protected:(BOOL)wp exception:(ExceptionWrapper *)ex;
- (void)eject;
- (void)writeToFile:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (NSString *)readTrackBits:(NSInteger)track;

// The file the disk lives in (always nil, floppy disks live in memory)
@property (readonly) NSURL *url;

// Indicates whether the file is behind the disk (always NO for floppy disks)
@property (readonly) BOOL needsPersisting;

// Writes all changes back to the file the disk lives in (no effect for floppy disks)
- (void)persist;

@end


//
// Hard drive controller
//

@interface HdControllerProxy : CoreComponentProxy { }

@property (readonly) HdcInfo info;
@property (readonly) HdcMetrics stats;

@end


//
// Hard drive
//

@interface CdDriveProxy : Proxy { }

@property (readonly) CdDriveInfo info;

// Checks whether a file is a disc image
+ (BOOL)isDiscImage:(NSURL *)url;

- (void)insert:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)eject;

@end

@interface HardDriveProxy : CoreComponentProxy { 

    HdControllerProxy *controller;

    // The emulator this drive belongs to
    @public void *emu;
}

@property (readonly, strong) HdControllerProxy *controller;

@property (readonly) HardDriveConfig config;
@property (readonly) HardDriveInfo info;
@property (readonly) HardDriveTraits traits;
- (PartitionTraits) partitionTraits:(NSInteger)nr;

- (BOOL)getFlag:(DiskFlags)mask;
- (void)setFlag:(DiskFlags)mask value:(BOOL)value;

- (void)attach:(NSInteger)c h:(NSInteger)h s:(NSInteger)s b:(NSInteger)b exception:(ExceptionWrapper *)ex;
- (void)attachFile:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)importFiles:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)format:(FSFormat)fs name:(NSString *)name exception:(ExceptionWrapper *)ex;
- (void)changeGeometry:(NSInteger)c h:(NSInteger)h s:(NSInteger)s b:(NSInteger)b exception:(ExceptionWrapper *)ex;
- (NSArray *) geometries;
- (void)writeToFile:(NSURL *)url exception:(ExceptionWrapper *)ex;

// The file the disk lives in (nil for a drive that was built in memory)
@property (readonly) NSURL *url;

// Loads the disk into memory and lets go of its image file
- (void)loadIntoMemory:(ExceptionWrapper *)ex;

// Writes the disk to a file and continues on top of it
- (void)saveAs:(NSURL *)url exception:(ExceptionWrapper *)ex;

// Writes all changes back to the file the disk lives in
- (void)persist;

@end


//
// File system
//

@interface FileSystemProxy : Proxy { }

+ (instancetype)makeWithImage:(FloppyDiskImageProxy *)proxy exception:(ExceptionWrapper *)ex;
+ (instancetype)makeWithImage:(HardDiskImageProxy *)proxy partition:(NSInteger)nr exception:(ExceptionWrapper *)ex;

@property (readonly) NSString *name;
@property (readonly) NSString *creationDate;
@property (readonly) NSString *modificationDate;
@property (readonly) NSString *bootBlockName;
@property (readonly) NSString *capacityString;
@property (readonly) NSString *fillLevelString;
@property (readonly) FSFormat dos;
@property (readonly) BOOL isOFS;
@property (readonly) BOOL isFFS;
@property (readonly) NSInteger blockSize;
@property (readonly) NSInteger numBlocks;
@property (readonly) NSInteger numBytes;
@property (readonly) NSInteger usedBlocks;
@property (readonly) double fillLevel;
@property (readonly) BOOL hasVirus;
- (void)killVirus;
- (FSBlockType)blockType:(NSInteger)blockNr;
- (FSItemType)itemType:(NSInteger)blockNr pos:(NSInteger)pos;

- (NSInteger)xrayBlocks:(BOOL)strict;
- (NSInteger)xrayBitmap:(BOOL)strict;
@property (readonly) NSArray<NSNumber *> *xrayBlocks;
@property (readonly) NSArray<NSNumber *> *xrayBitmap;

- (FSBlockError)check:(NSInteger)nr pos:(NSInteger)pos expected:(unsigned char *)exp strict:(BOOL)strict;
- (NSInteger)readByte:(NSInteger)block offset:(NSInteger)offset;
- (NSString *)ascii:(NSInteger)block offset:(NSInteger)offset length:(NSInteger)len;
- (void)export:(NSString *)path recursive:(BOOL)rec contents:(BOOL)con exception:(ExceptionWrapper *)ex;

- (void)createUsageMap:(u8 *)buf length:(NSInteger)len;
- (void)createAllocationMap:(u8 *)buf length:(NSInteger)len;
- (void)createHealthMap:(u8 *)buf length:(NSInteger)len;
- (NSInteger)nextBlockOfType:(FSBlockType)type after:(NSInteger)after;

- (void)rectifyAllocationMap;

@end


//
// XRay
//

@interface XRayProxy : Proxy { }

@property (readonly) XRayInfo info;

@end


//
// Logic analyzer
//

@interface LogicAnalyzerProxy : Proxy { }

@property (readonly) LogicAnalyzerInfo info;

@property (readonly) NSInteger traceCount;
- (LogicAnalyzerSample)traceSample:(NSInteger)nr;

@end


//
// Remote manager
//

@interface RemoteManagerProxy : Proxy { }

@property (readonly) RemoteManagerInfo info;

@end


//
// RetroShell
//

@interface RetroShellProxy : Proxy { }

@property (readonly) RetroShellInfo info;

- (NSString *)getText;
- (void)pressKey:(char)c;
- (void)pressSpecialKey:(RSKey)key;
- (void)pressSpecialKey:(RSKey)key shift:(BOOL)shift;
- (void)executeScript:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)executeString:(NSString *)string;

@end


//
// File type protocols
//

@protocol MakeWithFile <NSObject>
+ (instancetype)makeWithFile:(NSString *)path exception:(ExceptionWrapper *)ex;
@end

@protocol MakeWithDrive <NSObject>

+ (instancetype)makeWithDrive:(FloppyDriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex;
@end

@protocol MakeWithHardDrive <NSObject>

+ (instancetype)makeWithDrive:(HardDriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex;

@end

@protocol MakeWithFileSystem <NSObject>
+ (instancetype)makeWithFileSystem:(FileSystemProxy *)proxy exception:(ExceptionWrapper *)ex;
@end


//
// AnyFile
//

@interface AnyFileProxy : Proxy { }

@property (readonly) NSURL *path;
@property (readonly) NSInteger size;
@property (readonly) u64 fnv;

- (void)setPath:(NSURL *)path;
- (NSInteger)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex;

@end


//
// RVM
//

/* Gives access to the files in a zip archive (see class MediaArchive in swiftlib).
 * The files are addressed by their position in 'files'.
 */
@interface ZipArchiveProxy : Proxy { }

+ (instancetype)openWithUrl:(NSURL *)url exception:(ExceptionWrapper *)ex;

// The names, including the folders inside the archive
@property (readonly) NSArray<NSString *> *files;

// Reads a file into memory. Returns nil on error or if the file exceeds the limit (in bytes).
- (NSData *)uncompress:(NSInteger)nr limit:(NSInteger)limit exception:(ExceptionWrapper *)ex;

// Writes a file to disk without loading it into memory. Returns NO on error.
- (BOOL)unpack:(NSInteger)nr to:(NSURL *)url exception:(ExceptionWrapper *)ex;

@end

/* The details of an RVM: its path and a copy of its manifest. The object does
 * not change when the RVM is written later. The machine's RVM is described by
 * AmigaProxy.rvm, any other RVM by openWithUrl.
 */
@interface RVMProxy : Proxy { }

+ (instancetype)openWithUrl:(NSURL *)url exception:(ExceptionWrapper *)ex;

// Copies the image of a compact disc into a media folder (see RVMFile::importDisc)
+ (void)importDisc:(NSURL *)url to:(NSURL *)folder exception:(ExceptionWrapper *)ex;

@property (readonly) NSURL *url;
@property (readonly) NSURL *workspaceUrl;
@property (readonly) NSURL *mediaUrl;
@property (readonly) NSURL *screenshotUrl;
@property (readonly) NSString *name;
@property (readonly) BOOL isAmiga;
@property (readonly) BOOL isReadOnly;

// Snapshots, newest first
@property (readonly) NSInteger snapshotCount;
- (NSString *)snapshotUuid:(NSInteger)nr;
- (NSDate *)snapshotDate:(NSInteger)nr;
- (NSURL *)snapshotUrl:(NSInteger)nr;
- (NSURL *)snapshotPreviewUrl:(NSInteger)nr;

// Screenshots, newest first
@property (readonly) NSInteger screenshotCount;
- (NSString *)screenshotUuid:(NSInteger)nr;
- (NSDate *)screenshotDate:(NSInteger)nr;
- (NSURL *)screenshotFileUrl:(NSInteger)nr;

@end


//
// DiskImage
//

@interface DiskImageProxy : Proxy { }

+ (ImageInfo)about:(NSURL *)url;

- (NSArray<NSString *> *)describe;

@property (readonly) NSURL *path;
@property (readonly) NSInteger size;
@property (readonly) u64 fnv;

- (NSInteger)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex;

@property (readonly) ImageType type;
@property (readonly) ImageFormat format;
@property (readonly) ImageInfo info;

@property (readonly) NSInteger bsize;
@property (readonly) NSInteger numCyls;
@property (readonly) NSInteger numHeads;
@property (readonly) NSInteger numTracks;
@property (readonly) NSInteger numSectors;
@property (readonly) NSInteger numBlocks;
@property (readonly) NSInteger numBytes;

- (NSInteger)readByte:(NSInteger)b offset:(NSInteger)offset;
- (NSString *)asciidump:(NSInteger)b offset:(NSInteger)offset len:(NSInteger)len;

@end


//
// FloppyDiskImage
//

@interface FloppyDiskImageProxy : DiskImageProxy <MakeWithDrive> { }

+ (ImageInfo)about:(NSURL *)url;

+ (instancetype)makeWithDrive:(FloppyDriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex;

@property (readonly) Diameter diameter;
@property (readonly) Density density;
@property (readonly) BOOL isSD;
@property (readonly) BOOL isDD;
@property (readonly) BOOL isHD;

@end


//
// HardDiskImage
//

@interface HardDiskImageProxy : DiskImageProxy <MakeWithHardDrive> { }

+ (ImageInfo)about:(NSURL *)url;

+ (instancetype)makeWithDrive:(HardDriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex;

- (NSInteger)writeToFile:(NSURL *)path partition:(NSInteger)nr exception:(ExceptionWrapper *)ex;

@property (readonly) NSInteger numPartitions;
- (NSInteger)lowerCyl:(NSInteger)partition;
- (NSInteger)upperCyl:(NSInteger)partition;

@end
