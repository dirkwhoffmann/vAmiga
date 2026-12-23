// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "AudioPort.h"
#include "Emulator.h"
#include "CIA.h"
#include "MsgQueue.h"
#include "utl/io.h"
#include "utl/support.h"
#include <algorithm>
#include <cmath>
#include <numbers>

/* This file contains the parts of the audio port that are very similar in
 * VirtualC64, vAmiga and Tiara. Please keep them aligned. The generation of the
 * samples is found in AudioPort.cpp.
 */

namespace vamiga {

//
// Parts that differ between the emulators
//

isize
AudioPort::minBufferSize()
{
    return 4096;
}

float
AudioPort::channelGain(i64 volume)
{
    // The scale factor matches the loudness of typical Amiga music with the
    // loudness of the other emulators (about -22 LUFS by default)
    auto result = float(pow(double(volume) / 100.0, 1.4) * 0.000025);
    if (wasmBuild) result *= 0.15f;

    return result;
}

float
AudioPort::cdGain()
{
    // A CD at full scale is as loud as two Paula channels at full volume, which
    // is the maximum Paula can output on one side (32768 = 4 * 128 * 64)
    return channelGain(100) / 2;
}

//
// Common parts
//

float
AudioPort::panFactor(i64 pan)
{
    // The pan is an angle. A full turn covers 400 units.
    return float(0.5 * (std::sin(double(pan) * std::numbers::pi / 200.0) + 1.0));
}

void
AudioPort::setMasterVolume(utl::Animated<float> &volume, i64 value)
{
    // The new volume takes effect at once, unless the output is silent
    volume.maximum = std::pow(double(value) / 50.0, 1.4);
    emulator.isRunning() && !emulator.isWarping() ? volume.fadeIn(0) : volume.fadeOut(0);
}

void
AudioPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        auto metrics = cacheMetrics();

        paula.channel0.dump(category, os);
        os << std::endl;
        paula.channel1.dump(category, os);
        os << std::endl;
        paula.channel2.dump(category, os);
        os << std::endl;
        paula.channel3.dump(category, os);
        os << std::endl;
        os << tab("Master volume left");
        os << flt(volL.current) << " (0 ... " << flt(volL.maximum) << ")" << std::endl;
        os << tab("Master volume right");
        os << flt(volR.current) << " (0 ... " << flt(volR.maximum) << ")" << std::endl;
        os << tab("Channel 0 volume");
        os << flt(vol[0]) << std::endl;
        os << tab("Channel 0 pan");
        os << flt(pan[0]) << std::endl;
        os << tab("Channel 1 volume");
        os << flt(vol[1]) << std::endl;
        os << tab("Channel 1 pan");
        os << flt(pan[1]) << std::endl;
        os << tab("Channel 2 volume");
        os << flt(vol[2]) << std::endl;
        os << tab("Channel 2 pan");
        os << flt(pan[2]) << std::endl;
        os << tab("Channel 3 volume");
        os << flt(vol[3]) << std::endl;
        os << tab("Channel 3 pan");
        os << flt(pan[3]) << std::endl;
        os << tab("Muted");
        os << bol(isMuted()) << std::endl;
        os << tab("Sample rate");
        os << flt(double(sampleRate)) << " Hz" << std::endl;
        os << tab("Sample rate correction");
        os << flt(metrics.sampleRateCorrection) << " Hz" << std::endl;
        os << tab("Buffer capacity");
        os << dec(stream.cap()) << std::endl;
        os << tab("Fill level");
        os << flt(metrics.fillLevel) << std::endl;
        os << tab("Buffer underflows");
        os << dec(metrics.bufferUnderflows) << std::endl;
        os << tab("Buffer overflows");
        os << dec(metrics.bufferOverflows) << std::endl;
    }
}

AudioPortInfo
AudioPort::cacheInfo() const
{
    AudioPortInfo result;

    result.isMuted = isMuted();

    return result;
}

AudioPortMetrics
AudioPort::cacheMetrics() const
{
    // The statistics are also updated by the audio thread
    utl::AutoMutex lock(stream.mutex);

    auto result = stats;
    result.fillLevel = stream.fillLevel();
    result.sampleRateCorrection = sampleRateCorrection;

    return result;
}

bool
AudioPort::isMuted() const
{
    if (volL.isFading() || volR.isFading()) return false;
    return volL + volR == 0.0f || (!motherboard.hasCdDrive() && vol[0] + vol[1] + vol[2] + vol[3] == 0.0f);
}

void
AudioPort::_didLoad()
{
    for (isize i = 0; i < 4; i++) sampler[i].reset();
    cdSampler.reset();
}

void
AudioPort::_didReset(bool hard)
{
    {   utl::AutoMutex lock(stream.mutex);

        stats = { };
    }
    for (isize i = 0; i < 4; i++) sampler[i].reset();
    cdSampler.reset();
    clear();
}

