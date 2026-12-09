// SPDX-License-Identifier: GPL-3.0-or-later
// Common base for the three generator modules: frequency, gain, settings
// persistence and ownership of the shared transmitter.
#pragma once

#include "../hackrf/HackRfTransmitter.h"

#include <QObject>
#include <QSettings>
#include <QUrl>
#include <QVariant>

namespace sargen {

class TxModule : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString moduleId READ moduleId CONSTANT)
    Q_PROPERTY(double frequencyHz READ frequencyHz WRITE setFrequencyHz NOTIFY frequencyChanged)
    Q_PROPERTY(double defaultFrequencyHz READ defaultFrequencyHz CONSTANT)
    Q_PROPERTY(QString frequencyError READ frequencyError NOTIFY frequencyChanged)
    Q_PROPERTY(int vgaGain READ vgaGain WRITE setVgaGain NOTIFY gainChanged)
    Q_PROPERTY(bool ampEnabled READ ampEnabled WRITE setAmpEnabled NOTIFY gainChanged)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)

public:
    TxModule(const QString &id, double defaultFrequencyHz, int defaultVga, bool defaultAmp,
             HackRfTransmitter *radio, QObject *parent = nullptr);

    QString moduleId() const { return m_id; }
    double frequencyHz() const { return m_frequencyHz; }
    void setFrequencyHz(double hz);
    double defaultFrequencyHz() const { return m_defaultFrequencyHz; }
    QString frequencyError() const;
    int vgaGain() const { return m_vgaGain; }
    void setVgaGain(int gain);
    bool ampEnabled() const { return m_ampEnabled; }
    void setAmpEnabled(bool on);
    bool active() const { return m_radio->busy() && m_radio->owner() == m_id; }

    Q_INVOKABLE void stop();

signals:
    void frequencyChanged();
    void gainChanged();
    void activeChanged();
    // One-line feedback for the UI (export results, validation errors).
    void notice(const QString &text, bool isError);

protected:
    QVariant loadValue(const QString &key, const QVariant &fallback) const;
    void saveValue(const QString &key, const QVariant &value) const;
    // Fills owner/frequency/rate/gain fields and starts the session.
    bool launch(TxRequest request);
    void report(const QString &text, bool isError);
    static QString localPath(const QUrl &url);
    // Writes raw bytes to a user-chosen file (Unicode paths safe on Windows).
    bool saveBytes(const QUrl &url, const void *data, qint64 size, const QString &what);
    double sampleRate() const { return m_radio->sampleRate(); }

    HackRfTransmitter *m_radio;

private:
    QString m_id;
    // One instance per module: writes stay in memory and are flushed to
    // disk by Qt from the event loop instead of on every keystroke.
    mutable QSettings m_settings;
    double m_defaultFrequencyHz;
    double m_frequencyHz;
    int m_vgaGain;
    bool m_ampEnabled;
};

} // namespace sargen
