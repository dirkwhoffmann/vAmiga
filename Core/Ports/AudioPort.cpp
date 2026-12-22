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
#include <algorithm>
#include <cmath>

// This file generates the samples. All other parts are found in AudioPortBase.cpp

namespace vamiga {

AudioPort::AudioPort(Amiga& ref, isize objid) : SubComponent(ref, objid)
{
    subComponents = std::vector<CoreComponent *> {

        &filter,
        &detector
    };
}

void
AudioPort::synthesize(Cycle clock, Cycle target, long count)
{
    assert(target > clock);
    assert(count > 0);

    // Determine the number of elapsed cycles per audio sample
    double cps = (double)(target - clock) / (double)count;
    cdOffset = 0.0;

    // Synthesize samples
    synthesize(clock, count, cps);
}

void
AudioPort::synthesize(Cycle clock, Cycle target)
{
    assert(target > clock);

    // Do not synthesize anything if this is the run-ahead instance
    if (amiga.objid != 0) return;

    // Run the ASR algorithm (adaptive sample rate)
    updateSampleRateCorrection();
    
    // Determine the number of elapsed cycles per audio sample
    double cps = double(amiga.masterClockFrequency()) / (sampleRate + sampleRateCorrection);
    
    // Complete the sample that was started in the previous call
    cdOffset = (1.0 - fraction) * cps;

    // Determine how many samples we need to produce
    double exact = (double)(target - clock) / cps + fraction;

    // Extract the integer part and remember the rest
    double count; fraction = std::modf(exact, &count);
    
    // Synthesize samples
    synthesize(clock, (long)count, cps);
}

void
AudioPort::synthesize(Cycle clock, long count, double cyclesPerSample)
{
    bool muted = isMuted();

    // Send the MUTE message if needed
    if (muted != wasMuted) { msgQueue.put(Msg::MUTE, wasMuted = muted); }

    utl::AutoMutex lock(stream.mutex);

    // Check for a buffer overflow
    if (stream.free() < count) handleBufferOverflow();

    // Check if we can take a fast path
    if (config.idleFastPath) {

        if (muted) {

            // Fill with zeroes
            for (isize i = 0; i < count; i++) stream.write( SamplePair { 0, 0 } );
            stats.idleSamples += count;
            return;
        }
        if (!sampler[0].isActive() && !sampler[1].isActive() &&
            !sampler[2].isActive() && !sampler[3].isActive() &&
            !cdSampler.isActive((double)clock)) {

            // Copy zeroes if nothing can be heared any more
            auto latest = stream.isEmpty() ? SamplePair{} : stream.latest();
            if (std::abs(latest.l) + std::abs(latest.r) < 1e-8) {
                
                for (isize i = 0; i < count; i++) stream.write(SamplePair{});
                stats.idleSamples += count;
                    return;
            }
        }
    }

    // Take the slow path
    switch (config.samplingMethod) {

        case SamplingMethod::NONE:      synthesize<SamplingMethod::NONE>(clock, count, cyclesPerSample); break;
        case SamplingMethod::NEAREST:   synthesize<SamplingMethod::NEAREST>(clock, count, cyclesPerSample); break;
        case SamplingMethod::LINEAR:    synthesize<SamplingMethod::LINEAR>(clock, count, cyclesPerSample); break;

        default:
            fatalError;
    }
}

template <SamplingMethod method> void
AudioPort::synthesize(Cycle clock, long count, double cyclesPerSample)
{
    assert(count > 0);

    float vol0 = vol[0]; float pan0 = pan[0];
    float vol1 = vol[1]; float pan1 = pan[1];
    float vol2 = vol[2]; float pan2 = pan[2];
    float vol3 = vol[3]; float pan3 = pan[3];
    bool fading = volL.isFading() || volR.isFading();

    double cycle = (double)clock;
    bool loEnabled = filter.loFilterEnabled();
    bool ledEnabled = filter.ledFilterEnabled();
    bool hiEnabled = filter.hiFilterEnabled();
    bool cdEnabled = cdSampler.isActive(cycle);
    float cdVol = cdGain();

    for (isize i = 0; i < count; i++) {

        float ch0 = sampler[0].interpolate <method> ((Cycle)cycle) * vol0;
        float ch1 = sampler[1].interpolate <method> ((Cycle)cycle) * vol1;
        float ch2 = sampler[2].interpolate <method> ((Cycle)cycle) * vol2;
        float ch3 = sampler[3].interpolate <method> ((Cycle)cycle) * vol3;

        // Compute left and right channel output
        double l = ch0 * (1 - pan0) + ch1 * (1 - pan1) + ch2 * (1 - pan2) + ch3 * (1 - pan3);
        double r = ch0 * pan0 + ch1 * pan1 + ch2 * pan2 + ch3 * pan3;

        // Run the audio filter pipeline
        if (loEnabled) filter.loFilter.applyLP(l, r);
        if (ledEnabled) filter.ledFilter.applyLP(l, r);
        if (hiEnabled) filter.hiFilter.applyHP(l, r);

        // Add CD audio
        if (cdEnabled) {

            float cdl, cdr;
            cdSampler.interpolate(cycle + cdOffset, cdl, cdr);
            l += cdl * cdVol;
            r += cdr * cdVol;
        }

        // Modulate the master volume
        if (fading) { volL.shift(); volR.shift(); }

        // Apply master volume
        l *= volL;
        r *= volR;

        // Paula and the CD together can exceed the maximum level
        if (cdEnabled) {

            l = std::clamp(l, -0.999, 0.999);
            r = std::clamp(r, -0.999, 0.999);
        }

        // Prevent hearing loss
        assert(std::abs(l) < 1.0);
        assert(std::abs(r) < 1.0);

        // Write sample into ringbuffer
        stream.put( SamplePair { float(l), float(r) } );

        cycle += cyclesPerSample;
    }

    stats.producedSamples += count;
}

}
