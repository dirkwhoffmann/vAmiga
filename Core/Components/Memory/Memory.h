// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MemoryTypes.h"
#include "utl/support/Bits.h"
#include "MemoryDebugger.h"
#include "RomFileTypes.h"
#include "MoiraTypes.h"
#include "utl/storage.h"
#include "utl/wrappers.h"

namespace vamiga {

using utl::Buffer;

#define SLOW_RAM_STRT 0xC00000
#define FAST_RAM_STRT ramExpansion.getBaseAddr()
#define MOBO_RAM_END  0x08000000
#define MOBO_RAM_STRT (MOBO_RAM_END - u32(config.moboSize))
#define Z3_RAM_STRT   z3RamExpansion.getBaseAddr()

// Verifies address ranges
#define ASSERT_CHIP_ADDR(x) \
assert(((x) % config.chipSize) == ((x) & chipMask));
#define ASSERT_FAST_ADDR(x) \
assert(((x) - FAST_RAM_STRT) < (u32)config.fastSize);
#define ASSERT_SLOW_ADDR(x) \
assert(((x) - SLOW_RAM_STRT) < (u32)config.slowSize);
#define ASSERT_MOBO_ADDR(x) \
assert(((x) - MOBO_RAM_STRT) < (u32)config.moboSize);
#define ASSERT_Z3_ADDR(x) \
assert(((x) - Z3_RAM_STRT) < (u32)config.z3Size);
#define ASSERT_ROM_ADDR(x) \
assert(((x) % config.romSize) == ((x) & romMask));
#define ASSERT_WOM_ADDR(x) \
assert(((x) % config.womSize) == ((x) & womMask));
#define ASSERT_EXT_ADDR(x)  \
assert(((x) % config.extSize) == ((x) & extMask));
#define ASSERT_CIA_ADDR(x) \
assert((x) >= 0xA00000 && (x) <= 0xBFFFFF);
#define ASSERT_RTC_ADDR(x) \
assert((x) >= 0xD80000 && (x) <= 0xDCFFFF);
#define ASSERT_CUSTOM_ADDR(x) \
assert((x) >= 0xC00000 && (x) <= 0xDFFFFF);
#define ASSERT_AUTO_ADDR(x) \
assert((x) >= 0xE80000 && (x) <= 0xE8FFFF);

//
// Reading
//

// Reads a value from Chip RAM in big endian format
#define READ_CHIP_8(x)      R8BE (chip + ((x) & chipMask))
#define READ_CHIP_16(x)     R16BE(chip + ((x) & chipMask))
#define READ_CHIP_32(x)     R32BE(chip + ((x) & chipMask))

// Reads a value from Fast RAM in big endian format
#define READ_FAST_8(x)      R8BE (fast + ((x) - FAST_RAM_STRT))
#define READ_FAST_16(x)     R16BE(fast + ((x) - FAST_RAM_STRT))
#define READ_FAST_32(x)     R32BE(fast + ((x) - FAST_RAM_STRT))

// Reads a value from Slow RAM in big endian format
#define READ_SLOW_8(x)      R8BE (slow + ((x) - SLOW_RAM_STRT))
#define READ_SLOW_16(x)     R16BE(slow + ((x) - SLOW_RAM_STRT))

// Reads a value from Motherboard RAM in big endian format
#define READ_MOBO_8(x)      R8BE (mobo + ((x) - MOBO_RAM_STRT))
#define READ_MOBO_16(x)     R16BE(mobo + ((x) - MOBO_RAM_STRT))
#define READ_MOBO_32(x)     R32BE(mobo + ((x) - MOBO_RAM_STRT))
#define READ_Z3_8(x)        R8BE (z3 + ((x) - Z3_RAM_STRT))
#define READ_Z3_16(x)       R16BE(z3 + ((x) - Z3_RAM_STRT))
#define READ_Z3_32(x)       R32BE(z3 + ((x) - Z3_RAM_STRT))

// Reads a value from Boot ROM or Kickstart ROM in big endian format
#define READ_ROM_8(x)       R8BE (rom + ((x) & romMask))
#define READ_ROM_16(x)      R16BE(rom + ((x) & romMask))
#define READ_ROM_32(x)      R32BE(rom + ((x) & romMask))

// Reads a value from Kickstart WOM in big endian format
#define READ_WOM_8(x)       R8BE (wom + ((x) & womMask))
#define READ_WOM_16(x)      R16BE(wom + ((x) & womMask))

// Reads a value from Extended ROM in big endian format
#define READ_EXT_8(x)       R8BE (ext + ((x) & extMask))
#define READ_EXT_16(x)      R16BE(ext + ((x) & extMask))
#define READ_EXT_32(x)      R32BE(ext + ((x) & extMask))

//
// Writing
//

// Writes a value into Chip RAM in big endian format
#define WRITE_CHIP_8(x,y)   W8BE (chip + ((x) & chipMask), (y))
#define WRITE_CHIP_16(x,y)  W16BE(chip + ((x) & chipMask), (y))
#define WRITE_CHIP_32(x,y)  W32BE(chip + ((x) & chipMask), (y))

// Writes a value into Fast RAM in big endian format
#define WRITE_FAST_8(x,y)   W8BE (fast + ((x) - FAST_RAM_STRT), (y))
#define WRITE_FAST_16(x,y)  W16BE(fast + ((x) - FAST_RAM_STRT), (y))
#define WRITE_FAST_32(x,y)  W32BE(fast + ((x) - FAST_RAM_STRT), (y))

// Writes a value into Slow RAM in big endian format
#define WRITE_SLOW_8(x,y)   W8BE (slow + ((x) - SLOW_RAM_STRT), (y))
#define WRITE_SLOW_16(x,y)  W16BE(slow + ((x) - SLOW_RAM_STRT), (y))

// Writes a value into Motherboard RAM in big endian format
#define WRITE_MOBO_8(x,y)   W8BE (mobo + ((x) - MOBO_RAM_STRT), (y))
#define WRITE_MOBO_16(x,y)  W16BE(mobo + ((x) - MOBO_RAM_STRT), (y))
#define WRITE_MOBO_32(x,y)  W32BE(mobo + ((x) - MOBO_RAM_STRT), (y))
#define WRITE_Z3_8(x,y)     W8BE (z3 + ((x) - Z3_RAM_STRT), (y))
#define WRITE_Z3_16(x,y)    W16BE(z3 + ((x) - Z3_RAM_STRT), (y))
#define WRITE_Z3_32(x,y)    W32BE(z3 + ((x) - Z3_RAM_STRT), (y))

/* Writes a value into Boot ROM, Kickstart ROM, Kickstart WOM or Extended ROM
 * in big endian format. Each write invalidates the cached Rom traits.
 */
#define WRITE_ROM_8(x,y)    { W8BE (rom + ((x) & romMask), (y)); romTraits.invalidate(); }
#define WRITE_ROM_16(x,y)   { W16BE(rom + ((x) & romMask), (y)); romTraits.invalidate(); }
#define WRITE_WOM_8(x,y)    { W8BE (wom + ((x) & womMask), (y)); womTraits.invalidate(); }
#define WRITE_WOM_16(x,y)   { W16BE(wom + ((x) & womMask), (y)); womTraits.invalidate(); }
#define WRITE_EXT_8(x,y)    { W8BE (ext + ((x) & extMask), (y)); extTraits.invalidate(); }
#define WRITE_EXT_16(x,y)   { W16BE(ext + ((x) & extMask), (y)); extTraits.invalidate(); }


class Memory final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Memory,
        .name           = "Memory",
        .description    = "Memory",
        .shell          = "mem"
    }};

    Options options = {

        Opt::MEM_CHIP_RAM,
        Opt::MEM_SLOW_RAM,
        Opt::MEM_FAST_RAM,
        Opt::MEM_MOBO_RAM,
        Opt::MEM_Z3_RAM,
        Opt::MEM_EXT_START,
        Opt::MEM_SLOW_RAM_DELAY,
        Opt::MEM_SLOW_RAM_MIRROR,
        Opt::MEM_UNMAPPING_TYPE,
        Opt::MEM_RAM_INIT_PATTERN,
        Opt::MEM_SAVE_ROMS
    };

    // Current configuration
    MemConfig config = {};

