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

#include "VAmigaTypes.h"
#include "CoreError.h"
#include "Snapshot.h"
#include "utl/types/UUID.h"
#include "Manifest.h"
#include <array>
#include <functional>
#include <map>
#include <span>

namespace retro::vault::amiga { class FileSystem; }

namespace vamiga {



/* Thread safety
 *
 * The functions of this API must be called from a user thread, i.e., from any
 * thread except the emulator thread. Simple queries (get(), isRunning(),
 * isPoweredOn(), isWarping(), ...) read the current value without
 * synchronizing with the emulator thread, so a value that is read while the
 * emulator runs may be outdated at once. The functions that return the state
 * of a component come in two flavors: getInfo() (and getMetrics())
 * reads the live state and is only consistent while the emulator is paused or
 * suspended. getCachedInfo() (and getCachedMetrics())
 * returns the most recent snapshot recorded by the emulator thread and is the
 * one to use while the emulator runs.
 */

/* Error handling
 *
 * Functions of this API report failures by throwing exceptions that are
 * derived from class Error:
 *
 *   CoreError  : The request does not match the state of the emulator, e.g.,
 *                an invalid option value, a missing ROM, or an emulator thread
 *                that cannot carry out the request (see CoreError).
 *   IOError    : A file could not be accessed.
 *   MediaError : A ROM, snapshot, disk image or similar file is invalid or
 *                not supported.
 *
 * Functions that hand a request to the emulator thread asynchronously (the
 * ones with the suffix "Async" and the input events) cannot report failures
 * that occur later on the emulator thread. Use the blocking counterpart if
 * the result matters.
 */

/* Threading
 *
 * Functions of this API are called from threads other than the emulator
 * thread. Requests that change the state of the emulator are carried out on
 * the emulator thread, in the order in which they arrive:
 *
 *   plain name : The function waits until the emulator thread has carried
 *                out the request and passes on failures as exceptions. It
 *                throws a CoreError if the emulator thread has not been
 *                launched (see launch()).
 *   "Async"    : The function queues the request and returns at once.
 *   input      : Keyboard, mouse, joystick and RetroShell input is queued.
 *
 * Functions that only read the state of the emulator or export it to a file
 * (e.g., dump, disassemble, saveSnapshot) suspend the emulator thread for the
 * duration of the call instead. A thread can also suspend the emulator
 * itself with suspend() and resume().
 */

//
// Base class for all APIs
//

/// Base class of all APIs.
class API {

    friend class VAmiga;
    friend struct SuspendResume;

protected:

    /// Pointer to the emulator instance this API object operates on.
    class Emulator *emu = nullptr;

public:

    API() { }
    /// Creates an API object that operates on the given emulator.
    API(Emulator *emu) : emu(emu) { }

    /** @brief  Suspends the emulator thread
     *
     *  Blocks until the emulator thread has stopped at a safe point, i.e.,
     *  it is neither computing a frame nor processing its command queue. The
     *  call can be nested: the thread continues once resume() has been called
     *  as often as suspend(). Use it to read or modify the state of a
     *  component that is not protected by the API itself.
     *
     *  Only one thread can hold a suspension at a time. Another thread that
     *  calls suspend(), or a blocking API function that waits for the
     *  emulator thread, waits until the holder has resumed the emulator.
     *  The holder itself must not call such a function, because it would wait
     *  for itself: they throw a CoreError, and so does halt(). Do not call
     *  suspend() from the emulator thread.
     */
    void suspend() const;

    /** @brief  Resumes the emulator thread after a call to suspend()
     */
    void resume() const;
};

//
// Components
//

/** @brief  Describes the RVM a machine is stored in (see AmigaAPI::getRVMInfo)
 *
 *  This is a copy. It does not change when the RVM is written later.
 */
struct RVMInfo {

    /// The path of the RVM
    std::filesystem::path path;

    /// The RVM's manifest (name, snapshots, screenshots, ...)
    retro::vault::Manifest manifest;
};

/// API of the Amiga as a whole.
class AmigaAPI : public API {

    friend class VAmiga;
    
    class Amiga *amiga = nullptr;

public:
    
    /// @name Analyzing the emulator
    /// @{

    /** @brief  Returns the component's current configuration.
     */
    const AmigaConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const AmigaInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const AmigaInfo &getCachedInfo() const;
    
    /** @brief  Prints debug information about the component
     *
     *  @param  category    Debug information category
     *  @param  os Output stream
     */
    void dump(Category category, std::ostream &os) const;


    /// @}
    /// @name Accessing the message queue
    /// @{

    /** @brief  Reads a message from the message queue
     *
     *  @param  msg         The returned message (if any)
     *  @param  exception   The exception the message reports (null if none)
     *  @return True if a message could be read, false if the queue was empty
     */
    bool getMsg(Message &msg, std::exception_ptr &exception);


    /// @}
    /// @name Working with virtual machines
    /// @{

    /** @brief  Describes the RVM the machine is stored in
     *
     *  @return A copy of the RVM's path and manifest, or nothing if the
     *          machine has not been stored in an RVM yet.
     */
    std::optional<RVMInfo> getRVMInfo() const;

    /** @brief  Checks whether an option is part of a workspace
     *
     *  Workspace scripts set these options, and loading a workspace resets
     *  them. The others (e.g., the settings of the host) stay untouched. A
     *  GUI can use this to decide whether a configuration change needs to
     *  be saved.
     */
    bool isWorkspaceOption(Opt opt) const;

    /** @brief  Loads a virtual machine
     *
     *  Opens the RVM, which becomes the machine's RVM, then loads its
     *  workspace. If a snapshot is given, it is restored afterwards. The GUI
     *  is told with an RVM_CHANGED message. Nothing changes if the RVM cannot
     *  be opened or has no such snapshot.
     *
     *  @param  path        Path of the RVM
     *  @param  snapshot    UUID of a snapshot to restore (optional)
     *
     *  @throw Error if the RVM cannot be opened or has no such snapshot.
     */
    void loadVm(const std::filesystem::path &path, const utl::UUID &snapshot = {});

    /** @brief  Saves the machine into its RVM ("Save")
     *
     *  Saves the workspace and updates the manifest. This is the same as
     *  hibernate(true, false). The GUI is told with a HIBERNATED message at
     *  the end.
     *
     *  @throw Error if the machine has no RVM yet, or if the RVM is
     *  read-only or cannot be written.
     */
    void saveVm() const;

    /** @brief  Asynchronous version of saveVm()
     *
     *  Queues the request and returns at once. A failure is reported by the
     *  HIBERNATED message, which carries the exception.
     */
    void saveVmAsync() const;

    /** @brief  Saves the machine into a new RVM ("Save As")
     *
     *  Creates the RVM, saves the workspace into it and takes the snapshots
     *  and screenshots of the current RVM along. Then the new RVM becomes the
     *  machine's RVM, which is reported by an RVM_CHANGED message. The GUI is
     *  told with a HIBERNATED message at the end. If the path names the
     *  current RVM, this is the same as saveVm(). To add a snapshot, call
     *  saveSnapshot() afterwards.
     *
     *  @param  path        Path of the new RVM (".rvm" is added if missing)
     *
     *  @throw Error if another item exists under the path (VM_EXISTS), or if
     *  the RVM cannot be written. Nothing changes in this case.
     */
    void saveVmAs(const std::filesystem::path &path) const;

    /** @brief  Asynchronous version of saveVmAs()
     *
     *  Queues the request and returns at once. A failure is reported by the
     *  HIBERNATED message, which carries the exception.
     */
    void saveVmAsAsync(const std::filesystem::path &path) const;

    /** @brief  Saves the workspace and/or a snapshot into the machine's RVM
     *
     *  Saves the workspace (if workspace is true) and a snapshot including a
     *  screenshot (if snapshot is true), and updates the manifest. The
     *  workspace is saved first, so that the snapshot records the files the
     *  hard drives have moved to. The GUI is told with a SNAPSHOT_SAVED
     *  message as soon as the snapshot is saved, and with a HIBERNATED
     *  message at the end, even if nothing was requested.
     *
     *  @throw Error if the machine has no RVM yet, or if the RVM is
     *  read-only or cannot be written.
     */
    void hibernate(bool workspace, bool snapshot) const;

    /** @brief  Asynchronous version of hibernate()
     *
     *  Queues the request and returns at once. A failure is reported by the
     *  HIBERNATED message, which carries the exception.
     */
    void hibernateAsync(bool workspace, bool snapshot) const;

    /// @}
    /// @name Working with workspaces and snapshots
    /// @{

    /** @brief  Loads a workspace.
     *
     *  @param  path    Path to a workspace folder
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void loadWorkspace(const std::filesystem::path &path);


    /** @brief  Takes a snapshot
     *
     *  @param  compressor   The snapshot compression method
     *
     *  @return A pointer to the created Snapshot object.
     *
     *  @note   The function transfers the ownership to the caller. It is
     *          his responsibility of the caller to free the object.
     */
    std::unique_ptr<Snapshot> takeSnapshot(utl::Compressor compressor);

    /** @brief  Saves snapshots into the machine's RVM at a later time
     *
     *  @param  compressor   The snapshot compression method
     *  @param  delay        Delay in seconds (1 to 65535)
     *  @param  repeat       If true, snapshots are taken continuously
     *
     *  @note   Each snapshot is reported with a SNAPSHOT_SAVED message, which
     *          carries the exception if saving failed. A failure ends the
     *          series. The RVM keeps the newest getSnapshotLimit() snapshots. A snapshot that is due while the machine has no RVM is
     *          skipped (see saveVm).
     */
    void scheduleSnapshot(utl::Compressor compressor, isize delay, bool repeat = false);

    /** @brief  Cancels scheduled snapshots
     */
    void cancelScheduledSnapshots();

    /** @brief  Loads a snapshot.
     *
     *  @param  snapshot    Reference to a snapshot
     */
    void loadSnapshot(const Snapshot &snapshot);

    /** @brief  Loads a snapshot
     *
     *  @param  path    Source path
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void loadSnapshot(const std::filesystem::path &path);
    /** @brief  Asynchronous version of loadSnapshot(): queues the request and returns at once.
     *
     *  Success and failure are both reported by the usual message
     *  (SNAPSHOT_RESTORED). If the request failed, the message carries the exception.
     */
    void loadSnapshotAsync(const std::filesystem::path &path);

    /** @brief  Loads a snapshot of the machine's RVM asynchronously
     *
     *  @param  uuid    The snapshot's UUID in the RVM's manifest
     *
     *  Success and failure are both reported by the SNAPSHOT_RESTORED
     *  message. The request fails if the machine has no RVM or if the RVM
     *  has no snapshot with this UUID.
     */
    void loadSnapshotAsync(const utl::UUID &uuid);

    /** @brief  Saves a snapshot to disk.
     *
     *  @param  path        Destination path
     *  @param  compressor  Compression method
     *
     *  @throw Error if the file cannot be written.
     *  @note   No message is sent: SNAPSHOT_SAVED reports snapshots that are
     *          saved into the machine's RVM.
     */
    void saveSnapshot(const std::filesystem::path &path, utl::Compressor compressor) const;

    /** @brief  Saves a snapshot, including a screenshot, into the machine's RVM
     *
     *  Queues the request and returns at once. The snapshot is added to the
     *  manifest, and the RVM is persisted. The oldest snapshots are deleted
     *  beyond getSnapshotLimit(). Success and failure are both reported by the
     *  SNAPSHOT_SAVED message, which reports every snapshot that goes into
     *  the machine's RVM (e.g., from RetroShell, too). The request fails if
     *  the machine has no RVM or if the RVM is read-only.
     */
    void saveSnapshotAsync(utl::Compressor compressor) const;

    /** @brief  Deletes a snapshot from the machine's RVM
     *
     *  @throw  Error if the machine has no RVM or if the RVM is read-only.
     */
    void removeSnapshot(const utl::UUID &uuid);

    /** @brief  Returns the number of snapshots an RVM keeps by default
     */
    static isize defaultSnapshotLimit();

