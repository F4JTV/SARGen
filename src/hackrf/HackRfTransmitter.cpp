// SPDX-License-Identifier: GPL-3.0-or-later
#include "HackRfTransmitter.h"

#include "HackRfApi.h"
#include "TxWorker.h"

#if defined(Q_OS_ANDROID)
#include "AndroidUsb.h"
#endif

#include <QDateTime>
#include <QSettings>

#include <algorithm>
#include <cmath>

namespace sargen {

HackRfTransmitter::HackRfTransmitter(QObject *parent) : QObject(parent)
{
    QSettings s;
    m_sampleRate = s.value(QStringLiteral("radio/sampleRate"), 2e6).toDouble();
    m_ppm = s.value(QStringLiteral("radio/ppm"), 0.0).toDouble();

    m_worker = new TxWorker;
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);

    connect(m_worker, &TxWorker::libraryStatus, this, [this](bool loaded, const QString &info) {
        m_libraryLoaded = loaded;
        m_libraryInfo = info;
        emit libraryChanged();
    });
    connect(m_worker, &TxWorker::detected, this, [this](bool present, const QString &info) {
        m_detecting = false;
        m_devicePresent = present;
        m_deviceInfo = info;
        emit deviceChanged();
    });
    connect(m_worker, &TxWorker::stateChanged, this, [this](int state, const QString &owner) {
        m_state = state;
        if (!owner.isEmpty())
            m_owner = owner;
        emit stateChanged();
    });
    connect(m_worker, &TxWorker::progress, this,
            [this](int index, int total, double toNext, double elapsed) {
                m_burstIndex = index;
                m_burstTotal = total;
                m_secondsToNext = toNext;
                m_elapsed = elapsed;
                emit progressChanged();
            });
    connect(m_worker, &TxWorker::logMessage, this, &HackRfTransmitter::appendLog);
    connect(m_worker, &TxWorker::finished, this, [this](const QString &owner, bool ok) {
#if defined(Q_OS_ANDROID)
        androidusb::setKeepScreenOn(false);
#endif
        m_busy = false;
        m_state = 0;
        m_owner.clear();
        m_burstIndex = 0;
        m_burstTotal = 0;
        m_secondsToNext = 0.0;
        emit stateChanged();
        emit progressChanged();
        emit sessionFinished(owner, ok);
    });

    m_thread.setObjectName(QStringLiteral("HackRF TX"));
    m_thread.start();
}

HackRfTransmitter::~HackRfTransmitter()
{
    QMetaObject::invokeMethod(m_worker, [w = m_worker] { w->shutdown(); }, Qt::BlockingQueuedConnection);
    m_thread.quit();
    m_thread.wait();
    HackRfApi::instance().shutdown();
}

void HackRfTransmitter::setSampleRate(double rate)
{
    if (m_busy || qFuzzyCompare(rate, m_sampleRate))
        return;
    m_sampleRate = rate;
    QSettings().setValue(QStringLiteral("radio/sampleRate"), rate);
    emit settingsChanged();
}

void HackRfTransmitter::setPpm(double ppm)
{
    ppm = std::clamp(ppm, -100.0, 100.0);
    if (m_busy || qFuzzyCompare(ppm + 1000.0, m_ppm + 1000.0))
        return;
    m_ppm = ppm;
    QSettings().setValue(QStringLiteral("radio/ppm"), ppm);
    emit settingsChanged();
}

QStringList HackRfTransmitter::protectedBandsText() const
{
    QStringList out;
    int n = 0;
    const ProtectedBand *b = protectedBands(n);
    for (int i = 0; i < n; ++i)
        out << QStringLiteral("%1 - %2 MHz: %3")
                   .arg(b[i].lowHz / 1e6, 0, 'f', 3)
                   .arg(b[i].highHz / 1e6, 0, 'f', 3)
                   .arg(QString::fromLatin1(b[i].name));
    return out;
}

void HackRfTransmitter::detect()
{
    if (m_detecting)
        return;
    m_detecting = true;
    emit deviceChanged();
    QMetaObject::invokeMethod(m_worker, [w = m_worker] { w->detect(); }, Qt::QueuedConnection);
}

void HackRfTransmitter::stop()
{
    if (!m_busy)
        return;
    QMetaObject::invokeMethod(m_worker, [w = m_worker] { w->stop(); }, Qt::QueuedConnection);
}

void HackRfTransmitter::clearLog()
{
    m_log.clear();
    m_lastError.clear();
    emit logChanged();
}

QString HackRfTransmitter::checkFrequency(double hz) const
{
    return checkTxFrequency(hz);
}

QString HackRfTransmitter::start(const TxRequest &request)
{
    if (m_busy)
        return QStringLiteral("The HackRF is already transmitting (%1)").arg(m_owner);
    const QString guard = checkTxFrequency(static_cast<double>(request.frequencyHz));
    if (!guard.isEmpty()) {
        appendLog(guard, true);
        return guard;
    }
    m_busy = true;
    m_owner = request.owner;
    m_burstIndex = 0;
    m_burstTotal = request.isContinuous() ? 0 : request.burstCount;
    m_secondsToNext = 0.0;
    m_elapsed = 0.0;
    emit stateChanged();
    emit progressChanged();

#if defined(Q_OS_ANDROID)
    // Android suspends background apps: keep the screen on while on air.
    androidusb::setKeepScreenOn(true);
#endif
    TxRequest r = request;
    r.ppm = m_ppm;
    QMetaObject::invokeMethod(m_worker, [w = m_worker, r] { w->start(r); }, Qt::QueuedConnection);
    return {};
}

void HackRfTransmitter::setGain(const QString &owner, int vgaGain, bool ampEnabled)
{
    if (!m_busy || owner != m_owner)
        return;
    QMetaObject::invokeMethod(
        m_worker, [w = m_worker, vgaGain, ampEnabled] { w->setGain(vgaGain, ampEnabled); },
        Qt::QueuedConnection);
}

void HackRfTransmitter::appendLog(const QString &text, bool isError)
{
    const QString line = QStringLiteral("%1  %2%3")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")),
                                  isError ? QStringLiteral("ERROR  ") : QString(), text);
    m_log.append(line);
    while (m_log.size() > 300)
        m_log.removeFirst();
    if (isError)
        m_lastError = text;
    emit logChanged();
}

} // namespace sargen
