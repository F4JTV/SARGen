// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../dsp/DspCommon.h"

#include <QString>

#include <cstdint>
#include <functional>
#include <memory>

namespace sargen {

// Everything the transmitter needs for one session.
struct TxRequest {
    QString owner;               // module id ("beacon", "pocsag", "epirb")
    QString label;               // shown in the log
    uint64_t frequencyHz = 0;    // wanted output frequency (before ppm correction)
    double sampleRate = 2e6;
    double ppm = 0.0;            // reference oscillator correction
    int vgaGain = 20;            // 0..47 dB
    bool ampEnabled = false;     // +11..14 dB RF amplifier

    // Continuous mode: generator called from the USB thread.
    std::function<void(int8_t *, size_t)> continuousSource;
    double maxDurationSec = 0.0; // 0 = until stopped

    // Burst mode: the same burst repeated burstCount times (0 = until stopped).
    std::shared_ptr<const dsp::IqBuffer> burst;
    int burstCount = 1;
    double intervalSec = 50.0;   // start-to-start
    double jitterSec = 0.0;      // uniform random +/- added to each interval

    bool isContinuous() const { return static_cast<bool>(continuousSource); }
};

// Frequencies where a generated distress signal must never be radiated.
struct ProtectedBand {
    double lowHz;
    double highHz;
    const char *name;
};

inline const ProtectedBand *protectedBands(int &count)
{
    static const ProtectedBand bands[] = {
        {121.45e6, 121.55e6, "121.5 MHz aeronautical emergency frequency"},
        {242.95e6, 243.05e6, "243 MHz military emergency frequency"},
        {405.95e6, 406.15e6, "406.0-406.1 MHz Cospas-Sarsat distress beacon band"},
    };
    count = static_cast<int>(sizeof bands / sizeof bands[0]);
    return bands;
}

// Returns an empty string when transmitting on hz is allowed.
inline QString checkTxFrequency(double hz, double occupiedHalfBandwidthHz = 25e3)
{
    if (hz < 1e6 || hz > 6e9)
        return QStringLiteral("Frequency outside the HackRF range (1 MHz - 6 GHz)");
    int n = 0;
    const ProtectedBand *b = protectedBands(n);
    for (int i = 0; i < n; ++i) {
        if (hz + occupiedHalfBandwidthHz > b[i].lowHz && hz - occupiedHalfBandwidthHz < b[i].highHz)
            return QStringLiteral("Transmission blocked: %1 is protected (%2)")
                .arg(QString::number(hz / 1e6, 'f', 4) + QStringLiteral(" MHz"),
                     QString::fromLatin1(b[i].name));
    }
    return {};
}

} // namespace sargen