void
AudioPort::_run()
{
    if (!emulator.isWarping()) unmute(10000);
}

void
AudioPort::_pause()
{
    eliminateCracks();
    mute();
}

void
AudioPort::_warpOn()
{
    eliminateCracks();
    mute();
}

void
AudioPort::_warpOff()
{
    if (emulator.isRunning()) unmute(10000);
}

void
AudioPort::_focus()
{
    if (emulator.isRunning() && !emulator.isWarping()) unmute(100000);
}

void
AudioPort::_unfocus()
{
    mute(100000);
}

i64
AudioPort::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::AUD_VOL0:         return config.vol[0];
        case Opt::AUD_VOL1:         return config.vol[1];
        case Opt::AUD_VOL2:         return config.vol[2];
        case Opt::AUD_VOL3:         return config.vol[3];
        case Opt::AUD_PAN0:         return config.pan[0];
        case Opt::AUD_PAN1:         return config.pan[1];
        case Opt::AUD_PAN2:         return config.pan[2];
        case Opt::AUD_PAN3:         return config.pan[3];
        case Opt::AUD_VOLL:     return config.volL;
        case Opt::AUD_VOLR:     return config.volR;
        case Opt::AUD_BUFFER_SIZE:  return i64(config.bufferSize);
        case Opt::AUD_ASR:          return i64(config.asr);
        case Opt::AUD_SAMPLING_METHOD:  return i64(config.samplingMethod);
        case Opt::AUD_FASTPATH:         return i64(config.idleFastPath);

        default:
            fatalError;
    }
}

void
AudioPort::checkOption(Opt opt, i64 value)
{
    auto checkRange = [&](i64 min, i64 max) {

        if (value < min || value > max) {

            auto range = std::to_string(min) + " ... " + std::to_string(max);
            throw CoreError(CoreError::OPT_INV_ARG, range);
        }
    };

    switch (opt) {

        case Opt::AUD_VOL0:
        case Opt::AUD_VOL1:
        case Opt::AUD_VOL2:
        case Opt::AUD_VOL3:
        case Opt::AUD_VOLL:
        case Opt::AUD_VOLR:

            checkRange(0, 100);
            return;

        case Opt::AUD_PAN0:
        case Opt::AUD_PAN1:
        case Opt::AUD_PAN2:
        case Opt::AUD_PAN3:

            // One full turn in either direction
            checkRange(-400, 400);
            return;

        case Opt::AUD_BUFFER_SIZE:

            checkRange(minBufferSize(), 65536);
            return;

        case Opt::AUD_ASR:

            return;

        case Opt::AUD_SAMPLING_METHOD:

            if (!SamplingMethodEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, SamplingMethodEnum::keyList());
            }
            return;

        case Opt::AUD_FASTPATH:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
AudioPort::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    isize channel = 0;

    switch (opt) {

        case Opt::AUD_VOL3: channel++; [[fallthrough]];
        case Opt::AUD_VOL2: channel++; [[fallthrough]];
        case Opt::AUD_VOL1: channel++; [[fallthrough]];
        case Opt::AUD_VOL0:

            config.vol[channel] = value;
            vol[channel] = channelGain(value);
            return;

        case Opt::AUD_PAN3: channel++; [[fallthrough]];
        case Opt::AUD_PAN2: channel++; [[fallthrough]];
        case Opt::AUD_PAN1: channel++; [[fallthrough]];
        case Opt::AUD_PAN0:

            config.pan[channel] = value;
            pan[channel] = panFactor(value);
            return;

        case Opt::AUD_VOLL:

            config.volL = value;
            setMasterVolume(volL, value);
            return;

        case Opt::AUD_VOLR:

            config.volR = value;
            setMasterVolume(volR, value);
            return;

        case Opt::AUD_BUFFER_SIZE:
        {
            config.bufferSize = isize(value);

            utl::AutoMutex lock(stream.mutex);
            stream.resize(config.bufferSize);
            stream.wipeOut();
            stream.alignWritePtr();
            return;
        }

        case Opt::AUD_ASR:

            config.asr = bool(value);
            return;

        case Opt::AUD_SAMPLING_METHOD:

            config.samplingMethod = SamplingMethod(value);
            return;

        case Opt::AUD_FASTPATH:

            config.idleFastPath = bool(value);
            return;

        default:
            fatalError;
    }
}

void
AudioPort::setSampleRate(double hz)
{
    // The sample rate is in use while samples are generated
    utl::AutoMutex lock(stream.mutex);

    // Set the sample rate or get it from the detector if none is provided
    if (hz != 0.0) {

        sampleRate = hz;
        logmsg(LOG_AUD, "setSampleRate(%.2f)\n", double(sampleRate));

    } else {

        sampleRate = detector.sampleRate();
        logmsg(LOG_AUD, "setSampleRate(%.2f) (predicted)\n", double(sampleRate));
    }

    // Inform the audio filter about the new sample rate
    filter.setup(sampleRate);
}

