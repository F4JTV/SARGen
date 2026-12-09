// SPDX-License-Identifier: GPL-3.0-or-later
#include "BeaconSweep.h"

#include <algorithm>

namespace sargen::dsp {

namespace {
BeaconParams sanitized(BeaconParams p)
{
    p.startHz = std::clamp(p.startHz, 100.0, 4000.0);
    p.endHz = std::clamp(p.endHz, 100.0, 4000.0);
    p.sweepRateHz = std::clamp(p.sweepRateHz, 0.5, 10.0);
    p.curvature = std::clamp(p.curvature, 0.1, 8.0);
    p.depth = std::clamp(p.depth, 0.0, 1.0);
    return p;
}
} // namespace

double sweepFrequencyAt(const BeaconParams &raw, double frac)
{
    const BeaconParams p = sanitized(raw);
    frac = std::clamp(frac, 0.0, 1.0);
    if (p.law == SweepLaw::Linear)
        return p.startHz + (p.endHz - p.startHz) * frac;
    const double k = p.curvature;
    const double floorV = std::exp(-k);
    const double shape = (std::exp(-k * frac) - floorV) / (1.0 - floorV); // 1 -> 0
    return p.endHz + (p.startHz - p.endHz) * shape;
}

SweepToneGenerator::SweepToneGenerator(double sampleRate, const BeaconParams &params)
    : m_fs(sampleRate), m_params(sanitized(params))
{
    recompute();
}

void SweepToneGenerator::setParams(const BeaconParams &params)
{
    m_params = sanitized(params);
    recompute();
}

void SweepToneGenerator::recompute()
{
    m_sweepStep = m_params.sweepRateHz / m_fs;
    const double k = m_params.curvature;
    m_expRatio = std::exp(-k * m_sweepStep);
    m_expFloor = std::exp(-k);
    m_expValue = std::exp(-k * m_sweepPos);
}

double SweepToneGenerator::next()
{
    double f;
    if (m_params.law == SweepLaw::Linear) {
        f = m_params.startHz + (m_params.endHz - m_params.startHz) * m_sweepPos;
    } else {
        const double shape = (m_expValue - m_expFloor) / (1.0 - m_expFloor);
        f = m_params.endHz + (m_params.startHz - m_params.endHz) * shape;
    }

    const float s = sineTable().sinCycles(m_phase);

    m_phase += f / m_fs;
    if (m_phase >= 1.0)
        m_phase -= 1.0;

    m_sweepPos += m_sweepStep;
    m_expValue *= m_expRatio;
    if (m_sweepPos >= 1.0) {
        // New sweep: frequency jumps back to start, audio phase stays continuous.
        m_sweepPos -= 1.0;
        m_expValue = std::exp(-m_params.curvature * m_sweepPos);
    }
    return s;
}

BeaconAmSource::BeaconAmSource(double sampleRate, const BeaconParams &params)
    : m_tone(sampleRate, params)
{
}

void BeaconAmSource::setParams(const BeaconParams &params)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_pending = params;
    m_hasPending = true;
}

void BeaconAmSource::fill(int8_t *dst, size_t nSamples)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_hasPending) {
            m_tone.setParams(m_pending);
            m_hasPending = false;
        }
    }
    const double m = m_tone.params().depth;
    // Normalise so that the envelope peak (1 + m) maps to full scale:
    // no overmodulation and no clipping whatever the depth.
    const double scale = 1.0 / (1.0 + m);
    for (size_t n = 0; n < nSamples; ++n) {
        const double env = (1.0 + m * m_tone.next()) * scale;
        dst[2 * n] = toInt8(env);
        dst[2 * n + 1] = 0;
    }
}

std::vector<float> beaconAudio(const BeaconParams &params, int sampleRate, double seconds)
{
    SweepToneGenerator gen(sampleRate, params);
    const size_t n = static_cast<size_t>(seconds * sampleRate);
    std::vector<float> out(n);
    for (size_t i = 0; i < n; ++i)
        out[i] = static_cast<float>(0.9 * gen.next());
    return out;
}

IqBuffer beaconIq(const BeaconParams &params, double sampleRate, double seconds)
{
    BeaconAmSource src(sampleRate, params);
    const size_t n = static_cast<size_t>(seconds * sampleRate);
    IqBuffer iq(n * 2);
    src.fill(iq.data(), n);
    return iq;
}

} // namespace sargen::dsp