    /** @brief  Gets or sets the number of snapshots an RVM keeps
     *
     *  Adding a snapshot to a full RVM deletes the oldest one. A new limit
     *  takes effect when the next snapshot is added.
     *
     *  @throw  Error if the limit is smaller than 1 (setter).
     */
    isize getSnapshotLimit() const;
    void setSnapshotLimit(isize limit);

    /** @brief  Stores a screenshot in the machine's RVM
     *
     *  @param  data        The encoded image (e.g., the bytes of a PNG file)
     *  @param  size        Size of the image in bytes
     *  @param  extension   File extension without the dot (e.g., "png")
     *
     *  The image is saved in the RVM's screenshots folder under a name
     *  derived from the current date and time, and listed in the manifest.
     *  The request is carried out on the emulator thread, so it does not
     *  interfere with snapshots being saved into the same RVM.
     *
     *  @return The UUID of the new screenshot
     *  @throw  Error if the machine has no RVM, or if the RVM is read-only or
     *          cannot be written.
     */
    utl::UUID saveScreenshot(const u8 *data, isize size, const std::string &extension);

    /** @brief  Deletes a screenshot from the machine's RVM
     *
     *  @param  uuid    The screenshot's UUID in the RVM's manifest
     *
     *  @throw  Error if the machine has no RVM, or if the RVM is read-only or
     *          cannot be written.
     */
    void removeScreenshot(const utl::UUID &uuid);



    /// @}
    /// @name Auto-inspecting components
    /// @{

    /** @brief  Gets the current auto-inspection mask
     *  The GUI utilizes Auto-Inspection to display life updates of the internal
     *  emulator state in the Inspector panel. As soon as an auto-inspection
     *  mask is set, the emulator caches the internal states of the inspected
     *  components at periodic intervals. The inspected components are
     *  specified as a bit mask.
     *
     *  @return A bit mask indicating the components under inspection
     */
    u64 getAutoInspectionMask() const;

    /** @brief  Sets the current auto-inspection mask
     *
     *  Each bit selects one component class (the bit position is the numeric
     *  value of the Class entry). A component's getCachedInfo() and
     *  getCachedMetrics() only return up-to-date snapshots while its class is
     *  selected.
     *
     *  Example: The following call enables auto-inspections for the CIA chips
     *  and Paula:
     *  setAutoInspectionMask(1LL << long(Class::CIA) | 1LL << long(Class::Paula));
     *
     *  @param  mask A bit mask indicating the components under inspection
     */
    void setAutoInspectionMask(u64 mask);

    /// Asynchronous version of setAutoInspectionMask(): queues the request and returns at once.
    void setAutoInspectionMaskAsync(u64 mask);
    
    /// @}
};


//
// Agnus
//

/// API of the X-Ray visualizer.
class XRayAPI : public API {

    friend class VAmiga;
    
    class XRay *xray = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const XRayConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const XRayInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const XRayInfo &getCachedInfo() const;
};

/// API of the logic analyzer.
class LogicAnalyzerAPI : public API {

    friend class VAmiga;
    
    class LogicAnalyzer *logicAnalyzer = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const LogicAnalyzerConfig &getConfig() const;
    
    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const LogicAnalyzerInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const LogicAnalyzerInfo &getCachedInfo() const;

    /** @brief  Returns the number of samples held in the signal trace.
     */
    isize getTraceCount() const;

    /** @brief  Returns a sample from the signal trace.
     *  @param  nr  Sample number (0 = most recent sample).
     */
    LogicAnalyzerSample getTraceSample(isize nr) const;
};

/// API of the Blitter.
class BlitterAPI : public API {

    friend class VAmiga;
    
    class Blitter *blitter = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const BlitterConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const BlitterInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const BlitterInfo &getCachedInfo() const;
};

//
// Guards (breakpoints, watchpoints, ...)
//

/** Guards API
 *
 *  Gives access to one list of guards (breakpoints, watchpoints, catchpoints, or beamtraps). The functions that modify the
 *  list come in two flavors, following the usual scheme of the API:
 *
 *  - The plain functions (e.g., setAt()) return when the emulator thread has
 *    carried out the request. A failure throws the corresponding exception
 *    (e.g., if a guard to remove does not exist). They throw
 *    CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot carry
 *    out the request, because it has not been launched yet, is halted or
 *    suspended, or if they are called from the emulator thread itself.
 *  - The functions with the Async suffix (e.g., setAtAsync()) queue the
 *    request and return at once. A failure is not reported to the caller.
 *    The change shows up in the query functions only after the emulator
 *    thread has carried it out (see sync()).
 */
class GuardsAPI : public API {

    friend class VAmiga;
    
    // The guard list this API operates on
    GuardType type = GuardType::BREAKPOINT;

    class GuardList *guards = nullptr;

public:

    /** @brief  Returns the number of guards in the guard list.
     */
    isize elements() const;

    /** @brief  Returns information about a guard.
     *  @param  nr      Number of the guard in the guard list
     *  @return A copy of the guard's state, or nothing if it does not exist.
     */
    std::optional<GuardInfo> guardNr(isize nr) const;

    /** @brief  Returns information about a guard.
     *  @param  target  The target of the guard to query
     *  @return A copy of the guard's state, or nothing if the target is not guarded.
     */
    std::optional<GuardInfo> guardAt(u32 target) const;

    /** @brief  Sets a guard.
     *  @param  target  The observed target. For breakpoints and watchpoints, the target is a memory address. For catchpoints, the target is a vector number (interrupts or traps).
     *  @param  ignores If a value greater zero is given, the guard has to be hit the specified number of times until program execution is paused.
     */
    void setAt(u32 target, isize ignores = 0);

    /// Asynchronous version of setAt(): queues the request and returns at once.
    void setAtAsync(u32 target, isize ignores = 0);

    /** @brief  Relocates a guard.
     *  @param  nr      Number of the guard in the guard list
     *  @param  target  New target
     */
    void moveTo(isize nr, u32 target);

    /// Asynchronous version of moveTo(): queues the request and returns at once.
    void moveToAsync(isize nr, u32 target);

    /** @brief  Deletes a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    void remove(isize nr);

    /// Asynchronous version of remove(): queues the request and returns at once.
    void removeAsync(isize nr);

    /** @brief  Deletes a guard.
     *  @param  target  The target of the guard to be deleted.
     */
    void removeAt(u32 target);

    /// Asynchronous version of removeAt(): queues the request and returns at once.
    void removeAtAsync(u32 target);

    /** @brief  Deletes all guards.
     */
    void removeAll();

    /// Asynchronous version of removeAll(): queues the request and returns at once.
    void removeAllAsync();

    /** @brief  Enables a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    void enable(isize nr);

    /// Asynchronous version of enable(): queues the request and returns at once.
    void enableAsync(isize nr);

    /** @brief  Enables a guard.
     *  @param  target  The target of the guard to be enabled
     */
    void enableAt(u32 target);

    /// Asynchronous version of enableAt(): queues the request and returns at once.
    void enableAtAsync(u32 target);

    /** @brief  Enables all guards.
     */
    void enableAll();

    /// Asynchronous version of enableAll(): queues the request and returns at once.
    void enableAllAsync();

    /** @brief  Disables a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    void disable(isize nr);

    /// Asynchronous version of disable(): queues the request and returns at once.
    void disableAsync(isize nr);

    /** @brief  Disables a guard.
     *  @param  target  The target of the guard to be disabled
     */
    void disableAt(u32 target);

    /// Asynchronous version of disableAt(): queues the request and returns at once.
    void disableAtAsync(u32 target);

    /** @brief  Disables all guards.
     */
    void disableAll();

    /// Asynchronous version of disableAll(): queues the request and returns at once.
    void disableAllAsync();

    /** @brief  Enables a disabled guard and disables an enabled one.
     *  @param  nr      Number of the guard in the guard list
     */
    void toggle(isize nr);

    /// Asynchronous version of toggle(): queues the request and returns at once.
    void toggleAsync(isize nr);

};

/// API of the Copper.
class CopperAPI : public API {

    friend class VAmiga;
    
    class Copper *copper = nullptr;

public:

    /// The Copper breakpoints
    GuardsAPI breakpoints;
    /// The Copper watchpoints
    GuardsAPI watchpoints;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const CopperInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const CopperInfo &getCachedInfo() const;

    /** @brief  Disassembles a Copper instruction.
     *  @param  list     The Cooper list to take the instruction from
     *  @param  offset   Offset of the instruction relative to the start of the
     *                   list.
     *  @param  symbolic The output format. The flag indicates whether the
     *                   instruction should be be disassembled in symbolic,
     *                   human-readable form or in raw form as a sequence of
     *                   numbers.
     *  @param  numbers  The number format
     */
    string disassemble(isize list, isize offset, bool symbolic,
                       DasmNumbers numbers = DasmNumbers::HEX) const;

    /** @brief  Disassembles a Copper instruction.
     *  @param  addr     The address of the Cooper instruction in memory.
     *  @param  symbolic Output format.
     *  @param  numbers  The number format
     */
    string disassemble(u32 addr, bool symbolic,
                       DasmNumbers numbers = DasmNumbers::HEX) const;

    /** @brief  Checks whether a Copper instruction is illegal.
     *          A Copper instruction is classified as illegal if it is tries
     *          custom chip register it has no access to.
     *  @param  addr     The address of the Cooper instruction in memory.
     */
    bool isIllegalInstr(u32 addr) const;
};

/// API of the Agnus chip.
class AgnusAPI : public API {

    friend class VAmiga;
    
    class Agnus *agnus = nullptr;

public:
    
    /// The Copper coprocessor
    CopperAPI copper;
    /// The Blitter
    BlitterAPI blitter;
    /// X-Ray (debug visualization of the bus activity)
    XRayAPI xray;
    /// Logic analyzer
    LogicAnalyzerAPI logicAnalyzer;
    /// Beam traps (halt the emulator at a specific beam position)
    GuardsAPI beamtraps;
    
    /** @brief  Returns the component's current configuration.
     */
    const AgnusConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const AgnusInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const AgnusInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the components.
     *
     *  getMetrics() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedMetrics()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const AgnusMetrics &getMetrics() const;
    /// Returns the most recent metrics snapshot recorded by the emulator thread (see getMetrics()).
    const AgnusMetrics &getCachedMetrics() const;

    /** @brief  Provides details about the currently selected chip revision.
     */
    const AgnusTraits getTraits() const;
};


//
// CIA
//

/// API of a CIA chip.
class CIAAPI : public API {

    friend class VAmiga;
    
    class CIA *cia = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const CIAConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const CIAInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const CIAInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the components.
     */
    const CIAMetrics &getMetrics() const;
    /// Returns the most recent metrics snapshot recorded by the emulator thread (see getMetrics()).
    const CIAMetrics &getCachedMetrics() const;
};


//
// CPU
//

namespace moira { class Guards; class Debugger; }

/// API of the CPU debugger (disassembler and dumps).
class CPUDebuggerAPI : public API {

    friend class VAmiga;
    
    class CPU *cpu = nullptr;

public:

    /** @brief  Returns the number of instructions in the record buffer.
     *  @note   The record buffer is only filled in track mode. To save
     *          computation time, the GUI enables track mode when the CPU
     *          inspector is opened and disables track mode when it is
     *          closed.
     */
    isize loggedInstructions() const;

    /** @brief  Empties the record buffer.
     */
    void clearLog();

    /** @brief  Disassembles an instruction.
     *  @param  addr    Address of the instruction to disassemble
     *  @param  fmt     String defining the output format. The directives are
     *                  %p (address), %b (instruction words), %i (instruction),
     *                  %f (status register flags), %Nd (data register DN) and
     *                  %Na (address register AN, N = 0 ... 7). A number in
     *                  front of %p, %b, %i, or %f pads the output with spaces
     *                  to the given width. The register directives show the
     *                  current register contents.
     *  @param  len     If given, receives the length of the instruction in bytes.
     *  @return The disassembled text.
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the format string is invalid.
     */
    string disassemble(u32 addr, const string &fmt, isize *len = nullptr) const;

