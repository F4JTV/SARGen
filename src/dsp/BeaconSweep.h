// SPDX-License-Identifier: GPL-3.0-or-later
// 121.5 MHz-style distress homing signal: AM carrier modulated by a
// downward swept audio tone (the familiar "siren" heard on ELT/EPIRB/PLB
// homing transmitters).
#pragma once

#include "DspCommon.h"

#include <mutex>

namespace sargen::dsp {

enum class SweepLaw {
    Linear = 0,      // frequency falls linearly from start to end
    Exponential = 1, // RC-discharge-like curve (fast at first, then slower)
};

struct BeaconParams {
    double startHz = 1700.0;   // frequency at the beginning of each sweep
    double endHz = 860.0;      // frequency at the end of each sweep
    double sweepRateHz = 2.42; // sweeps per second
    SweepLaw law = SweepLaw::Exponential;
    double curvature = 2.24;   // exponential law: sweep period / time constant
    double depth = 0.90;       // AM modulation index, 0..1
};

// Instantaneous audio frequency at position frac (0..1) within one sweep.
double sweepFrequencyAt(const BeaconParams &p, double frac);

// Audio-domain swept tone with continuous phase across sweeps.
class SweepToneGenerator
{
public:
    SweepToneGenerator(double sampleRate, const BeaconParams &params);

    void setParams(const BeaconParams &params);
    const BeaconParams &params() const { return m_params; }

    // Next audio sample in [-1, 1].
    double next();

private:
    void recompute();

    double m_fs;
    BeaconParams m_params;
    double m_sweepPos = 0.0;  // 0..1 within current sweep
    double m_sweepStep = 0.0; // increment of m_sweepPos per sample
    double m_expValue = 1.0;  // exp(-k * pos), updated recursively
    double m_expRatio = 1.0;  // exp(-k * step)
    double m_expFloor = 0.0;  // exp(-k)
    double m_phase = 0.0;     // audio phase in cycles
};

// Continuous AM IQ source for the HackRF. Thread-safe parameter updates.
class BeaconAmSource
{
public:
    BeaconAmSource(double sampleRate, const BeaconParams &params);

    void setParams(const BeaconParams &params);

    // Fills nSamples interleaved cs8 IQ samples (2 * nSamples bytes).
    void fill(int8_t *dst, size_t nSamples);

private:
    std::mutex m_mutex;
    SweepToneGenerator m_tone;
    BeaconParams m_pending;
    bool m_hasPending = false;
};

// Audio (siren only) for WAV export.
std::vector<float> beaconAudio(const BeaconParams &params, int sampleRate, double seconds);

// AM IQ block of the given duration (for IQ file export).
IqBuffer beaconIq(const BeaconParams &params, double sampleRate, double seconds);

} // namespace sargen::dsp