public:

    // Result of the latest inspection
    utl::Backed<MemInfo> info;
    utl::Backed<MemMetrics> metrics;


    //
    // Subcomponents
    //

public:

    MemoryDebugger debugger = MemoryDebugger(amiga);

    /* About
     *
     * There are 7 types of dynamically allocated memory:
     *
     *     rom: Read-only memory
     *          Holds a Kickstart Rom or a Boot Rom (A1000).

     *     wom: Write-once Memory
     *          If rom holds a Boot Rom, a wom is automatically created. It
     *          is the place where the A1000 stores the Kickstart loaded
     *          from disk.
     *
     *     ext: Extended Rom
     *          Such a Rom was added to newer Amiga models when the 512 KB
     *          Kickstart Rom became too small. It is emulated to support
     *          the Aros Kickstart replacement.
     *
     *    chip: Chip Ram
     *          Holds the memory which is shared by the CPU and the Amiga Chip
     *          set. The original Agnus chip is able to address 512 KB Chip
     *          memory. Newer models are able to address up to 2 MB.
     *
     *    slow: Slow Ram (aka Bogo Ram)
     *          This Ram is addressed by the same bus as Chip Ram, but it can
     *          used by the CPU only.
     *
     *    fast: Fast Ram
     *          Only the CPU can access this Ram. It is connected via a
     *          seperate bus and doesn't slow down the Chip set when the CPU
     *          addresses it.
     *
     *    mobo: Motherboard Ram
     *          32-bit Fast Ram on the motherboard of the A3000 and A4000,
     *          managed by Ramsey. It occupies the top of the 16 MB window
     *          $07000000 - $07FFFFFF and is visible to 32-bit CPUs only.
     *
     *      z3: Zorro III Ram
     *          32-bit Fast Ram on a Zorro III expansion board. It requires a
     *          motherboard with a Zorro III bus (A3000, A4000). Kickstart maps
     *          it into the Zorro III space, usually at $40000000.
     *
     * Each memory type is represented by three variables:
     *
     *    A pointer to the allocates memory.
     *    A variable storing the memory size in bytes (in MemConfig).
     *    A bit mask to emulate address mirroring.
     *
     * The following invariants hold:
     *
     *    pointer == nullptr <=> config.size == 0 <=> mask == 0
     *    pointer != nullptr <=> mask == config.size - 1
     *
     */
    u8 *rom;
    u8 *wom;
    u8 *ext;
    u8 *chip;
    u8 *slow;
    u8 *fast;
    u8 *mobo;
    u8 *z3;

    Buffer<u8> romAllocator = Buffer(&rom);
    Buffer<u8> womAllocator = Buffer(&wom);
    Buffer<u8> extAllocator = Buffer(&ext);
    Buffer<u8> chipAllocator = Buffer(&chip);
    Buffer<u8> slowAllocator = Buffer(&slow);
    Buffer<u8> fastAllocator = Buffer(&fast);
    Buffer<u8> moboAllocator = Buffer(&mobo);
    Buffer<u8> z3Allocator = Buffer(&z3);

    u32 romMask = 0;
    u32 womMask = 0;
    u32 extMask = 0;
    u32 chipMask = 0;

    // Traits of the installed Roms
    utl::Backed<RomTraits> romTraits;
    utl::Backed<RomTraits> womTraits;
    utl::Backed<RomTraits> extTraits;

    /* Indicates if the Kickstart Wom is writable. If an Amiga 1000 Boot Rom is
     * installed, a Kickstart WOM (Write Once Memory) is added automatically.
     * On startup, the WOM is unlocked which means that it is writable. During
     * the boot process, the WOM gets locked.
     */
    bool womIsLocked = false;
    
    /* The Amiga memory is divided into 256 banks of size 64KB. The following
     * tables indicate which memory type is seen in each bank by the CPU and
     * Agnus, respectively.
     * See also: updateMemSrcTables()
     */
    MemSrc cpuMemSrc[256];
    MemSrc agnusMemSrc[256];

    // The last value on the data bus
    u16 dataBus;

    // Statistics
    // MemMetrics _metrics = {};


    //
    // Methods
    //