    /** @brief  Disassembles an instruction in a certain number format.
     *  @param  numbers Number format of all printed numbers. The other variant
     *                  uses the format selected by CPU_DASM_NUMBERS for the
     *                  instruction (%i) and prints everything else, such as
     *                  addresses (%p) and instruction words (%b), in
     *                  hexadecimal.
     */
    string disassemble(u32 addr, const string &fmt, isize *len, DasmNumbers numbers) const;

    /** @brief  Disassembles an instruction from the log buffer.
     *  @param  nr      Index of the instruction in the record buffer
     *  @param  fmt     String defining the output format (see disassemble()).
     *                  The register directives show the register contents at
     *                  the time the instruction was recorded.
     *  @param  len     If given, receives the length of the instruction in bytes.
     *  @return The disassembled text.
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the format string is invalid.
     */
    string disassembleRecorded(isize nr, const string &fmt, isize *len = nullptr) const;

    /** @brief  Disassembles an instruction from the log buffer in a certain
     *          number format (see disassemble()).
     */
    string disassembleRecorded(isize nr, const string &fmt, isize *len, DasmNumbers numbers) const;

    /** @brief  Returns the name of an exception vector
     *  @param  i       Vector number (0 ... 255)
     *  @return A readable name (e.g., "Bus error"), or "Reserved" or a
     *          generic name for vectors without a fixed meaning.
     */
    string vectorName(isize i) const;
};

/// API of the CPU.
class CPUAPI : public API {

    friend class VAmiga;
    
    class CPU *cpu = nullptr;

public:

    /// The CPU debugger
    CPUDebuggerAPI debugger;
    /// The CPU breakpoints
    GuardsAPI breakpoints;
    /// The CPU watchpoints
    GuardsAPI watchpoints;
    /// The CPU catchpoints
    GuardsAPI catchpoints;

    /** @brief  Returns the component's current configuration.
     */
    const CPUConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const CPUInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const CPUInfo &getCachedInfo() const;
};

/// API of the Denise chip.
class DeniseAPI : public API {

    friend class VAmiga;
    
    class Denise *denise = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const DeniseConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const DeniseInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const DeniseInfo &getCachedInfo() const;
};


//
// Memory
//

/// API of the memory debugger (dumps and searches).
class MemoryDebuggerAPI : public API {

    friend class VAmiga;
    
    class Memory *mem = nullptr;

public:
    
    /// @name Debugging memory
    /// @{

    /**  @brief  Returns the memory source for a given address
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the accessor is invalid.
     */
    MemSrc getMemSrc(Accessor src, u32 addr) const;
    
    /** @brief  Returns the name of the custom chip register an address selects
     *
     *  The address is decoded whether or not it names a register, so this is
     *  only meaningful for an address getMemSrc() reports as CUSTOM.
     */
    const char *regName(u32 addr) const;

    /** @brief  Reads a value from memory without causing side effects.
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the accessor is invalid.
     */
    u8 spypeek8(Accessor src, u32 addr) const;
    /// Reads a 16 bit value from memory without causing side effects (see spypeek8()).
    u16 spypeek16(Accessor src, u32 addr) const;

    /** @brief  Returns a string of characters for a portion of memory.
     *
     *  @param  src     The accessor used to read the bytes.
     *  @param  addr    First address to dump.
     *  @param  bytes   Number of bytes to dump.
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the accessor is invalid.
     */
    string ascDump(Accessor src, u32 addr, isize bytes) const;

    /** @brief  Returns a string of numbers for a portion of memory.
     *
     *  hexDump() shows the bytes as hexadecimal numbers, memDump() as
     *  hexadecimal numbers followed by characters. Each group of 'sz' bytes
     *  forms one number and is followed by a space.
     *
     *  @param  src     The accessor used to read the bytes.
     *  @param  addr    First address to dump.
     *  @param  bytes   Number of bytes to dump.
     *  @param  sz      Group size in bytes (1, 2, or 4).
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the accessor is invalid.
     */
    string hexDump(Accessor src, u32 addr, isize bytes, isize sz = 1) const;
    /// Returns a memory dump that includes a text column (see hexDump()).
    string memDump(Accessor src, u32 addr, isize bytes, isize sz = 1) const;

    /// @}
};

/// API of the memory.
class MemoryAPI : public API {

    friend class VAmiga;
    
    class Memory *mem = nullptr;

public:
    
    /// The memory debugger
    MemoryDebuggerAPI debugger;

    /// @name Analying the component
    /// @{

    /** @brief  Returns the component's current configuration.
     */
    const MemConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const MemInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const MemInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the components.
     *
     *  getMetrics() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedMetrics()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const MemMetrics &getMetrics() const;
    /// Returns the most recent metrics snapshot recorded by the emulator thread (see getMetrics()).
    const MemMetrics &getCachedMetrics() const;

    /** @brief  Provides details about the installed ROM, WOM, or ROM extension.
     */
    retro::vault::RomTraits getRomTraits() const;
    /// Returns the traits of the installed WOM (see getRomTraits()).
    retro::vault::RomTraits getWomTraits() const;
    /// Returns the traits of the installed ROM extension (see getRomTraits()).
    retro::vault::RomTraits getExtTraits() const;

    /// @}
    /// @name Handling ROMs
    /// @{

    /** @brief  Loads a ROM from a file
     *          The ROM type is determined automatically.
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void loadRom(const std::filesystem::path &path);
    /// Loads a ROM extension from a file (see loadRom()).
    void loadExt(const std::filesystem::path &path);
    /** @brief  Asynchronous version of loadRom() and loadExt(): queues the request and returns at once.
     *
     *  Success and failure are both reported by a ROM_LOADED message. If the
     *  request failed, the message carries the exception.
     */
    void loadRomAsync(const std::filesystem::path &path);
    /// Asynchronous version of loadExt(): queues the request and returns at once.
    void loadExtAsync(const std::filesystem::path &path);

    /** @brief  Loads a ROM provided by a memory buffer
     *
     *  @throw Error if the data is not valid.
     */
    void loadRom(const u8 *buf, isize len);
    /// Loads a ROM extension from a memory buffer (see loadRom()).
    void loadExt(const u8 *buf, isize len);

    /** @brief  Saves a Rom to disk
     *
     *  @throw Error if the file cannot be written.
     */
    void saveRom(const std::filesystem::path &path);
    /// Saves the WOM to disk (see saveRom()).
    void saveWom(const std::filesystem::path &path);
    /// Saves the ROM extension to disk (see saveRom()).
    void saveExt(const std::filesystem::path &path);

    /** @brief  Removes a ROM
     */
    void deleteRom();
    /// Removes the WOM (see deleteRom()).
    void deleteWom();
    /// Removes the ROM extension (see deleteRom()).
    void deleteExt();

    /// @}
    /// @name Handling the NVRAM
    /// @{

    /** @brief  Assigns a file to the NVRAM of the CD32
     *
     *  The CD32 stores high scores and saved games in the NVRAM. If the file
     *  exists, its contents is read in. All later changes are written back
     *  immediately. Without a file, the contents is lost when the emulator
     *  instance is deleted.
     */
    void setNvramPath(const std::filesystem::path &path);

    /** @brief  Assigns a file to the battery-backed memory of the CDTV
     *
     *  The CDTV stores bookmarks and preferences in this memory. If the file
     *  exists, its contents is read in. All later changes are written back at
     *  the end of the current frame. Without a file, the contents is lost when
     *  the emulator instance is deleted.
     */
    void setBatteryRamPath(const std::filesystem::path &path);

    /// @}
};

//
// Paula
//

/// API of an audio channel of Paula.
class AudioChannelAPI : public API {

    friend class VAmiga;
    isize channel = 0;
    
    class Paula *paula = nullptr;

public:
    
    /// Creates the API object for the given audio channel (0 ... 3).
    AudioChannelAPI(isize channel) : API(), channel(channel) { }

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const StateMachineInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const StateMachineInfo &getCachedInfo() const;
};

/// API of the disk controller.
class DiskControllerAPI : public API {

    friend class VAmiga;
    
    class DiskController *diskController = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const DiskControllerConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const DiskControllerInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const DiskControllerInfo &getCachedInfo() const;
};

/// API of the UART.
class UARTAPI : public API {

    friend class VAmiga;
    
    class UART *uart = nullptr;

public:
    
    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const UARTInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const UARTInfo &getCachedInfo() const;
};

/// API of the Paula chip.
class PaulaAPI : public API {

    friend class VAmiga;
    
    class Paula *paula = nullptr;

public:
    
    /// Audio channel 0
    AudioChannelAPI audioChannel0 = AudioChannelAPI(0);
    /// Audio channel 1
    AudioChannelAPI audioChannel1 = AudioChannelAPI(1);
    /// Audio channel 2
    AudioChannelAPI audioChannel2 = AudioChannelAPI(2);
    /// Audio channel 3
    AudioChannelAPI audioChannel3 = AudioChannelAPI(3);
    /// The disk controller
    DiskControllerAPI diskController;
    /// The UART
    UARTAPI uart;

    /** @brief  Returns the component's current configuration.
     */
    // const PaulaConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const PaulaInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const PaulaInfo &getCachedInfo() const;
};

/// API of the real-time clock.
class RTCAPI : public API {

    friend class VAmiga;
    
    class RTC *rtc = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const RTCConfig &getConfig() const;

    /** @brief  Updates the RTC's internal state.
     *          Call this function if you want, e.g., spypeek to return an
     *          up-to-date value from the RTC register memory locations.
     */
    void update();
};


//
// Peripherals
//

//
// Peripherals (FloppyDrive)
//

/// API of a floppy drive.
class FloppyDriveAPI : public API {

    friend class VAmiga;
    
    class FloppyDrive *drive = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const FloppyDriveConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const FloppyDriveInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const FloppyDriveInfo &getCachedInfo() const;

    /** @brief Queries a disk flag
     */
    bool getFlag(DiskFlags mask) const;

    /** @brief Sets or clears one or more disk flags
     */
    void setFlag(DiskFlags mask, bool value);

    /** @brief  Checks whether the drive is compatible with disks of a
     *          particular geometry.
     */
    bool isInsertable(Diameter t, Density d) const;

    /** @brief  Inserts a new disk.
     *  @param  fstype  File system format
     *  @param  id  Boot block identifier
     *  @param  name  Name of the disk
     *  @param  path Optional folder to import
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void insertBlankDisk(retro::vault::amiga::FSFormat fstype, retro::vault::amiga::BootBlockId id,
                         string name, const std::filesystem::path &path = {});
    /** @brief  Asynchronous version of insertBlankDisk(): queues the request and returns at once.
     *
     *  Success and failure are both reported by the usual message
     *  (DISK_INSERT). If the request failed, the message carries the exception.
     */
    void insertBlankDiskAsync(retro::vault::amiga::FSFormat fstype, retro::vault::amiga::BootBlockId id,
                              string name, const std::filesystem::path &path = {});

    /** @brief  Inserts a disk created from an image file.
     *  @param  path   Path to the disk image.
     *  @param  wp      Write-protection status of the disk.
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void insert(const std::filesystem::path& path, bool wp);
    /** @brief  Asynchronous version of insert(): queues the request and returns at once.
     *
     *  The file is read on the emulator thread. Success and failure are both
     *  reported by the usual message (e.g., CRT_ATTACHED). If the request
     *  failed, the message carries the exception.
     */
    void insertAsync(const std::filesystem::path& path, bool wp);

    /** @brief  Inserts a disk created from an image stored in memory.
     *  @param  buffer  Buffer holding the raw image data.
     *  @param  fmt     Format of the supplied image data.
     *  @param  wp      Write-protection status of the disk.
     *
     *  @throw Error if the data is not valid.
     */
    void insert(std::span<const u8> buffer, retro::vault::ImageFormat fmt, bool wp);

    /** @brief  Ejects the current disk.
     */
    void ejectDisk();

    /** @brief  Exports the current disk to a file.
     *  @param  path   Path to the destination file.
     */
    void writeToFile(const std::filesystem::path& path);

