// SPDX-License-Identifier: GPL-3.0-or-later
#include "TxModule.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <cmath>

namespace sargen {

TxModule::TxModule(const QString &id, double defaultFrequencyHz, int defaultVga, bool defaultAmp,
                   HackRfTransmitter *radio, QObject *parent)
    : QObject(parent), m_radio(radio), m_id(id), m_defaultFrequencyHz(defaultFrequencyHz)
{
    m_frequencyHz = loadValue(QStringLiteral("frequencyHz"), defaultFrequencyHz).toDouble();
    m_vgaGain = loadValue(QStringLiteral("vgaGain"), defaultVga).toInt();
    m_ampEnabled = loadValue(QStringLiteral("ampEnabled"), defaultAmp).toBool();
    connect(m_radio, &HackRfTransmitter::stateChanged, this, &TxModule::activeChanged);
}

QVariant TxModule::loadValue(const QString &key, const QVariant &fallback) const
{
    return m_settings.value(m_id + QLatin1Char('/') + key, fallback);
}

void TxModule::saveValue(const QString &key, const QVariant &value) const
{
    const QString k = m_id + QLatin1Char('/') + key;
    if (m_settings.value(k) != value)
        m_settings.setValue(k, value);
}

void TxModule::setFrequencyHz(double hz)
{
    hz = std::round(hz);
    if (hz == m_frequencyHz || active())
        return;
    m_frequencyHz = hz;
    saveValue(QStringLiteral("frequencyHz"), hz);
    emit frequencyChanged();
}

QString TxModule::frequencyError() const
{
    return checkTxFrequency(m_frequencyHz);
}

void TxModule::setVgaGain(int gain)
{
    gain = std::clamp(gain, 0, 47);
    if (gain == m_vgaGain)
        return;
    m_vgaGain = gain;
    saveValue(QStringLiteral("vgaGain"), gain);
    m_radio->setGain(m_id, m_vgaGain, m_ampEnabled);
    emit gainChanged();
}

void TxModule::setAmpEnabled(bool on)
{
    if (on == m_ampEnabled)
        return;
    m_ampEnabled = on;
    saveValue(QStringLiteral("ampEnabled"), on);
    m_radio->setGain(m_id, m_vgaGain, m_ampEnabled);
    emit gainChanged();
}

void TxModule::stop()
{
    if (active())
        m_radio->stop();
}

bool TxModule::launch(TxRequest request)
{
    request.owner = m_id;
    request.frequencyHz = static_cast<uint64_t>(m_frequencyHz);
    request.sampleRate = m_radio->sampleRate();
    request.vgaGain = m_vgaGain;
    request.ampEnabled = m_ampEnabled;
    const QString err = m_radio->start(request);
    if (!err.isEmpty()) {
        emit notice(err, true);
        return false;
    }
    return true;
}

void TxModule::report(const QString &text, bool isError)
{
    m_radio->postMessage(text, isError);
    emit notice(text, isError);
}

QString TxModule::localPath(const QUrl &url)
{
    return url.isLocalFile() ? QDir::toNativeSeparators(url.toLocalFile()) : url.toString();
}

bool TxModule::saveBytes(const QUrl &url, const void *data, qint64 size, const QString &what)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        report(QStringLiteral("Cannot write %1: %2").arg(QDir::toNativeSeparators(path), f.errorString()), true);
        return false;
    }
    if (f.write(static_cast<const char *>(data), size) != size) {
        report(QStringLiteral("Write error on %1: %2").arg(QDir::toNativeSeparators(path), f.errorString()), true);
        return false;
    }
    f.close();
    report(QStringLiteral("%1 saved: %2 (%3 kB)")
               .arg(what, QFileInfo(path).fileName())
               .arg(static_cast<double>(size) / 1024.0, 0, 'f', 0),
           false);
    return true;
}

} // namespace sargen
