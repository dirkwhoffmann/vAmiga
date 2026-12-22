// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

/* Records the audio output of the core, to verify that a change to the audio
 * code does not alter it:
 *
 *     VAAudioCompare <folder> <kickstart> <disk> ... (before the change, into "before")
 *     VAAudioCompare <folder> <kickstart> <disk> ... (after the change, into "after")
 *     diff before/hashes.txt after/hashes.txt
 *
 * The Kickstart ROM and the disks are not part of the repository.
 *
 * Both runs must use the same build type and the same compiler.
 */

#include "vaconfig.h"
#include "VAmiga.h"
#include "Emulator.h"
#include "AudioRecorder.h"

using namespace vamiga;

int main(int argc, char **argv)
{
    if (argc < 4) { printf("Skipped. Usage: %s <folder> <kickstart> <disk> ...\n", argv[0]); return 0; }

    AudioRecorder rec(argv[1]);
    const char *names[] = { "none", "nearest", "linear" };

    for (int method = 0; method < 3; method++) for (int media = 3; media < argc; media++) {

        Emulator emu; emu.initialize();
        emu.set(Opt::HOST_SAMPLE_RATE, 48000);
        emu.set(Opt::AUD_ASR, 0);
        emu.set(Opt::AUD_SAMPLING_METHOD, method);
        emu.set(Opt::AUD_FILTER_TYPE, method + 1);
        emu.set(Opt::AUD_PAN2, 100);
        emu.set(Opt::AUD_VOL3, 60);
        emu.main.mem.loadRom(std::filesystem::path(argv[2]));
        emu.main.df0.swapDisk(std::filesystem::path(argv[media]));
        emu.main.powerOn(); emu.state = ExecState::RUNNING; emu.main.run();

        rec.frames(emu, 2500);
        emu.set(Opt::AUD_VOLL, 90); rec.frames(emu, 60);
        emu.main.unfocus(); rec.frames(emu, 90);
        emu.main.focus(); rec.frames(emu, 90);
        emu.main.warpOn(); rec.frames(emu, 30);
        emu.main.warpOff(); rec.frames(emu, 90);
        rec.save("amiga-" + std::to_string(media - 3) + "-" + names[method]);
    }
    return 0;
}