    /** @brief  Returns the file the disk lives in
     *  @note   Always empty, since floppy disks always live in memory.
     */
    std::filesystem::path path() const;

    /** @brief  Indicates whether the disk holds changes its file does not
     *          have yet
     *  @note   Always false for a floppy disk, which has no file. Whether the
     *          disk has been modified since it was inserted is reported by
     *          FloppyDriveInfo::hasModifiedDisk.
     */
    bool needsPersisting() const;

    /** @brief  Writes all changes back to the file the disk lives in
     *  @note   Does nothing for a floppy disk, which has no file.
     */
    void persist();

    /** @brief  Creates a textual bit representation of a track's data
     */
    string readTrackBits(isize track);
};


//
// Peripherals (HardDrive)
//

/// API of the CD-ROM drive (CD32, CDTV).
class CdDriveAPI : public API {

    friend class VAmiga;

    class Motherboard *motherboard = nullptr;

public:

    /** @brief  Returns the current state of the drive
     */
    CdDriveInfo getInfo() const;

    /** @brief  Checks whether a file is a disc image
     *
     *  Files with extension ISO or CUE are accepted without looking inside.
     */
    static bool isDiscImage(const std::filesystem::path &path);

    /** @brief  Inserts a disc
     *  @param  path    Path to a media file in ISO, BIN, or CUE format.
     *
     *  If a disc is inserted already, it is replaced. The disc is kept in all
     *  models, but only the CD32 and the CDTV are able to read it.
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void insert(const std::filesystem::path &path);

    /** @brief  Removes the disc
     */
    void eject();

    /** @brief  Returns the path of the inserted disc (empty if there is none)
     */
    std::filesystem::path getPath() const;
};

/// API of a hard drive controller.
class HdControllerAPI : public API {

    friend class VAmiga;
    
    class HdController *controller = nullptr;

public:
    
    /** @brief  Provides details about the controller
     */
    // const HdcTraits &getTraits() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const HdcInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const HdcInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the components.
     *
     *  getMetrics() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedMetrics()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const HdcMetrics &getMetrics() const;
    /// Returns the most recent metrics snapshot recorded by the emulator thread (see getMetrics()).
    const HdcMetrics &getCachedMetrics() const;
};

/// API of a hard drive.
class HardDriveAPI : public API {

    friend class VAmiga;
    
    class HardDrive *drive = nullptr;

public:
    
    /// The hard drive controller (Zorro board)
    HdControllerAPI controller;

    /** @brief  Getter for the raw disk object
     */
    class HardDrive &getDrive();

    /** @brief  Returns the component's current configuration.
     */
    const HardDriveConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const HardDriveInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const HardDriveInfo &getCachedInfo() const;

    /** @brief  Provides details about the hard drive and its partitions
     */
    const HardDriveTraits &getTraits() const;
    /// Returns the traits of a partition (see getTraits()).
    const PartitionTraits &getPartitionTraits(isize nr) const;

    /** @brief Queries a disk flag
     */
    bool getFlag(DiskFlags mask);

    /** @brief Sets or clears one or more disk flags
     */
    void setFlag(DiskFlags mask, bool value);

    /** @brief Returns possible drive geometries for a given capacity.
     *  The function takes a number of blocks and returns all common
     *  cyclinder/heads/sectors combinations that match the given size.
     */
    std::vector<std::tuple<isize,isize,isize>> geometries(isize numBlocks) const;

    /** @brief Changes the drives geometry.
     *  @param c    Cylinders
     *  @param h    Heads
     *  @param s    Sectors
     *  @param b    Block size
     */
    void changeGeometry(isize c, isize h, isize s, isize b = 512);

    /** @brief  Formats the hard drive
     */
    void format(retro::vault::amiga::FSFormat fs, const string &name);

    /** @brief  Attaches a hard drive provided by an URL to a media file.
     *  @param  path    Path to the media file.
     *  @note   The disk stays on top of the file (see loadIntoMemory()).
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void attach(const std::filesystem::path &path);

    /** @brief  Attaches a hard drive provided by a media file and makes it
     *          part of the workspace of the machine's RVM.
     *
     *  The file is copied into the workspace folder of the RVM, under the
     *  name of the drive (hd0.hdf for drive 0, and so on), and the drive is
     *  attached to the copy. A compressed file (.hdz) is uncompressed on the
     *  way. A folder is imported as it is.
     *
     *  @param  path    Path to the media file.
     *  @note   Saving the workspace afterwards makes the drive part of its
     *          configuration.
     *
     *  @throw Error if the machine has no RVM, if the RVM cannot be written,
     *  or if the file cannot be read (synchronous versions).
     */
    void attachToRVM(const std::filesystem::path &path);

    /** @brief  Attaches a hard drive asynchronously and makes it part of the
     *          workspace of the machine's RVM (see attachToRVM()).
     *
     *  The request is handed to the emulator thread. The function returns
     *  immediately. The GUI is informed by an HDR_ATTACH message, which
     *  carries the number of the drive and, if the operation failed, the
     *  exception.
     *
     *  @param  path    Path to the media file.
     */
    void attachToRVMAsync(const std::filesystem::path &path);

    /** @brief  Creates a new hard drive in the workspace of the machine's RVM
     *
     *  An empty image of the given size is created as hdN.hdf, attached, and
     *  formatted. This is quick, even for a large drive. Use importFolder()
     *  to fill it.
     *
     *  @param  megabytes   Size of the drive
     *  @param  fs          File system to install (NODOS leaves the drive blank)
     *  @param  name        Name of the volume
     *
     *  @throw Error if the machine has no RVM, or if the RVM cannot be
     *  written.
     */
    void create(isize megabytes, retro::vault::amiga::FSFormat fs, const string &name);

    /** @brief  Attaches a hard drive with a particular geometry.
     *  @param  c       Number of cylinders
     *  @param  h       Number of heads
     *  @param  s       Number of sectors
     *  @param  b       Bytes per sector
     */
    void attach(isize c, isize h, isize s, isize b = 512);

    /** @brief  Takes the disk out of the drive.
     *  @note   The counterpart of attach(). The drive is left as it was
     *          before anything was attached.
     */
    void detach();

    /** @brief  Imports files from a folder
     *  @note   All existing files are deleted prior to importing the folder.
     *
     *  @throw Error if the file cannot be read or does not contain valid data.
     */
    void importFolder(const std::filesystem::path &path);

    /** @brief  Imports files from a folder asynchronously
     *
     *  The request is handed to the emulator thread, which carries it out
     *  when it processes its command queue. The function returns immediately.
     *  The GUI is informed by an HDR_IMPORTED message, which carries the
     *  number of the drive and, if the operation failed, the exception. When
     *  it succeeds, the changes have been written to the image file.
     */
    void importFolderAsync(const std::filesystem::path &path);

    /** @brief  Returns the file the disk lives in
     *  @note   The path is empty for a drive that was built in memory.
     */
    std::filesystem::path path() const;

    /** @brief  Loads the disk into memory and lets go of its image file
     *  @note   A disk in memory becomes part of every snapshot, so the call
     *          throws for a drive larger than Opt::HDR_MEM_LIMIT allows. A
     *          drive that is in memory already is left alone.
     */
    void loadIntoMemory();

    /** @brief  Writes the disk to a file and continues on top of it
     *  @param  path    Path of the file to create
     *  @note   Unlike writeToFile(), which exports a copy and leaves the
     *          drive where it is. A compressed file name (.hdz) is refused,
     *          because the drive cannot live in a compressed file; use
     *          writeToFile() to export one.
     *
     *  @throw Error if the file cannot be written.
     */
    void saveAs(const std::filesystem::path &path);

    /** @brief  Writes all changes back to the file the disk lives in
     *  @note   Only what has changed is written. For a drive that was built
     *          in memory, the call has no effect. Opt::HDR_WRITE_THROUGH
     *          performs this call on its own (see WriteThroughMode).
     */
    void persist();

    /** @brief  Exports the hard drive to an HDF file on disk
     */
    void writeToFile(const std::filesystem::path &path);
};


//
// Peripherals (Joystick)
//

/// API of a joystick.
class JoystickAPI : public API {

    friend class VAmiga;
    
    class Joystick *joystick = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const JoystickConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const JoystickInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const JoystickInfo &getCachedInfo() const;

    /** @brief  Triggers a joystick action.
     */
    void trigger(GamePadAction event);

    /** @brief  Sets the complete joystick state.
     *
     *  The states are ordered up, down, left, right, fire. The directions are
     *  applied as given, which is harmless to repeat. The fire button is only
     *  forwarded if it differs in 'previous', because pressing it again would
     *  toggle autofire. Pass the state that was reported by the previous call.
     *
     *  @param  state       The new states of up, down, left, right, and fire.
     *  @param  previous    The previous states.
     */
    void trigger(const std::array<bool, 5> &state, const std::array<bool, 5> &previous);
};


//
// Peripherals (Shader settings)
//

/// API of the shader settings.
class ShaderSettingsAPI : public API {

    friend class VAmiga;

    class ShaderSettings *shaderSettings = nullptr;

public:

    /** @brief  Returns all shader settings.
     *
     *  The core stores the settings of the shaders the GUI applies to the
     *  emulator texture, but it doesn't interpret them. They are saved in
     *  workspaces, but they are not part of snapshots. Whenever a setting
     *  changes, a SHADER_SETTING message is sent.
     */
    std::map<string, string> get() const;

    /** @brief  Changes a single setting.
     *
     *  @param  name    A name consisting of letters, digits, '.', and '_'. It
     *                  is converted to upper case.
     *  @param  value   A number or an identifier.
     *  @throw  CoreError if the name or the value is malformed.
     */
    void set(const string &name, const string &value);

    /** @brief  Replaces all settings.
     *  @throw  CoreError if a name or a value is malformed. In this case, the
     *          settings remain unchanged.
     */
    void set(const std::map<string, string> &values);

    /** @brief  Removes a single setting.
     */
    void reset(const string &name);

    /** @brief  Removes all settings.
     */
    void reset();
};


//
// Peripherals (Keyboard)
//

/// API of the keyboard.
class KeyboardAPI : public API {

    friend class VAmiga;
    
    class Keyboard *keyboard = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const KeyboardConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const KeyboardInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const KeyboardInfo &getCachedInfo() const;

    /** @brief  Checks if a key is currently pressed.
     *  @param  key     The key to check.
     */
    bool isPressed(KeyCode key) const;

    /** @brief  Presses a key
     *  @param  key         The key to press.
     *  @param  delay       An optional delay in seconds until the key is pressed.
     *  @param  duration    If specified, the key will be automatically released.
     */
    void press(KeyCode key, double delay = 0.0, double duration = 0.0);

    /** @brief  Toggles a key
     *  @param  key         The key to toggle.
     *  @param  delay       An optional delay in seconds until the key is toggled.
     *  @param  duration    If specified, the key will be toggled again after the additional delay.
     */
    void toggle(KeyCode key, double delay = 0.0, double duration = 0.0);

    /** @brief  Releases a key
     *  @param  key     The key to release.
     *  @param  delay   An optional delay in seconds.
     */
    void release(KeyCode key, double delay = 0.0);

    /** @brief  Releases all currently pressed keys
     *  @param  delay   An optional delay in seconds.
     */
    void releaseAll(double delay = 0.0);

    /** @brief  Checks if a key is currently locked.
     *  @param  key     The key to check.
     */
    bool isLocked(KeyCode key) const;

    /** @brief  Locks a key. A locked key stays down until it is unlocked,
     *          even if release() is called on it.
     *  @param  key     The key to lock.
     *  @param  delay   An optional delay in seconds until the key is locked.
     */
    void lock(KeyCode key, double delay = 0.0);

    /** @brief  Unlocks a previously locked key.
     *  @param  key     The key to unlock.
     *  @param  delay   An optional delay in seconds until the key is unlocked.
     */
    void unlock(KeyCode key, double delay = 0.0);

    /** @brief  Deletes all pending keyboard events
     */
    void abortTyping();
};


//
// Peripherals (Mouse)
//

/// API of a mouse.
class MouseAPI : public API {