public:
    
    Memory(Amiga& ref);

    Memory& operator= (const Memory& other) {

        CLONE(romAllocator)
        CLONE(womAllocator)
        CLONE(extAllocator)
        CLONE(chipAllocator)
        CLONE(slowAllocator)
        CLONE(fastAllocator)
        CLONE(moboAllocator)

        CLONE(womIsLocked)
        CLONE_ARRAY(cpuMemSrc)
        CLONE_ARRAY(agnusMemSrc)
        CLONE(dataBus)

        CLONE(romMask)
        CLONE(womMask)
        CLONE(extMask)
        CLONE(chipMask)

        CLONE(config)

        // The cloned memory has new content
        romTraits.invalidate();
        womTraits.invalidate();
        extTraits.invalidate();
        
        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    void _initialize() override;

    template <class T>
    void serialize(T& worker)
    {
        worker

        // << womIsLocked
        << cpuMemSrc
        << agnusMemSrc
        << dataBus;

        if (isResetter(worker)) return;

        worker

        << womIsLocked

        << romMask
        << womMask
        << extMask
        << chipMask

        << config.extStart
        << config.saveRoms
        << config.slowRamDelay
        << config.slowRamMirror
        << config.ramInitPattern
        << config.unmappingType;
    }

    void operator << (SerResetter &worker) override;
    void operator << (SerChecker &worker) override;
    void operator << (SerCounter &worker) override;
    void operator << (SerReader &worker) override;
    void operator << (SerWriter &worker) override;


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _powerOn() override;
    void _didReset(bool hard) override;


    //
    // Analyzing
    //

public:

    MemInfo cacheInfo() const;

private:
    
    void updateStats();
    

    //
    // Methods from Configurable
    //

public:
    
    const MemConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt option) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt option, i64 value) override;

    
    //
    // Controlling
    //
    
