// SPDX-License-Identifier: GPL-3.0-or-later
// Lives in its own thread: owns the HackRF handle and runs TX sessions.
#pragma once

#include "HackRfApi.h"
#include "TxRequest.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include <atomic>
#include <random>

namespace sargen {

// Shared with the libusb callback thread.
struct TxCallbackContext {
    enum Mode { Zeros = 0, Continuous = 1, Burst = 2 };
    std::atomic<int> mode{Zeros};
    std::function<void(int8_t *, size_t)> generator;
    const dsp::IqBuffer *burst = nullptr;
    size_t leadBytes = 0;
    size_t position = 0; // bytes consumed in the virtual stream (lead + burst)
    std::atomic<bool> burstDone{false};
    std::atomic<int> tailBuffers{0};
    std::atomic<uint64_t> buffersServed{0};
};

class TxWorker : public QObject
{
    Q_OBJECT
public:
    enum State { Idle = 0, OnAir = 1, Waiting = 2 };
    Q_ENUM(State)

    explicit TxWorker(QObject *parent = nullptr);
    ~TxWorker() override;

    // All of these run in the worker thread (call via QMetaObject::invokeMethod).
    void detect();
    void start(const sargen::TxRequest &request);
    void stop();
    void setGain(int vgaGain, bool ampEnabled);
    void shutdown();

signals:
    void libraryStatus(bool loaded, const QString &info);
    void detected(bool present, const QString &info);
    void stateChanged(int state, const QString &owner);
    void progress(int burstIndex, int burstTotal, double secondsToNext, double elapsedSec);
    void logMessage(const QString &text, bool isError);
    void finished(const QString &owner, bool ok);

private:
    void poll();
    // Opens the first HackRF (Android: through the USB Host API).
    hackrf_device *openHackRf(QString &error, QString *serial = nullptr, int *count = nullptr);
    void closeHackRf(hackrf_device *dev);
    bool openAndConfigure(QString &error);
    bool applyConfig(QString &error);
    bool startBurst();
    void stopStream();
    void closeDevice();
    void endSession(bool ok, const QString &reason);
    uint64_t correctedFrequency() const;

    QTimer *m_poll; // child of this worker so it follows moveToThread()
    hackrf_device *m_dev = nullptr;
    TxRequest m_req;
    TxCallbackContext m_ctx;
    State m_state = Idle;
    bool m_active = false;
    bool m_streaming = false;
    int m_burstIndex = 0;
    QElapsedTimer m_sessionClock;
    qint64 m_nextBurstAtMs = 0;
    qint64 m_lastBurstStartMs = 0;
    qint64 m_lastProgressMs = -1000;
    std::mt19937 m_rng{std::random_device{}()};
};

} // namespace sargen