    friend class VAmiga;
    
    class Mouse *mouse = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const MouseConfig &getConfig() const;

    /** Moves the mouse
     *  @param x    New absolute horizontal coordinate
     *  @param y    New absolute vertical coordinate
     */
    void setXY(double x, double y);

    /** Moves the mouse
     *  @param dx       Relative horizontal mouse movement
     *  @param dy       Relative vertical mouse movement
     */
    void setDxDy(double dx, double dy);

    /** Triggers a mouse button event
     *  @param action   The triggered event
     */
    void trigger(GamePadAction action);

    /** Feeds a coordinate into the shake detector.
     *
     *  The shake detector keeps track of the transmitted coordinates and
     *  scans for rapid movements caused by shaking the mouse.
     *
     *  @param x    Current horizontal mouse position.
     *  @param y    Current vertical mouse position.
     *  @return     true iff a shaking mouse has been detected.
     */
    bool detectShakeXY(double x, double y);

    /** Feeds a coordinate into the shake detector.
     *
     *  The shake detector keeps track of the transmitted coordinates and
     *  scans for rapid movements caused by shaking the mouse.
     *
     *  @param dx   Current horizontal mouse position, relative to the
     *              previous position.
     *  @param dy   Current vertical mouse position, relative to the
     *              previous position.
     *  @return     true iff a shaking mouse has been detected.
     */
    bool detectShakeDxDy(double dx, double dy);
};


//
// Ports
//


//
// Ports (AudioPort)
//

/// API of the audio port.
class AudioPortAPI : public API {

    friend class VAmiga;
    
    class AudioPort *port = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const AudioPortConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const AudioPortInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const AudioPortInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the components.
     *
     *  getMetrics() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedMetrics()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const AudioPortMetrics &getMetrics() const;
    /// Returns the most recent metrics snapshot recorded by the emulator thread (see getMetrics()).
    const AudioPortMetrics &getCachedMetrics() const;

    /// @name Retrieving audio data
    /// @{

    /** @brief  Extracts a number of mono samples from the audio buffer
     *  Internally, the audio port maintains a ringbuffer storing stereo
     *  audio samples. When this function is used, both internal stream are
     *  added together and written to to the destination buffer.
     *  @param  buffer  Pointer to the destination buffer
     *  @param  n       Number of sound samples to copy.
     *  @return         Number of actually copied sound sound samples.
     */
    isize copyMono(float *buffer, isize n);

    /** @brief  Extracts a number of stereo samples from the audio buffer.
     *  @param  left    Pointer to the left channel's destination buffer.
     *  @param  right   Pointer to the right channel's destination buffer.
     *  @param  n       Number of sound samples to copy.
     *  @return         Number of actually copied sound sound samples.
     */
    isize copyStereo(float *left, float *right, isize n);

    /** @brief  Extracts a number of stereo samples from the audio buffer.
     *  This function has to be used if a stereo stream is managed in a
     *  single destination buffer. The samples of both channels will be
     *  interleaved, that is, a sample for the left channel will be
     *  followed by a sample of the right channel and vice versa.
     *  @param  buffer  Pointer to the destinationleft buffer.
     *  @param  n       Number of sound samples to copy.
     *  @return         Number of actually copied sound sound samples.
     */
    isize copyInterleaved(float *buffer, isize n);

    /// @}
    /// @name Visualizing waveforms
    /// @{