private:

    void _checkReady() const override;


    //
    // Allocating memory
    //
    
public:

    void allocChip(i32 bytes, bool update = true);
    void allocSlow(i32 bytes, bool update = true);
    void allocFast(i32 bytes, bool update = true);
    void allocMobo(i32 bytes, bool update = true);
    void allocZ3(i32 bytes, bool update = true);

    void deleteChip() { allocChip(0); }
    void deleteSlow() { allocSlow(0); }
    void deleteFast() { allocFast(0); }
    void deleteMobo() { allocMobo(0); }
    void deleteZ3() { allocZ3(0); }

    void allocRom(i32 bytes, bool update = true);
    void allocWom(i32 bytes, bool update = true);
    void allocExt(i32 bytes, bool update = true);

    void deleteRom() { allocRom(0); }
    void deleteWom() { allocWom(0); }
    void deleteExt() { allocExt(0); }

private:
    
    void alloc(Buffer<u8> &buf, isize bytes, bool update);
    void alloc(Buffer<u8> &buf, isize bytes, u32 &mask, bool update);


    //
    // Managing RAM
    //
    
public:

    // Check if a certain Ram is present
    bool hasChipRam() const { return chip != nullptr; }
    bool hasSlowRam() const { return slow != nullptr; }
    bool hasFastRam() const { return fast != nullptr; }
    bool hasMoboRam() const { return mobo != nullptr; }
    bool hasZ3Ram() const { return z3 != nullptr; }

    // Returns the size of a certain Ram in bytes
    isize chipRamSize() const { return config.chipSize; }
    isize slowRamSize() const { return config.slowSize; }
    isize fastRamSize() const { return config.fastSize; }
    isize moboRamSize() const { return config.moboSize; }
    isize z3RamSize() const { return config.z3Size; }
    isize ramSize() const { return config.chipSize + config.slowSize + config.fastSize + config.moboSize + config.z3Size; }