void
AudioPort::updateSampleRateCorrection()
{
    if (config.asr) {

        // Compute a correction from the difference to the ideal fill level
        auto correction = (0.5 - stream.fillLevel()) * 4000;

        // Smooth it out
        sampleRateCorrection = (sampleRateCorrection * 0.75) + (correction * 0.25);

        logmsg(LOG_AUDBUF, "ASR correction: %.0f Hz (fill: %.2f)\n",
               double(sampleRateCorrection), stream.fillLevel());

    } else {

        sampleRateCorrection = 0.0;
    }
}

void
AudioPort::handleBufferUnderflow()
{
    // Wipe out the buffer and reset the write pointer
    stream.clear(SamplePair { 0, 0 });
    stream.alignWritePtr();

    // Determine the elapsed seconds since the last pointer adjustment
    auto elapsed = utl::Time::now() - lastAlignment;
    lastAlignment = utl::Time::now();

    // Adjust the sample rate if the emulator runs under normal conditions
    if (emulator.isRunning() && !emulator.isWarping()) {

        stats.bufferUnderflows++;
        logmsg(LOG_AUDBUF, "Audio buffer underflow after %f seconds\n", elapsed.asSeconds());

        setSampleRate(double(host.getConfig().sampleRate));

        // Inform the GUI
        msgQueue.put(Msg::AUDBUF_UNDERFLOW, elapsed.asMilliseconds());
    }
}

void
AudioPort::handleBufferOverflow()
{
    // Reset the write pointer
    stream.alignWritePtr();

    // Determine the elapsed seconds since the last pointer adjustment
    auto elapsed = utl::Time::now() - lastAlignment;
    lastAlignment = utl::Time::now();

    // Adjust the sample rate if the emulator runs under normal conditions
    if (emulator.isRunning() && !emulator.isWarping()) {

        stats.bufferOverflows++;
        logmsg(LOG_AUDBUF, "Audio buffer overflow after %f seconds\n", elapsed.asSeconds());

        setSampleRate(double(host.getConfig().sampleRate));

        // Inform the GUI
        msgQueue.put(Msg::AUDBUF_OVERFLOW, elapsed.asMilliseconds());
    }
}

void
AudioPort::ignoreNextUnderOrOverflow()
{
    utl::AutoMutex lock(stream.mutex);
    lastAlignment = utl::Time::now();
}

void
AudioPort::clear()
{
    utl::AutoMutex lock(stream.mutex);

    logmsg(LOG_AUDBUF, "Clearing the audio sample buffer\n");

    // Wipe out the ringbuffer
    stream.wipeOut();
    stream.alignWritePtr();

    // Wipe out the filter buffers
    filter.clear();
}

void
AudioPort::eliminateCracks()
{
    utl::AutoMutex lock(stream.mutex);

    stream.eliminateCracks();
    volL.current = 0;
    volR.current = 0;
}

isize
AudioPort::copyMono(float *buffer, isize n)
{
    /* This function runs on the audio thread. The emulator thread generates
     * samples and adjusts the sample rate under the same lock.
     */
    utl::AutoMutex lock(stream.mutex);

    // Inform the sample rate detector about the number of requested samples
    detector.feed(n);

    // Copy sound samples
    auto count = stream.copyMono(buffer, n);
    stats.consumedSamples += count;

    // Check for a buffer underflow
    if (count < n) handleBufferUnderflow();

    return count;
}

isize
AudioPort::copyStereo(float *left, float *right, isize n)
{
    /* This function runs on the audio thread. The emulator thread generates
     * samples and adjusts the sample rate under the same lock.
     */
    utl::AutoMutex lock(stream.mutex);

    // Inform the sample rate detector about the number of requested samples
    detector.feed(n);

    // Copy sound samples
    auto count = stream.copyStereo(left, right, n);
    stats.consumedSamples += count;

    // Check for a buffer underflow
    if (count < n) handleBufferUnderflow();

    return count;
}

isize
AudioPort::copyInterleaved(float *buffer, isize n)
{
    /* This function runs on the audio thread. The emulator thread generates
     * samples and adjusts the sample rate under the same lock.
     */
    utl::AutoMutex lock(stream.mutex);

    // Inform the sample rate detector about the number of requested samples
    detector.feed(n);

    // Copy sound samples
    auto count = stream.copyInterleaved(buffer, n);
    stats.consumedSamples += count;

    // Check for a buffer underflow
    if (count < n) handleBufferUnderflow();

    return count;
}

}