    /** @brief  Draws the waveform of the left or the right audio channel.
     *
     *  The waveform is plotted into a texture buffer. The functions return the
     *  highest amplitude found in the audio buffer. To implement auto-scaling,
     *  pass the returned value as parameter 'maxAmp' in the next call. The
     *  Mac app uses these functions to visualize the contents of the audio
     *  buffer in one of its inspector panels.
     *
     *  @param  buffer  Texture buffer of size width * height
     *  @param  width   Width of the texture in pixels
     *  @param  height  Height of the texture in pixels
     *  @param  maxAmp  Amplitude that is mapped to the full height
     *  @param  color   Color of the waveform
     *  @return The highest amplitude that was found.
     */
    float drawL(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const;
    /// Draws the waveform of the right channel (see drawL()).
    float drawR(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const;

    /// @}
};


//
// Ports (ControlPort)
//

/// API of a control port.
class ControlPortAPI : public API {

    friend class VAmiga;
    
    class ControlPort *controlPort = nullptr;

public:
    
    /// The joystick connected to the port
    JoystickAPI joystick;
    /// The mouse connected to the port
    MouseAPI mouse;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const ControlPortInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const ControlPortInfo &getCachedInfo() const;
};


//
// Ports (SerialPort)
//

/// API of the serial port.
class SerialPortAPI : public API {

    friend class VAmiga;
    
    class SerialPort *serialPort = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const SerialPortConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const SerialPortInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const SerialPortInfo &getCachedInfo() const;

    /** @brief  Reads a printable character from the serial port buffers
     *
     *  readIncomingPrintableByte() reads from the data the port has received,
     *  readOutgoingPrintableByte() from the data it has sent. The byte is
     *  removed from the buffer. Characters that are neither printable nor a
     *  line feed are skipped.
     *
     *  @return The character, or -1 if the buffer is empty.
     */
    int readIncomingPrintableByte() const;
    /// Reads a character from the data the port has sent (see readIncomingPrintableByte()).
    int readOutgoingPrintableByte() const;
};


//
// Ports (VideoPort)
//

/// API of the video port.
class VideoPortAPI : public API {

    friend class VAmiga;
    
    class VideoPort *videoPort = nullptr;

public:
    
    /** @brief  Returns the component's current configuration.
     */
    const VideoPortConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const VideoPortInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const VideoPortInfo &getCachedInfo() const;

    /// @name Retrieving video data
    /// @{

    /** @brief  Locks the emulator texture
     *
     * This function aquires a mutex that prevents the emulator to modify the
     * stable texture. Call this function prior to getTexture().
     */
    void lockTexture();

    /** @brief  Unlocks the emulator texture
     *
     * This function releases the mutex acquired in lockTexture(). Call this
     * function when the pointer returned by getTexture() is no longer needed.
     */
    void unlockTexture();

    /** @brief  Returns a pointer to the most recent stable texture
     *
     * The texture dimensions are given by constants vamiga::Tex::width
     * and vamiga::Tex::height texels. Each texel is represented by a
     * 32 bit color value.
     *
     * The second version also returns the frame number (nr) and the
     * long-frame flags of the frame and its predecessor (lof, prevlof), which
     * are needed to weave the fields of an interlaced picture.
     */
    const u32 *getTexture() const;
    /// Returns the most recent stable texture together with its frame number and long-frame flags.
    const u32 *getTexture(isize *nr, bool *lof, bool *prevlof) const;

    /** @brief  Returns a pointer to the most recent stable X-Ray texture
     *
     * The texture dimensions are given by constants vamiga::Tex::width
     * and vamiga::Tex::height texels. Each texel is represented by a
     * 32 bit color value. The second version also returns the frame number
     * (nr), which matches the number of the regular texture of the same frame.
     */
    const u32 *getXrayTexture() const;
    /// Returns the most recent stable X-Ray texture together with its frame number.
    const u32 *getXrayTexture(isize *nr) const;

    /** @brief  Saves the most recent stable texture as a PNG file
     *
     * The cutout is given in texels of the texture (x: super-hires pixels,
     * y: lines). The upper bounds x2 and y2 are exclusive. Without a cutout,
     * the entire texture is saved.
     *
     *  @throw Error if the file cannot be written.
     */
    void saveTexture(const std::filesystem::path &path) const;
    /// Saves a cutout of the most recent stable texture as a PNG file.
    void saveTexture(const std::filesystem::path &path,
                     isize x1, isize x2, isize y1, isize y2) const;

    /** @brief  Saves the most recent stable X-Ray texture as a PNG file
     *
     *  @throw Error if the file cannot be written.
     */
    void saveXrayTexture(const std::filesystem::path &path) const;
    /// Saves a cutout of the most recent stable X-Ray texture as a PNG file.
    void saveXrayTexture(const std::filesystem::path &path,
                         isize x1, isize x2, isize y1, isize y2) const;

    /** @brief  Determines the area of the texture that contains picture data.
     *
     *  The function analyzes the current stable texture. It starts with a large
     *  box and shrinks it from all four sides as long as the outermost row or
     *  column only consists of pixels in the border color (the color of the
     *  pixel in the upper left corner of the box). The result can be used to
     *  crop the border of the picture. The emulator thread is suspended while
     *  the texture is analyzed. If the texture contains no picture data, all
     *  coordinates are 0.
     *
     *  findInnerArea() returns the coordinates in texture pixels,
     *  findInnerAreaNormalized() returns them relative to the size of the
     *  texture (0.0 ... 1.0).
     *
     *  @param  x1      Left edge of the picture area
     *  @param  x2      Right edge of the picture area
     *  @param  y1      Top edge of the picture area
     *  @param  y2      Bottom edge of the picture area
     */
    void findInnerArea(isize &x1, isize &x2, isize &y1, isize &y2) const;
    /// Determines the picture area relative to the texture size (see findInnerArea()).
    void findInnerAreaNormalized(double &x1, double &x2, double &y1, double &y2) const;
};


//
// Media
//


//
// Misc (MsgQueue)
//

/// API of the message queue.
class MsgQueueAPI : public API {

    friend class VAmiga;
    
    class MsgQueue *msgQueue = nullptr;

public:

    /** @brief  Locks the message queue
     */
    void lockMsgQueue();

    /** @brief  Unlocks the message queue
     */
    void unlockMsgQueue();

    /** @brief  Reads a message from the message queue
     */
    bool getMsg(Message &msg, std::exception_ptr &exception);

    /** @brief  Reads multiple messages from the message queue
     */
    // isize getMsg(isize count, Message *buffer);
};

//
// Misc (Defaults)
//

/** The user's defaults storage
 *
 *  The defaults storage manages all configuration settings that persist across
 *  multiple application launches. It provides the following functionality:
 *
 *  - **Loading and saving the storage data**
 *
 *    You can persist the user's defaults storage in a file, a stream, or a
 *    string stream.
 *
 *  - **Reading and writing key-value pairs**
 *
 *    The return value is read from the user's defaults storage for registered
 *    keys. For unknown keys, an exception is thrown.
 *
 *  - **Registerung fallback values**
 *
 *    The fallback value is used for registered keys with no custom value set.
 *
 *    @note Setting a fallback value for an unknown key is permitted. In this
 *    case, a new key is registered together with the provided default value.
 *    The GUI utilizes this feature to register additional keys, such as keys
 *    storing shader-relevant parameters that are irrelevant to the emulation
 *    core.
 */
class DefaultsAPI : public API {

    friend class VAmiga;
    
    class Defaults *defaults = nullptr;

public:
    
    /// Creates an API object that operates on the given defaults storage.
    DefaultsAPI(Defaults *defaults) : defaults(defaults) { }

    ///
    /// @{
    /// @name Loading and saving the key-value storage

    /** @brief  Loads a storage file from disk
     *  @throw  IOError (IOError::FILE_NOT_FOUND)
     *  @throw  CoreError (CoreError::SYNTAX)
     */
    void load(const std::filesystem::path &path);

    /** @brief  Loads a storage file from a stream
     *  @throw  CoreError (CoreError::SYNTAX)
     */
    void load(std::ifstream &stream);

    /** @brief  Loads a storage file from a string stream
     *  @throw  CoreError (CoreError::SYNTAX)
     */
    void load(std::stringstream &stream);

    /** @brief  Saves a storage file to disk
     *  @throw  IOError (IOError::FILE_CANT_WRITE)
     */
    void save(const std::filesystem::path &path);

    /** @brief  Saves a storage file to stream
     *
     *  @throw Error if the file cannot be written.
     */
    void save(std::ofstream &stream);

    /** @brief  Saves a storage file to a string stream
     *
     *  @throw Error if the file cannot be written.
     */
    void save(std::stringstream &stream);


    /// @}
    /// @{
    /// @name Reading key-value pairs

    /** @brief  Queries a key-value pair.
     *  @param  key     The key.
     *  @result The value as a string.
     *  @throw  CoreError (CoreError::INVALID\_KEY)
     */
    string getRaw(const string &key) const;

    /** @brief  Queries a key-value pair.
     *  @param  key     The key.
     *  @result The value as an integer. 0 if the value cannot not be parsed.
     *  @throw  CoreError (CoreError::INVALID\_KEY)
     */
    i64 get(const string &key) const;

    /** @brief  Queries a key-value pair.
     *  @param  opt     A config option whose name is used as the prefix of the key.
     *  @param  nr      Optional number that is appened to the key as suffix.
     *  @result The value as an integer.
     *  @throw  CoreError (CoreError::INVALID\_KEY)
     */
    i64 get(Opt opt, isize nr = 0) const;

    /** @brief  Queries a fallback key-value pair.
     *  @param  key     The key.
     *  @result The value as a string.
     *  @throw  CoreError (CoreError::INVALID\_KEY)
     */
    string getFallbackRaw(const string &key) const;

    /** @brief  Queries a fallback key-value pair.
     *  @param  key     The key.
     *  @result The value as an integer. 0 if the value cannot not be parsed.
     *  @throw  CoreError (CoreError::INVALID\_KEY)
     */
    i64 getFallback(const string &key) const;

    /** @brief  Queries a fallback key-value pair.
     *  @param  opt     A config option whose name is used as the key.
     *  @param  nr      Optional number that is appened to the key as suffix.
     *  @result The value as an integer.
     *  @throw  CoreError (CoreError::INVALID\_KEY)
     */
    i64 getFallback(Opt opt, isize nr = 0) const;


    /// @}
    /// @{
    /// @name Writing key-value pairs

    /** @brief  Writes a key-value pair into the user storage.
     *  @param  key     The key, given as a string.
     *  @param  value   The value, given as a string.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(const string &key, const string &value);

    /** @brief  Writes a key-value pair into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as a string.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, const string &value);

    /** @brief  Writes multiple key-value pairs into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value for all pairs, given as a string.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, const string &value, std::vector<isize> objids);

    /** @brief  Writes a key-value pair into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, i64 value);

    /** @brief  Writes multiple key-value pairs into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value for all pairs, given as an integer.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, i64 value, std::vector<isize> objids);

    /** @brief  Writes a key-value pair into the fallback storage.
     *  @param  key     The key, given as a string.
     *  @param  value   The value, given as a string.
     */
    void setFallback(const string &key, const string &value);

    /** @brief  Writes a key-value pair into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void setFallback(Opt opt, const string &value);

    /** @brief  Writes multiple key-value pairs into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The shared value for all pairs, given as a string.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     */
    void setFallback(Opt opt, const string &value, std::vector<isize> objids);

    /** @brief  Writes a key-value pair into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void setFallback(Opt opt, i64 value);

    /** @brief  Writes multiple key-value pairs into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The shared value for all pairs, given as an integer.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     */
    void setFallback(Opt opt, i64 value, std::vector<isize> objids);


    /// @}
    /// @{
    /// @name Deleting key-value pairs

    /** @brief  Deletes all key-value pairs.
     */
    void remove();

    /** @brief  Deletes a key-value pair
     *  @param  key     The key of the key-value pair.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void remove(const string &key);

    /** @brief  Deletes a key-value pair
     *  @param  opt     The option's name forms the key.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void remove(Opt opt);

    /** @brief  Deletes multiple key-value pairs.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void remove(Opt opt, std::vector <isize> objids);

    /// @}
};


//
// Misc (RetroShell)
//

/** RetroShell Public API
 */
class RetroShellAPI : public API {

    friend class VAmiga;
    
    class RetroShell *retroShell = nullptr;

public:
    
    /// @name Querying the console
    /// @{
    ///

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const RetroShellInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const RetroShellInfo &getCachedInfo() const;

    /** @brief  Returns a copy of the text buffer.
     *  The text buffer contains the complete contents of the console. It
     *  will be expanded when new output is generated. When the buffer
     *  grows too large, old contents is cropped.
     */
    string text() const;

    /// @}
    /// @name Typing characters and strings
    /// @{

    /** @brief  Informs RetroShell that a key has been typed.
     *  @param  key     The pressed key
     *  @param  shift   Status of the shift key
     */
    void press(RSKey key, bool shift = false);

    /** @brief  Informs RetroShell that a key has been typed.
     *  @param  c       The pressed key
     */
    void press(char c);

    /** @brief  Informs RetroShell that multiple keys have been typed.
     *  @param  s       The typed text
     */
    void press(const string &s);

    /// @}
    /// @name Controlling the output stream
    /// @{

    /** @brief  Assign an additional output stream.
     *  In addition to writing the RetroShell output into the text buffer,
     *  RetroShell will write the output into the provides stream.
     */
    void setStream(std::ostream &os);

    /// @}
    /// @name Executing scripts
    /// @{

    /** @brief  Executes a script.
     *  The script is executed asynchronously as a job of its own. The
     *  function returns the job identifier. Once the job is over, RetroShell
     *  sends exactly one message carrying the shell id in 'value' and the job
     *  id in 'value2': Msg::RSH_DONE if all commands have been executed, or
     *  Msg::RSH_ERROR if a command has failed. In the latter case, all
     *  pending commands are dropped. A 'wait' command suspends the script
     *  for the given amount of emulated time and sends Msg::RSH_WAIT. Only
     *  emulated frames count. If the emulator stops running during a wait
     *  (pause, breakpoint, power off), the wait halts and continues
     *  once the emulator runs again.
     *
     *  @throw Error if the file cannot be opened.
     */
    isize execScriptAsync(const std::filesystem::path &path);
    /// Executes a script provided by a string stream (see execScriptAsync()).
    isize execScriptAsync(std::stringstream &ss);
    /// Executes a script provided by a file stream (see execScriptAsync()).
    isize execScriptAsync(const std::ifstream &fs);
    /// Executes a script provided as a string (see execScriptAsync()).
    isize execScriptAsync(const string &contents);

    
    /// @}
    /// @name Misc
    /// @{

    /** @brief  Installs a file system in the file system navigator
     */
    /*
    void import(const FloppyDrive &dfn);
    void import(const HardDrive &hdn, isize part);
    void importDf(isize n);
    void importHd(isize n, isize part);
    void import(const std::filesystem::path &path, bool recursive = true, bool contents = false);
    */

    /** @brief  Exports the file system in the file system navigator
     *
     *  @throw Error if the file cannot be written.
     */
    void exportBlocks(const std::filesystem::path &path);

    /// @}
};


//
// Misc (RemoteManager)
//

/// API of the remote manager.
class RemoteManagerAPI : public API {

    friend class VAmiga;
    
    class RemoteManager *remoteManager = nullptr;

public:
    
    /// @name Analyzing the emulator
    /// @{

    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const RemoteManagerInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const RemoteManagerInfo &getCachedInfo() const;

    /// @}
    /// @name Sending packets
    /// @{

    /** @brief  Sends a raw payload through the specified remote server.
     *  It is delivered through the server's currently configured transport and
     *  silently dropped if no client is connected.
     *  @param  server   The server to send through.
     *  @param  payload  The raw payload to send.
     */
    void send(ServerType server, const string &payload);

    /// @}
};


//
// Top-level API
//

/// The emulator. Entry point of the API.
class VAmiga : public API {
    
public:
    
    /// The user defaults storage, shared by all emulator instances.
    static DefaultsAPI defaults;
    
    // Components
    /// The Amiga (state, snapshots, media, execution control)
    AmigaAPI amiga;
    /// Agnus (DMA, beam position, sub-components)
    AgnusAPI agnus;
    /// CIA A
    CIAAPI ciaA;
    /// CIA B
    CIAAPI ciaB;
    /// The Motorola 68000 CPU
    CPUAPI cpu;
    /// Denise (video output)
    DeniseAPI denise;
    /// Memory (ROMs, RAM, access)
    MemoryAPI mem;
    /// Paula (audio, disk controller, UART, interrupts)
    PaulaAPI paula;
    /// The real-time clock
    RTCAPI rtc;
    
    // Ports
    /// Audio port
    AudioPortAPI audioPort;
    /// Control port 1
    ControlPortAPI controlPort1;
    /// Control port 2
    ControlPortAPI controlPort2;
    /// Serial port
    SerialPortAPI serialPort;
    /// Video port
    VideoPortAPI videoPort;

    // Peripherals
    /// Floppy drive 0 (DF0)
    FloppyDriveAPI df0;
    /// Floppy drive 1 (DF1)
    FloppyDriveAPI df1;
    /// Floppy drive 2 (DF2)
    FloppyDriveAPI df2;
    /// Floppy drive 3 (DF3)
    FloppyDriveAPI df3;
    /// Hard drive 0 (DH0)
    HardDriveAPI hd0;
    /// Hard drive 1 (DH1)
    HardDriveAPI hd1;
    /// Hard drive 2 (DH2)
    HardDriveAPI hd2;
    /// Hard drive 3 (DH3)
    HardDriveAPI hd3;
    /// CD-ROM drive
    CdDriveAPI cd0;
    /// Keyboard
    KeyboardAPI keyboard;
    /// Shader settings
    ShaderSettingsAPI shaderSettings;
    
    // Misc
    /// Message queue
    MsgQueueAPI msgQueue;
    /// Remote servers
    RemoteManagerAPI remoteManager;
    /// RetroShell command interpreter
    RetroShellAPI retroShell;

    // Shortcuts
    /// Array view of the floppy drives, indexed by drive number.
    FloppyDriveAPI *df[4] = { &df0, &df1, &df2, &df3 };
    /// Array view of the hard drives, indexed by drive number.
    HardDriveAPI *hd[4] = { &hd0, &hd1, &hd2, &hd3 };


    //
    // Static methods
    //
    
    /** @brief  Returns a version string for this release.
     */
    static string version();

    /** @brief  Returns a build-number string for this release.
     */
    static string build();

    /** @brief  Returns a version string for the snapshot file format.
     */
    static string snapshotVersion();
    
    
    //
    // Initializing
    //
    
    VAmiga();
    /** @brief  Halts the emulator thread and destroys the emulator
     *
     *  A suspension that the calling thread still holds is released first,
     *  because a suspended emulator thread cannot be halted.
     */
    ~VAmiga();

    VAmiga(const VAmiga &) = delete;
    VAmiga &operator=(const VAmiga &) = delete;
    
    /// @name Analyzing the emulator
    /// @{
    
    /** @brief  Returns the component's current state.
     *
     *  getInfo() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedInfo()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const EmulatorInfo &getInfo() const;
    /// Returns the most recent state snapshot recorded by the emulator thread (see getInfo()).
    const EmulatorInfo &getCachedInfo() const;
    
    /** @brief  Returns statistical information about the components.
     *
     *  getMetrics() reads the live state on the calling thread. The result is only
     *  consistent if the emulator is paused or suspended. getCachedMetrics()
     *  returns the snapshot the emulator thread has recorded most recently,
     *  which is the one to use while the emulator runs. Both return references
     *  that can be overwritten by a later call or by the emulator thread, so
     *  copy the data if you need to keep it.
     */
    const EmulatorMetrics &getMetrics() const;
    /// Returns the most recent metrics snapshot recorded by the emulator thread (see getMetrics()).
    const EmulatorMetrics &getCachedMetrics() const;

    /// @}
    /// @name Querying the emulator state
    /// @{

    /* A word on thread safety: The functions below return the value at the time
     * of the call without synchronizing with the emulator thread. A result
     * obtained while the emulator is running may be outdated immediately.
     */
    
    /** @brief  Returns true iff the emulator if the emulator is powered on.
     */
    bool isPoweredOn() const;
    
    /** @brief  Returns true iff the emulator if the emulator is powered off.
     */
    bool isPoweredOff() const;
    
    /** @brief  Returns true iff the emulator is in paused state.
     */
    bool isPaused() const;
    
    /** @brief  Returns true iff the emulator is running.
     */
    bool isRunning() const;
    
    /** @brief  Returns true iff the emulator has been suspended.
     */
    bool isSuspended() const;
    
    /** @brief  Returns true iff the emulator has shut down.
     */
    bool isHalted() const;
    
    /** @brief  Returns true iff warp mode is active.
     */
    bool isWarping() const;
    
    /** @brief  Returns true iff the emulator runs in track mode.
     */
    bool isTracking() const;
    
    /** @brief  Checks if the emulator is runnable.
     *  The function checks if the necessary ROMs are installed to launch the
     *  emulator. On success, the functions returns. Otherwise, an exception
     *  is thrown.
     */
    void checkReady() const;
    
    
    /// @}
    /// @name Controlling the emulator state
    /// @{
    
    /** @brief  Switches the emulator on
     *
     *  Powering on the emulator changes the internal state to ExecState::PAUSED,
     *  the same state that is entered when the user hits the pause button.
     *  Calling this function on an already powered-on emulator has no effect.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use powerOnAsync() in these situations.
     */
    void powerOn();

    /** @brief  Switches the emulator on without waiting for the result
     *
     *  This is the asynchronous counterpart of powerOn(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     */
    void powerOnAsync();
    
    /** @brief  Switches the emulator off
     *
     *  Powering off the emulator changes the internal state to ExecState::OFF.
     *  Calling this function on an already powered-off emulator has no effect.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use powerOffAsync() in these situations.
     */
    void powerOff();

    /** @brief  Switches the emulator off without waiting for the result
     *
     *  This is the asynchronous counterpart of powerOff(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     */
    void powerOffAsync();
    
    /** @brief  Starts emulation
     *
     *  Running the emulator changes the internal state to ExecState::RUNNING,
     *  which is the normal operation state. Frames are computed at normal
     *  pace, if warp mode is switched off, or as fast as possible, if warp
     *  mode is switched on. If this function is called for a powered-off
     *  emulator, an implicit call to powerOn() will be performed.
     *
     *  @throw CoreError if the emulator is not ready to run (see checkReady()).
     *
     *  The function returns when the emulator has been started.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use runAsync() in these situations.
     */
    void run();

    /** @brief  Starts emulation without waiting for the result
     *
     *  This is the asynchronous counterpart of run(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     *
     *  @throw CoreError if the emulator is not ready to run (see checkReady()).
     */
    void runAsync();
    
    /** @brief   Pauses emulation
     *
     * Pausing the emulator changes the internal state from ExecState::RUNNING
     * to ExecState::PAUSED after completing the current frame. The emulator
     * enters a frozen state where no more frames are computed.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use pauseAsync() in these situations.
     */
    void pause();

    /** @brief  Pauses emulation without waiting for the result
     *
     *  This is the asynchronous counterpart of pause(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     */
    void pauseAsync();
    
    /** @brief   Performs a hard reset
     *
     *  A hard reset affects all components. The effect is similar to
     *  switching power off and on.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use hardResetAsync() in these situations.
     */
    void hardReset();

    /** @brief  Performs a hard reset without waiting for the result
     *
     *  This is the asynchronous counterpart of hardReset(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     */
    void hardResetAsync();
    
    /** @brief   Performs a soft reset
     *
     *  A soft reset is similar to executing the CPU's reset instruction.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use softResetAsync() in these situations.
     */
    void softReset();

    /** @brief  Performs a soft reset without waiting for the result
     *
     *  This is the asynchronous counterpart of softReset(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     */
    void softResetAsync();
    
    /** @brief   Terminates the emulator thread
     *
     *  Halting the emulator changes the internal state to ExecState::HALTED.
     *  This state is part of the shutdown procedure and never entered during
     *  normal operation.
     *
     *  @note The function blocks until the emulator thread has terminated. It
     *  does nothing if there is no running emulator thread (e.g., if the
     *  thread has already been halted), so it is safe to call it more than
     *  once. It throws a CoreError if the calling thread has suspended the
     *  emulator thread, because a suspended thread cannot terminate.
     */
    void halt();
    
    /** @brief  Enables warp mode.
     *
     *  Several clients can request the mode independently. Each client uses its
     *  own source, and the mode stays on as long as at least one source has
     *  requested it. Valid sources are 0 to 6.
     *
     *  @param  source      The client requesting the change.
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use warpOnAsync() in these situations.
     */
    void warpOn(isize source);

    /** @brief  Enables warp mode without waiting for the result
     *
     *  This is the asynchronous counterpart of warpOn(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     *
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     */
    void warpOnAsync(isize source);
    
    /** @brief  Disables warp mode.
     *
     *  Withdraws the request made by the given source. The mode is switched off
     *  when no other source requests it (the emulator itself may keep warp mode
     *  on to implement the warp mode option). Valid sources are 0 to 6.
     *
     *  @param  source      The client requesting the change.
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use warpOffAsync() in these situations.
     */
    void warpOff(isize source);

    /** @brief  Disables warp mode without waiting for the result
     *
     *  This is the asynchronous counterpart of warpOff(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     *
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     */
    void warpOffAsync(isize source);
    
    /** @brief  Enables track mode.
     *
     *  Several clients can request the mode independently. Each client uses its
     *  own source, and the mode stays on as long as at least one source has
     *  requested it. Valid sources are 0 to 6.
     *
     *  @param  source      The client requesting the change.
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use trackOnAsync() in these situations.
     */
    void trackOn(isize source);

    /** @brief  Enables track mode without waiting for the result
     *
     *  This is the asynchronous counterpart of trackOn(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     *
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     */
    void trackOnAsync(isize source);
    
    /** @brief  Disables track mode.
     *
     *  Withdraws the request made by the given source. The mode is switched off
     *  when no other source requests it. Valid sources are 0 to 6.
     *
     *  @param  source      The client requesting the change.
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     *
     *  The function returns when the emulator thread has carried out the
     *  request. A failure throws the corresponding exception.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use trackOffAsync() in these situations.
     */
    void trackOff(isize source);

    /** @brief  Disables track mode without waiting for the result
     *
     *  This is the asynchronous counterpart of trackOff(). The request is queued and
     *  carried out by the emulator thread at some later time (see sync()).
     *
     *  @throw CoreError (CoreError::OPT_INV_ARG) if the source is out of range.
     */
    void trackOffAsync(isize source);
    
    
    /// @}
    /// @name Single-stepping
    /// @{
    
    /** @brief  Steps a single instruction
     *
     *  Steps the CPU for a single instruction. The emulator must not be
     *  running. The CPU debugger utilizes this function to implement single
     *  stepping.
     *
     *  The function returns when the emulator has been started for the step. It
     *  is paused again when the step is done.
     *
     *  @throw CoreError (CoreError::RUNNING) if the emulator is already running.
     *  @throw CoreError if the emulator is not ready to run (see checkReady()).
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request (see put()).
     */
    void stepInto();
    
    /** @brief  Steps over the current instruction
     *
     *  Runs the emulator until the instruction following the current
     *  instruction has been reached. The emulator must not be running. The CPU
     *  debugger utilizes this function to implement single stepping.
     *
     *  stepOver() acts like stepInto() except for branching instructions.
     *  For instance, if the current instruction is a `JSR` instruction, the
     *  subroutine will be executed in a single chunk.
     *
     *  @note If the current instruction is a branch instruction which never
     *  returns, the emulator will remain in running state. Calling this
     *  function will then be equivalent to a calling run(), with the exception
     *  of a small runtime overhead since the emulator will check after the
     *  each instruction if the program counter has reached its target
     *  location.
     *
     *  The function returns when the emulator has been started for the step. It
     *  is paused again when the step is done.
     *
     *  @throw CoreError (CoreError::RUNNING) if the emulator is already running.
     *  @throw CoreError if the emulator is not ready to run (see checkReady()).
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request (see put()).
     */
    void stepOver();
    
    /** @brief  Finishes the current rasterline
     *
     *  Calling this function runs the CPU until the end of the current rasterline.
     *
     *  The function returns when the emulator has been started for the step. It
     *  is paused again when the step is done.
     *
     *  @throw CoreError (CoreError::RUNNING) if the emulator is already running.
     *  @throw CoreError if the emulator is not ready to run (see checkReady()).
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request (see put()).
     */
    void finishLine();
    
    /** @brief  Finishes the current frame
     *
     *  Calling this function runs the CPU until the end of the current frame.
     *
     *  The function returns when the emulator has been started for the step. It
     *  is paused again when the step is done.
     *
     *  @throw CoreError (CoreError::RUNNING) if the emulator is already running.
     *  @throw CoreError if the emulator is not ready to run (see checkReady()).
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request (see put()).
     */
    void finishFrame();
    
    
    /// @}
    /// @name Synchronizing the emulator thread
    /// @{
    
    /** @brief  Sends a wakeup signal to the emulator thread.
     *
     *  To compute frames at the proper pace, the emulator core expects the GUI
     *  to send a wakeup signal on each VSYNC pulse. Once this signal is
     *  received, the emulator thread starts computing all missing frames. To
     *  minimize jitter, the wakeup signal should be sent right after the
     *  current texture has been handed over to the GPU.
     */
    void wakeUp();

    /** @brief  Waits until every command sent so far has been carried out.
     *
     *  Most calls on this API hand the emulator thread a command and return
     *  at once, so a caller that reads back what it just changed, or exports
     *  the configuration, can still see the old state. Calling this
     *  afterwards closes that gap.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out commands, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread.
     */
    void sync();
    
    
    /// @}
    /// @name Configuring the emulator
    /// @{
    
    /** @brief  Launches the emulator thread.
     *
     *  This function must be called in the initialization procedure of the
     *  emulator. It launches the emulator thread and registers a callback
     *  function to the message queue. The callback function is a message
     *  receiver processing all incoming messages from the emulator.
     *
     *  @param  listener    An arbitrary pointer which will be passed to the
     *  registered callback function as first argument. You can use the argument
     *  to pass the address of an object into the callback function. Inside the
     *  callback you can utilize the pointer to invoke a message processing
     *  function on that object.
     *  @param  func        The callback function.
     *
     *  @note All functions of this API must be called from a user thread, i.e.,
     *  from any thread except the emulator thread. In particular, the callback
     *  registered here is invoked on the emulator thread and must not call into
     *  the API. Forward the message to a user thread instead.
     *
     *  @throw CoreError (CoreError::ALREADY_LAUNCHED) if the emulator thread has
     *  already been launched.
     *  @throw CoreError (CoreError::LAUNCH_FAILED) if the emulator thread could not
     *  be launched.
     */
    void launch(const void *listener = nullptr, Callback *func = nullptr);

    /** @brief  Stops delivering messages to the listener registered by launch()
     *
     *  The emulator outlives its client whenever the client is a stack or
     *  static object torn down at exit: the core keeps running, keeps
     *  posting, and calls into whatever the listener pointer used to be.
     *  Call this before the client becomes unusable. It is synchronised
     *  against message delivery, so it is safe while the emulator runs.
     */
    void removeListener();
    
    /** @brief  Returns true if the emulator has been launched.
     */
    bool isLaunched() const;
    
    /** @brief  Queries a configuration option.
     *
     *  This is the main function to query a configuration option.
     *
     *  @param opt      The option to query
     *
     *  @note Some options require an additional parameter to uniquely
     *  determine the configured component. For those options, this function
     *  must not be called.
     *
     *  @note The value is read without synchronizing with the emulator thread.
     *  A change requested by setAsync() shows up once the emulator thread has
     *  carried it out (see sync()).
     */
    i64 get(Opt opt) const;
    
    /** @brief  Queries a configuration option.
     *
     *  This is the main function to query a configuration option.
     *
     *  @param opt      The option to query
     *  @param id       The component to query
     *
     *  @note This function must only be called for those options that require
     *  an additional parameter to uniquely determine the configured component.
     *
     *  @note The value is read without synchronizing with the emulator thread.
     *  A change requested by setAsync() shows up once the emulator thread has
     *  carried it out (see sync()).
     */
    i64 get(Opt opt, isize id) const;
    
    /** @brief  Configures a component.
     *
     *  This is the main function to set a configuration option. It returns
     *  when the change has been made, so the new value is visible to get()
     *  right away. Because the command queue is processed in order, all
     *  requests issued earlier (e.g., via setAsync()) have been carried out as
     *  well. A rejected value throws the corresponding exception.
     *
     *  @param opt      The option to set
     *  @param value    The option's value
     *
     *  @note If this function is called for an options that applies to multiple
     *  components, all components are configured with the specified value.
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use setAsync() in these situations (it can also be called before
     *  the emulator thread is launched, in which case the request is carried out
     *  at launch).
     */
    void set(Opt opt, i64 value);

    /** @brief  Configures a component.
     *
     *  @param opt      The option to set
     *  @param value    The option's value
     *  @param id       The component to configure
     *
     *  @note This function must only be called for those options that require
     *  an additional parameter to uniquely determine the configured component.
     *  @see set(Opt, i64)
     */
    void set(Opt opt, i64 value, isize id);

    /** Configures the emulator to match a specific Amiga model
     *
     *  Besides the hardware options, the Kickstart is changed: the first Rom
     *  the model shipped with that the Rom manager has located on disk is
     *  installed. If none is available, the installed Rom is removed and the
     *  caller has to provide one (e.g., the Aros Kickstart replacement).
     *
     *  @param model    The Amiga model to emulate
     *  @see set(Opt, i64), shippedRoms(ModelPreset)
     */
    void set(ModelPreset model);

    /** Configures the monitor to match a specific monitor type
     *
     *  @param monitor  The monitor type to emulate
     *  @see set(Opt, i64)
     */
    void set(MonitorPreset monitor);

    /** Configures the emulator for a specific usage profile
     *
     *  @param profile  The usage profile to apply
     *  @see set(Opt, i64)
     */
    void set(ProfilePreset profile);

    /** @brief  Configures a component without waiting for the result.
     *
     *  These functions hand the request to the emulator thread and return at
     *  once. They are the asynchronous counterparts of set(). Use them if
     *  waiting is impossible or undesirable, e.g., when many options are
     *  changed in a row (follow up with sync() if needed), before the emulator
     *  thread has been launched (the request is carried out at launch), or
     *  while the emulator thread is suspended (it is carried out when the thread
     *  resumes).
     *
     *  The value is validated when the emulator thread carries out the
     *  command. A rejected value is reported by Msg::CONFIG, which then carries the exception.
     *
     *  @param opt      The option to set
     *  @param value    The option's value
     */
    void setAsync(Opt opt, i64 value);

    /** @brief  Configures a component without waiting for the result.
     *
     *  Same as above, for options that require an additional parameter to
     *  determine the component.
     *
     *  @param opt      The option to set
     *  @param value    The option's value
     *  @param id       The component to configure
     */
    void setAsync(Opt opt, i64 value, isize id);
    /// Asynchronous version of set(ModelPreset): queues the request and returns at once.
    void setAsync(ModelPreset model);
    /// Asynchronous version of set(MonitorPreset): queues the request and returns at once.
    void setAsync(MonitorPreset monitor);
    /// Asynchronous version of set(ProfilePreset): queues the request and returns at once.
    void setAsync(ProfilePreset profile);

    /** @brief  Returns the options that are set by a preset.
     *
     *  @param model    The Amiga model to look up
     *  @return The option values in the order they are applied
     */
    static OptionList presetOptions(ModelPreset model);
    /// Same as above, for a monitor preset.
    static OptionList presetOptions(MonitorPreset monitor);
    /// Same as above, for a profile preset.
    static OptionList presetOptions(ProfilePreset profile);

    /** @brief  Returns the Roms a model shipped with.
     *
     *  @param model    The Amiga model to look up
     *  @return The CRC32 checksums of the Roms, in order of preference
     */
    static std::vector<u32> shippedRoms(ModelPreset model);

    /** @brief  Checks if a configuration option would be accepted.
     *
     *  The check is performed in the calling thread and does not change the
     *  configuration. It is not needed before set(), which validates the value
     *  itself, but it lets a caller skip a request that is known to fail.
     *
     *  @param opt      The option to check
     *  @param value    The option's value
     *  @throw CoreError if the value would be rejected
     */
    void check(Opt opt, i64 value);

    /** @brief  Checks if a configuration option would be accepted.
     *  @param opt      The option to check
     *  @param value    The option's value
     *  @param id       The component to configure
     *  @throw CoreError if the value would be rejected
     */
    void check(Opt opt, i64 value, isize id);

    /** @brief  Exports the current configuration.
     *
     *  The current configuration is exported in form of a RetroShell script.
     *  Reading in the script at a later point will restore the configuration.
     *
     *  @param path The path of the script file.
     *  @param diff When set to true, the script will only contains settings
     *              for items that differ from the default configuration.
     *              This feature is useful for debugging to compare two virtual
     *              machine configurations.
     */
    void exportConfig(const std::filesystem::path &path, bool diff = false) const;
    /// Writes the configuration into a stream (see exportConfig()).
    void exportConfig(std::ostream &stream, bool diff = false) const;
    
    
    /// @}
    /// @name Danger zone
    /// @{

    /* DANGER ZONE
     *
     * The functions below bypass the dedicated functions of this API. Almost
     * all functionality is available through the dedicated functions, which
     * should be preferred.
     *
     *   put(), putAsync() : Feed raw commands into the command queue. The set
     *                       of commands, their payload layout and their
     *                       lifetime requirements (some commands carry
     *                       pointers to objects owned by the caller) are
     *                       internal to the emulator and may change between
     *                       versions.
     *   call(), callAsync() : Run an arbitrary function on the emulator
     *                       thread. The function can reach all internals of
     *                       the emulator and is responsible for keeping them
     *                       consistent. What it touches is not covered by any
     *                       compatibility promise.
     */

    /** @brief  Runs a function on the emulator thread and waits until it is done.
     *
     *  @warning This is an advanced interface, see above.
     *
     *  The function is carried out in the order of the commands that have been
     *  queued before, and never while a frame is computed or while another
     *  thread has suspended the emulator. An exception thrown by the function
     *  is passed on to the caller.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the request (see put()).
     */
    void call(const std::function<void()> &fn);

    /** @brief  Queues a function for the emulator thread without waiting for it.
     *
     *  @warning This is an advanced interface, see above.
     *
     *  This is the asynchronous counterpart of call(). The function is carried
     *  out by the emulator thread at some later time, so everything it refers
     *  to must stay valid until then. A failure of the function cannot be
     *  passed on to the caller. If 'done' is given, it is called on the
     *  emulator thread when the function has been carried out, with the
     *  exception it threw (or null). It is also called, on the calling thread,
     *  if the command queue is full and the request is dropped. Nothing is
     *  carried out as long as the emulator thread has not been launched.
     */
    void callAsync(std::function<void()> fn,
                   std::function<void(std::exception_ptr)> done = nullptr);

    /** @brief  Feeds a command into the command queue and waits for the result.
     *
     *  @warning This is an advanced interface, see above.
     *
     *  The function returns when the emulator thread has carried out the
     *  command. A command that fails throws the corresponding exception.
     *
     *  Because the queue is processed in order, all commands issued earlier
     *  (e.g., via putAsync()) have been carried out when the call returns.
     *  Commands that carry a pointer to an object of the caller can rely on
     *  that object being alive for the whole duration of the command.
     *
     *  @throw CoreError (CoreError::NOT_LAUNCHED) if the emulator thread cannot
     *  carry out the command, because it has not been launched yet, is halted or
     *  suspended. The same applies if the function is called from the emulator
     *  thread. Use putAsync() in these situations (it can also be called before
     *  the emulator thread is launched, in which case the command is carried out
     *  at launch), and for events that occur at a high rate (e.g., key presses
     *  or mouse movements).
     */
    void put(const Command &cmd, const std::string &str = "");
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, const std::string &str) { put(Command(type), str); }
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, i64 payload = 0, i64 payload2 = 0) { put(Command(type, payload, payload2)); }
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, ConfigCmd payload)  { put(Command(type, payload)); }
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, KeyCmd payload)  { put(Command(type, payload)); }
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, GamePadCmd payload)  { put(Command(type, payload)); }
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, CoordCmd payload)  { put(Command(type, payload)); }
    /// Shorthand for put(Command(type, payload)).
    void put(Cmd type, AlarmCmd payload)  { put(Command(type, payload)); }

    /** @brief  Feeds a command into the command queue without waiting for the result.
     *
     *  @warning This is an advanced interface, see put().
     *
     *  This is the asynchronous counterpart of put(). The command is carried out
     *  by the emulator thread at some later time. The caller must keep objects
     *  referenced by the command alive until it has been carried out (see sync()).
     */
    void putAsync(const Command &cmd, const std::string &str = "");
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, const std::string &str) { putAsync(Command(type), str); }
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, i64 payload = 0, i64 payload2 = 0) { putAsync(Command(type, payload, payload2)); }
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, ConfigCmd payload)  { putAsync(Command(type, payload)); }
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, KeyCmd payload)  { putAsync(Command(type, payload)); }
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, GamePadCmd payload)  { putAsync(Command(type, payload)); }
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, CoordCmd payload)  { putAsync(Command(type, payload)); }
    /// Shorthand for putAsync(Command(type, payload)).
    void putAsync(Cmd type, AlarmCmd payload)  { putAsync(Command(type, payload)); }

    /** @brief  Gives access to the internal components
     *
     *  @warning These are advanced interfaces. They return the internal objects
     *  the APIs operate on, bypassing all synchronization the dedicated API
     *  functions provide. Use them only while the emulator is suspended or from
     *  within a function passed to call(). To make use of the objects, include
     *  the corresponding internal headers. What they offer is not covered by
     *  any compatibility promise.
     *
     *  The getters that take a number throw a CoreError
     *  (CoreError::OPT_INV_ARG) if the number is out of range.
     */
    class Emulator &getEmulator();
    /// Returns the Amiga.
    class Amiga &getAmiga();
    /// Returns Agnus.
    class Agnus &getAgnus();
    /// Returns the logic analyzer.
    class LogicAnalyzer &getLogicAnalyzer();
    /// Returns the X-Ray visualizer.
    class XRay &getXRay();
    /// Returns the Copper.
    class Copper &getCopper();
    /// Returns the Blitter.
    class Blitter &getBlitter();
    /// Returns a CIA chip (nr = 0 for CIA A, 1 for CIA B).
    class CIA &getCIA(isize nr);
    /// Returns the CPU.
    class CPU &getCPU();
    /// Returns Denise.
    class Denise &getDenise();
    /// Returns the memory.
    class Memory &getMemory();
    /// Returns Paula.
    class Paula &getPaula();
    /// Returns the disk controller.
    class DiskController &getDiskController();
    /// Returns the UART.
    class UART &getUART();
    /// Returns the real-time clock.
    class RTC &getRTC();
    /// Returns the audio port.
    class AudioPort &getAudioPort();
    /// Returns a control port (nr = 0 or 1).
    class ControlPort &getControlPort(isize nr);
    /// Returns the joystick of a control port (port = 0 or 1).
    class Joystick &getJoystick(isize port);
    /// Returns the mouse of a control port (port = 0 or 1).
    class Mouse &getMouse(isize port);
    /// Returns the serial port.
    class SerialPort &getSerialPort();
    /// Returns the video port.
    class VideoPort &getVideoPort();
    /// Returns a floppy drive (nr = 0 ... 3).
    class FloppyDrive &getFloppyDrive(isize nr);
    /// Returns a hard drive (nr = 0 ... 3).
    class HardDrive &getHardDrive(isize nr);
    /// Returns the controller of a hard drive (nr = 0 ... 3).
    class HdController &getHdController(isize nr);
    /// Returns the keyboard.
    class Keyboard &getKeyboard();
    /// Returns the message queue.
    class MsgQueue &getMsgQueue();
    /// Returns the remote server manager.
    class RemoteManager &getRemoteManager();
    /// Returns RetroShell.
    class RetroShell &getRetroShell();
    /// Returns the user defaults storage.
    class Defaults &getDefaults();
    
    
    /// @}
};

}