private:
    
    void fillRamWithInitPattern();

    
    //
    // Managing ROM
    //

public:

    // Queries ROM information
    static RomTraits getRomTraits(u32 crc);
    static RomTraits getRomTraits(const u8 *image, isize size);
    RomTraits getRomTraits() const;
    RomTraits getWomTraits() const;
    RomTraits getExtTraits() const;

    // Computes a CRC-32 checksum
    u32 romFingerprint() const;
    u32 extFingerprint() const;

    // Checks if a certain Rom is present
    bool hasRom() const { return rom != nullptr; }
    bool hasBootRom() const { return hasRom() && config.romSize <= KB(16); }
    bool hasKickRom() const { return hasRom() && config.romSize >= KB(256); }
    bool hasWom() const { return wom != nullptr; }
    bool hasExt() const { return ext != nullptr; }

    // Erases an installed Rom
    void eraseRom() { std::memset(rom, 0, config.romSize); romTraits.invalidate(); }
    void eraseWom() { std::memset(wom, 0, config.womSize); womTraits.invalidate(); }
    void eraseExt() { std::memset(ext, 0, config.extSize); extTraits.invalidate(); }
    
    // Installs a Boot Rom or Kickstart Rom
    void loadRom(class RomFile &file);
    void loadRom(const fs::path &path);
    void loadRom(const u8 *buf, isize len);
    
    // Installs a Kickstart expansion Rom
    void loadExt(class RomFile &file);
    void loadExt(const fs::path &path);
    void loadExt(const u8 *buf, isize len);

    /* Installs a Rom by checksum. The Rom is searched in the roms folder of
     * the current search path (the workspace, when a workspace is loaded),
     * then among the Roms the Rom manager has located on disk. Throws
     * ROM_NOT_FOUND if neither has it.
     */
    void loadRomCRC32(u32 crc);
    void loadExtCRC32(u32 crc);

    // Returns the file holding the Rom with the given checksum (see loadRomCRC32)
    fs::path locateRom(u32 crc) const;

    // Returns the name a Rom is stored under in a workspace ("roms/<CRC32>.rom")
    static fs::path romFileName(u32 crc);

    // Saves a Rom to disk
    void saveRom(const fs::path &path) const;
    void saveWom(const fs::path &path) const;
    void saveExt(const fs::path &path) const;

    // Fixes two bugs in Kickstart 1.2 expansion.library
    void patchExpansionLib();

    // Returns true iff the Rom is a ReKick image
    bool isRelocated();

    
    //
    // Maintaining the memory source table
    //
    
public:

    // Returns the memory source for a given address
    template <Accessor A> MemSrc getMemSrc(u32 addr);

    // Returns the CPU memory source for an address above the 24-bit space
    MemSrc getHiMemSrc(u32 addr) const;
    
    // Updates both memory source lookup tables
    void updateMemSrcTables();
    
    // Checks if an address belongs to a certain memory area
    bool inChipRam(u32 addr);
    bool inSlowRam(u32 addr);
    bool inFastRam(u32 addr);
    bool inMoboRam(u32 addr);
    bool inZ3Ram(u32 addr);
    bool inRam(u32 addr);
    bool inRom(u32 addr);
    bool isUnmapped(u32 addr);

private:

    // Called inside updateMemSrcTables()
    void updateCpuMemSrcTable();
    void updateAgnusMemSrcTable();

    // Checks whether Agnus is able to access Slow Ram
    bool slowRamIsMirroredIn() const;


    //
    // Accessing memory
    //
    
