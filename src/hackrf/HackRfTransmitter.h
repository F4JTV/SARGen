// SPDX-License-Identifier: GPL-3.0-or-later
// Main-thread facade over TxWorker, exposed to QML as the "Radio" singleton.
#pragma once

#include "TxRequest.h"

#include <QObject>
#include <QStringList>
#include <QThread>

namespace sargen {

class TxWorker;

class HackRfTransmitter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool libraryLoaded READ libraryLoaded NOTIFY libraryChanged)
    Q_PROPERTY(QString libraryInfo READ libraryInfo NOTIFY libraryChanged)
    Q_PROPERTY(bool devicePresent READ devicePresent NOTIFY deviceChanged)
    Q_PROPERTY(QString deviceInfo READ deviceInfo NOTIFY deviceChanged)
    Q_PROPERTY(bool detecting READ detecting NOTIFY deviceChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool onAir READ onAir NOTIFY stateChanged)
    Q_PROPERTY(bool waiting READ waiting NOTIFY stateChanged)
    Q_PROPERTY(QString owner READ owner NOTIFY stateChanged)
    Q_PROPERTY(int burstIndex READ burstIndex NOTIFY progressChanged)
    Q_PROPERTY(int burstTotal READ burstTotal NOTIFY progressChanged)
    Q_PROPERTY(double secondsToNext READ secondsToNext NOTIFY progressChanged)
    Q_PROPERTY(double elapsedSeconds READ elapsedSeconds NOTIFY progressChanged)
    Q_PROPERTY(double sampleRate READ sampleRate WRITE setSampleRate NOTIFY settingsChanged)
    Q_PROPERTY(double ppm READ ppm WRITE setPpm NOTIFY settingsChanged)
    Q_PROPERTY(QStringList log READ log NOTIFY logChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY logChanged)
    Q_PROPERTY(QStringList protectedBandsText READ protectedBandsText CONSTANT)

public:
    explicit HackRfTransmitter(QObject *parent = nullptr);
    ~HackRfTransmitter() override;

    bool libraryLoaded() const { return m_libraryLoaded; }
    QString libraryInfo() const { return m_libraryInfo; }
    bool devicePresent() const { return m_devicePresent; }
    QString deviceInfo() const { return m_deviceInfo; }
    bool detecting() const { return m_detecting; }
    bool busy() const { return m_busy; }
    bool onAir() const { return m_state == 1; }
    bool waiting() const { return m_state == 2; }
    QString owner() const { return m_owner; }
    int burstIndex() const { return m_burstIndex; }
    int burstTotal() const { return m_burstTotal; }
    double secondsToNext() const { return m_secondsToNext; }
    double elapsedSeconds() const { return m_elapsed; }
    double sampleRate() const { return m_sampleRate; }
    void setSampleRate(double rate);
    double ppm() const { return m_ppm; }
    void setPpm(double ppm);
    QStringList log() const { return m_log; }
    QString lastError() const { return m_lastError; }
    QStringList protectedBandsText() const;

    Q_INVOKABLE void detect();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void clearLog();
    // Empty string when the frequency may be used.
    Q_INVOKABLE QString checkFrequency(double hz) const;

    // Starts a session; returns an error message or an empty string.
    QString start(const TxRequest &request);
    void postMessage(const QString &text, bool isError) { appendLog(text, isError); }
    void setGain(const QString &owner, int vgaGain, bool ampEnabled);

signals:
    void libraryChanged();
    void deviceChanged();
    void stateChanged();
    void progressChanged();
    void settingsChanged();
    void logChanged();
    void sessionFinished(const QString &owner, bool ok);

private:
    void appendLog(const QString &text, bool isError);

    QThread m_thread;
    TxWorker *m_worker = nullptr;

    bool m_libraryLoaded = false;
    QString m_libraryInfo;
    bool m_devicePresent = false;
    QString m_deviceInfo = QStringLiteral("Not detected yet");
    bool m_detecting = false;
    bool m_busy = false;
    int m_state = 0;
    QString m_owner;
    int m_burstIndex = 0;
    int m_burstTotal = 0;
    double m_secondsToNext = 0.0;
    double m_elapsed = 0.0;
    double m_sampleRate = 2e6;
    double m_ppm = 0.0;
    QStringList m_log;
    QString m_lastError;
};

} // namespace sargen
