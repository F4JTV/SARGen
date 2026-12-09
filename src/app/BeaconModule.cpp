// SPDX-License-Identifier: GPL-3.0-or-later
#include "BeaconModule.h"

#include <QPointF>

#include <algorithm>
#include <cmath>

namespace sargen {

namespace {
struct Preset {
    const char *name;
    dsp::BeaconParams params;
};

const Preset kPresets[] = {
    // Matches the recorded distress-beacon siren: 1700 -> 860 Hz, 2.42 sweeps/s,
    // RC-discharge curve (time constant = 0.185 s).
    {"Recorded beacon siren", {1700.0, 860.0, 2.42, dsp::SweepLaw::Exponential, 2.24, 0.90}},
    // Inside the ICAO Annex 10 limits: downward sweep >= 700 Hz between
    // 1600 and 300 Hz, 2-4 sweeps per second, modulation depth >= 0.85.
    {"ICAO linear sweep", {1600.0, 600.0, 3.0, dsp::SweepLaw::Linear, 2.24, 0.90}},
};
constexpr int kPresetCount = static_cast<int>(sizeof kPresets / sizeof kPresets[0]);
constexpr int kCustomPreset = kPresetCount;

bool near(double a, double b, double tol)
{
    return std::fabs(a - b) <= tol;
}
} // namespace

BeaconModule::BeaconModule(HackRfTransmitter *radio, QObject *parent)
    : TxModule(QStringLiteral("beacon"), 121.375e6, 32, false, radio, parent)
{
    m_p = kPresets[0].params;
    m_p.startHz = loadValue(QStringLiteral("startHz"), m_p.startHz).toDouble();
    m_p.endHz = loadValue(QStringLiteral("endHz"), m_p.endHz).toDouble();
    m_p.sweepRateHz = loadValue(QStringLiteral("sweepRateHz"), m_p.sweepRateHz).toDouble();
    m_p.law = static_cast<dsp::SweepLaw>(loadValue(QStringLiteral("law"), static_cast<int>(m_p.law)).toInt());
    m_p.curvature = loadValue(QStringLiteral("curvature"), m_p.curvature).toDouble();
    m_p.depth = loadValue(QStringLiteral("depth"), m_p.depth).toDouble();
    m_autoStopMinutes = loadValue(QStringLiteral("autoStopMinutes"), 0).toInt();
    m_preset = matchingPreset();

    connect(m_radio, &HackRfTransmitter::sessionFinished, this, [this](const QString &owner, bool) {
        if (owner == moduleId())
            m_source.reset();
    });
}

QStringList BeaconModule::presetNames() const
{
    QStringList names;
    for (const Preset &p : kPresets)
        names << tr(p.name);
    names << tr("Custom");
    return names;
}

int BeaconModule::matchingPreset() const
{
    for (int i = 0; i < kPresetCount; ++i) {
        const dsp::BeaconParams &q = kPresets[i].params;
        if (near(q.startHz, m_p.startHz, 0.5) && near(q.endHz, m_p.endHz, 0.5)
            && near(q.sweepRateHz, m_p.sweepRateHz, 0.005) && q.law == m_p.law
            && (q.law == dsp::SweepLaw::Linear || near(q.curvature, m_p.curvature, 0.005))
            && near(q.depth, m_p.depth, 0.005))
            return i;
    }
    return kCustomPreset;
}

void BeaconModule::setPreset(int preset)
{
    if (preset < 0 || preset >= kPresetCount) {
        if (m_preset != kCustomPreset) {
            m_preset = kCustomPreset;
            emit paramsChanged();
        }
        return;
    }
    m_p = kPresets[preset].params;
    m_preset = preset;
    changed(true);
}

void BeaconModule::changed(bool keepPreset)
{
    if (!keepPreset)
        m_preset = matchingPreset();
    save();
    if (m_source)
        m_source->setParams(m_p);
    emit paramsChanged();
}

void BeaconModule::save() const
{
    saveValue(QStringLiteral("startHz"), m_p.startHz);
    saveValue(QStringLiteral("endHz"), m_p.endHz);
    saveValue(QStringLiteral("sweepRateHz"), m_p.sweepRateHz);
    saveValue(QStringLiteral("law"), static_cast<int>(m_p.law));
    saveValue(QStringLiteral("curvature"), m_p.curvature);
    saveValue(QStringLiteral("depth"), m_p.depth);
    saveValue(QStringLiteral("autoStopMinutes"), m_autoStopMinutes);
}

void BeaconModule::setStartHz(double v)
{
    v = std::clamp(v, 100.0, 4000.0);
    if (near(v, m_p.startHz, 1e-6))
        return;
    m_p.startHz = v;
    changed();
}

void BeaconModule::setEndHz(double v)
{
    v = std::clamp(v, 100.0, 4000.0);
    if (near(v, m_p.endHz, 1e-6))
        return;
    m_p.endHz = v;
    changed();
}

void BeaconModule::setSweepRateHz(double v)
{
    v = std::clamp(v, 0.5, 10.0);
    if (near(v, m_p.sweepRateHz, 1e-9))
        return;
    m_p.sweepRateHz = v;
    changed();
}

void BeaconModule::setLaw(int v)
{
    const auto law = v == 0 ? dsp::SweepLaw::Linear : dsp::SweepLaw::Exponential;
    if (law == m_p.law)
        return;
    m_p.law = law;
    changed();
}

void BeaconModule::setCurvature(double v)
{
    v = std::clamp(v, 0.1, 8.0);
    if (near(v, m_p.curvature, 1e-9))
        return;
    m_p.curvature = v;
    changed();
}

void BeaconModule::setDepth(double v)
{
    v = std::clamp(v, 0.0, 1.0);
    if (near(v, m_p.depth, 1e-9))
        return;
    m_p.depth = v;
    changed();
}

void BeaconModule::setAutoStopMinutes(int v)
{
    v = std::clamp(v, 0, 24 * 60);
    if (v == m_autoStopMinutes)
        return;
    m_autoStopMinutes = v;
    save();
    emit paramsChanged();
}

QVariantList BeaconModule::sweepCurve() const
{
    // Two sweep periods, x in ms, y in Hz.
    QVariantList pts;
    const double period = 1000.0 / m_p.sweepRateHz;
    const int perSweep = 120;
    for (int s = 0; s < 2; ++s) {
        for (int i = 0; i <= perSweep; ++i) {
            const double frac = static_cast<double>(i) / perSweep;
            pts << QPointF(s * period + frac * period, dsp::sweepFrequencyAt(m_p, frac));
        }
    }
    return pts;
}

QVariantList BeaconModule::envelopeCurve() const
{
    // First 6 ms of the AM envelope (relative to full scale), x in ms.
    QVariantList pts;
    const int fs = 48000;
    dsp::SweepToneGenerator gen(fs, m_p);
    const double scale = 1.0 / (1.0 + m_p.depth);
    const int n = fs * 6 / 1000;
    for (int i = 0; i < n; ++i)
        pts << QPointF(i * 1000.0 / fs, (1.0 + m_p.depth * gen.next()) * scale);
    return pts;
}

QStringList BeaconModule::complianceIssues() const
{
    QStringList issues;
    if (m_p.endHz >= m_p.startHz)
        issues << tr("sweep is not downward");
    if (std::max(m_p.startHz, m_p.endHz) > 1600.0 || std::min(m_p.startHz, m_p.endHz) < 300.0)
        issues << tr("sweep leaves the 300-1600 Hz range");
    if (std::fabs(m_p.startHz - m_p.endHz) < 700.0)
        issues << tr("sweep span below 700 Hz");
    if (m_p.sweepRateHz < 2.0 || m_p.sweepRateHz > 4.0)
        issues << tr("sweep rate outside 2-4 Hz");
    if (m_p.depth < 0.85)
        issues << tr("modulation depth below 0.85");
    return issues;
}

QString BeaconModule::complianceText() const
{
    const QStringList issues = complianceIssues();
    if (issues.isEmpty())
        return tr("Within ICAO Annex 10 homing-signal limits");
    return tr("Outside ICAO Annex 10 limits: %1").arg(issues.join(QStringLiteral(", ")));
}

void BeaconModule::start()
{
    if (active())
        return;
    auto source = std::make_shared<dsp::BeaconAmSource>(sampleRate(), m_p);
    TxRequest r;
    r.label = tr("121.5 beacon");
    r.continuousSource = [source](int8_t *dst, size_t n) { source->fill(dst, n); };
    r.maxDurationSec = m_autoStopMinutes * 60.0;
    if (launch(r))
        m_source = source;
}

void BeaconModule::exportWav(const QUrl &url, double seconds)
{
    const auto audio = dsp::beaconAudio(m_p, 48000, std::clamp(seconds, 1.0, 600.0));
    const auto bytes = dsp::encodeWav16(audio, 48000);
    saveBytes(url, bytes.data(), static_cast<qint64>(bytes.size()), tr("Beacon audio (WAV 48 kHz)"));
}

void BeaconModule::exportIq(const QUrl &url, double seconds)
{
    const auto iq = dsp::beaconIq(m_p, sampleRate(), std::clamp(seconds, 0.5, 60.0));
    saveBytes(url, iq.data(), static_cast<qint64>(iq.size()),
              tr("Beacon IQ (cs8, %1 MS/s)").arg(sampleRate() / 1e6, 0, 'f', 0));
}

} // namespace sargen