public:

    template <Accessor acc, MemSrc src> u8 peek8(u32 addr);
    template <Accessor acc, MemSrc src> u16 peek16(u32 addr);
    template <Accessor acc, MemSrc src> u32 peek32(u32 addr);
    template <Accessor acc, MemSrc src> u8 spypeek8(u32 addr) const;
    template <Accessor acc, MemSrc src> u16 spypeek16(u32 addr) const;
    template <Accessor acc, MemSrc src> u32 spypeek32(u32 addr) const;
    template <Accessor acc> u8 peek8(u32 addr);
    template <Accessor acc> u16 peek16(u32 addr);
    template <Accessor acc> u32 peek32(u32 addr);
    template <Accessor acc> u8 spypeek8(u32 addr) const;
    template <Accessor acc> u16 spypeek16(u32 addr) const;
    template <Accessor acc> u32 spypeek32(u32 addr) const;
    template <Accessor acc> void spypeek(u32 addr, isize len, u8 *buf) const;

    template <Accessor acc, MemSrc src> void poke8(u32 addr, u8 value);
    template <Accessor acc, MemSrc src> void poke16(u32 addr, u16 value);
    template <Accessor acc, MemSrc src> void poke32(u32 addr, u32 value);
    template <Accessor acc> void poke8(u32 addr, u8 value);
    template <Accessor acc> void poke16(u32 addr, u16 value);
    template <Accessor acc> void poke32(u32 addr, u32 value);

    // Returns the DSACK bits the CPU sees at the given address
    u8 dsack(u32 addr) const;

    // Indicates whether the system inhibits caching at the given address (CIIN)
    bool ciin(u32 addr) const;

private:

    // Accesses an address above the 24-bit space (32-bit CPUs only)
    u8 peekHi8(u32 addr);
    u16 peekHi16(u32 addr);
    u32 peekHi32(u32 addr);
    u16 spypeekHi16(u32 addr) const;
    void pokeHi8(u32 addr, u8 value);
    void pokeHi16(u32 addr, u16 value);
    void pokeHi32(u32 addr, u32 value);

public:

    
    //
    // Accessing the CIA space
    //
    
    /* Returns the CIA select lines for an address. The lines are active low.
     * Bit 0 selects CIA-A and bit 1 selects CIA-B.
     */
    u32 ciaSelect(u32 addr) const;

    u8 peekCIA8(u32 addr);
    u16 peekCIA16(u32 addr);
    
    u8 spypeekCIA8(u32 addr) const;
    u16 spypeekCIA16(u32 addr) const;
    
    void pokeCIA8(u32 addr, u8 value);
    void pokeCIA16(u32 addr, u16 value);


    //
    // Accessing the RTC space
    //
    
    u8 peekRTC8(u32 addr) const;
    u16 peekRTC16(u32 addr) const;
    
    void pokeRTC8(u32 addr, u8 value);
    void pokeRTC16(u32 addr, u16 value);

    
    //
    // Accessing the custom chip space
    //
    
    u16 peekCustom16(u32 addr);
    u16 peekCustomFaulty16(u32 addr);
    
    u16 spypeekCustom16(u32 addr) const;

    template <Accessor s> void pokeCustom16(u32 addr, u16 value);
    
    
    //
    // Patching Ram or Rom
    //
    
    // Modifies Ram or Rom without causing side effects
    template <MemSrc src> void patch(u32 addr, u8 value);
    void patch(u32 addr, u8 value);
    void patch(u32 addr, u16 value);
    void patch(u32 addr, u32 value);
    void patch(u32 addr, const u8 *buf, isize len);


    //
    // Perfoming periodic tasks
    //

    // Finishes up the current frame
    void eofHandler();


    //
    // Debugging
    //
    
public:

    // Searches RAM and ROM for a certain byte sequence
    std::vector <u32> search(u64 pattern, isize bytes);
    std::vector <u32> search(auto pattern) { return search(pattern, isize(sizeof(pattern))); }
};

}
