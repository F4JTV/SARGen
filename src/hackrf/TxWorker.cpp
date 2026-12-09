// SPDX-License-Identifier: GPL-3.0-or-later
#include "TxWorker.h"

#if defined(Q_OS_ANDROID)
#include "AndroidUsb.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstring>

namespace sargen {

namespace {

// Zero-filled buffers served after the end of a burst before stopping.
// libhackrf keeps 4 USB transfers in flight; one callback = one completed
// transfer, so after 4 callbacks the last data buffer has left the PC, and
// the extra buffers cover the firmware FIFO.
constexpr int kTailBuffers = 6;
constexpr double kLeadSeconds = 0.010;
constexpr int kPollMs = 20;

int SARGEN_HACKRF_CALL txCallback(HackRfTransfer *t)
{
    auto *ctx = static_cast<TxCallbackContext *>(t->tx_ctx);
    auto *buf = reinterpret_cast<int8_t *>(t->buffer);
    const size_t len = static_cast<size_t>(t->buffer_length);
    ctx->buffersServed.fetch_add(1, std::memory_order_relaxed);

    switch (ctx->mode.load(std::memory_order_acquire)) {
    case TxCallbackContext::Continuous:
        ctx->generator(buf, len / 2);
        break;
    case TxCallbackContext::Burst: {
        if (ctx->burstDone.load(std::memory_order_relaxed)) {
            std::memset(buf, 0, len);
            ctx->tailBuffers.fetch_add(1, std::memory_order_release);
            break;
        }
        const size_t total = ctx->leadBytes + ctx->burst->size();
        size_t out = 0;
        while (out < len && ctx->position < total) {
            if (ctx->position < ctx->leadBytes) {
                const size_t n = std::min(len - out, ctx->leadBytes - ctx->position);
                std::memset(buf + out, 0, n);
                out += n;
                ctx->position += n;
            } else {
                const size_t off = ctx->position - ctx->leadBytes;
                const size_t n = std::min(len - out, ctx->burst->size() - off);
                std::memcpy(buf + out, ctx->burst->data() + off, n);
                out += n;
                ctx->position += n;
            }
        }
        if (out < len)
            std::memset(buf + out, 0, len - out);
        if (ctx->position >= total)
            ctx->burstDone.store(true, std::memory_order_release);
        break;
    }
    default:
        std::memset(buf, 0, len);
        break;
    }
    t->valid_length = t->buffer_length;
    return 0;
}

} // namespace

TxWorker::TxWorker(QObject *parent) : QObject(parent), m_poll(new QTimer(this))
{
    m_poll->setInterval(kPollMs);
    connect(m_poll, &QTimer::timeout, this, &TxWorker::poll);
}

TxWorker::~TxWorker()
{
    shutdown();
}

void TxWorker::detect()
{
    HackRfApi &api = HackRfApi::instance();
    if (!api.load()) {
        emit libraryStatus(false, api.errorString());
        emit detected(false, QStringLiteral("libhackrf not available"));
        return;
    }
    emit libraryStatus(true, QStringLiteral("%1 (%2)").arg(api.libraryVersion(), api.libraryPath()));

    if (m_active) {
        emit detected(true, QStringLiteral("In use by the current transmission"));
        return;
    }

    QString serial;
    int count = 0;
    QString error;
    hackrf_device *dev = openHackRf(error, &serial, &count);
    if (!dev) {
        emit detected(false, error);
        return;
    }
    uint8_t boardId = 0xFF;
    QString board = QStringLiteral("HackRF");
    if (api.board_id_read(dev, &boardId) == HACKRF_SUCCESS)
        board = QString::fromLatin1(api.board_id_name(boardId));
    char version[256] = {};
    QString fw;
    if (api.version_string_read(dev, version, 255) == HACKRF_SUCCESS)
        fw = QString::fromLatin1(version);
    closeHackRf(dev);

    // Serial numbers are 32 hex digits, the significant part is at the end.
    QString shortSerial = serial;
    while (shortSerial.startsWith(QLatin1Char('0')) && shortSerial.size() > 8)
        shortSerial.remove(0, 1);

    QString info = board;
    if (!fw.isEmpty())
        info += QStringLiteral(" | firmware %1").arg(fw);
    if (!shortSerial.isEmpty())
        info += QStringLiteral(" | S/N %1").arg(shortSerial);
    if (count > 1)
        info += QStringLiteral(" | %1 devices, using the first").arg(count);
    emit detected(true, info);
}

hackrf_device *TxWorker::openHackRf(QString &error, QString *serial, int *count)
{
    HackRfApi &api = HackRfApi::instance();
    hackrf_device *dev = nullptr;
#if defined(Q_OS_ANDROID)
    if (!api.open_by_fd) {
        error = QStringLiteral("This libhackrf has no hackrf_open_by_fd (the patched library is required on Android)");
        return nullptr;
    }
    const int fd = androidusb::openHackRf();
    if (fd < 0) {
        error = androidusb::statusText(fd);
        return nullptr;
    }
    const int r = api.open_by_fd(fd, &dev);
    if (r != HACKRF_SUCCESS) {
        androidusb::closeHackRf();
        error = QStringLiteral("Cannot open HackRF: %1").arg(api.errorName(r));
        return nullptr;
    }
    if (count)
        *count = 1;
    Q_UNUSED(serial)
#else
    HackRfDeviceList *list = api.device_list();
    const int n = list ? list->devicecount : 0;
    if (serial && list && n > 0 && list->serial_numbers && list->serial_numbers[0])
        *serial = QString::fromLatin1(list->serial_numbers[0]);
    if (list)
        api.device_list_free(list);
    if (count)
        *count = n;
    if (n <= 0) {
        error = QStringLiteral("No HackRF connected");
        return nullptr;
    }
    const int r = api.open(&dev);
    if (r != HACKRF_SUCCESS) {
        error = QStringLiteral("HackRF found but cannot be opened: %1").arg(api.errorName(r));
        return nullptr;
    }
#endif
    return dev;
}

void TxWorker::closeHackRf(hackrf_device *dev)
{
    if (!dev)
        return;
    HackRfApi::instance().close(dev);
#if defined(Q_OS_ANDROID)
    // libhackrf does not own the descriptor: release it after hackrf_close().
    androidusb::closeHackRf();
#endif
}

uint64_t TxWorker::correctedFrequency() const
{
    // A reference that runs ppm high multiplies every synthesised frequency
    // by (1 + ppm*1e-6); ask for less so the output lands on target.
    const double f = static_cast<double>(m_req.frequencyHz) / (1.0 + m_req.ppm * 1e-6);
    return static_cast<uint64_t>(std::llround(f));
}

bool TxWorker::applyConfig(QString &error)
{
    HackRfApi &api = HackRfApi::instance();
    int r = api.set_sample_rate(m_dev, m_req.sampleRate);
    if (r == HACKRF_SUCCESS) {
        const uint32_t bw = api.compute_baseband_filter_bw(static_cast<uint32_t>(m_req.sampleRate * 0.75));
        r = api.set_baseband_filter_bandwidth(m_dev, bw);
    }
    if (r == HACKRF_SUCCESS)
        r = api.set_freq(m_dev, correctedFrequency());
    if (r == HACKRF_SUCCESS)
        r = api.set_txvga_gain(m_dev, static_cast<uint32_t>(std::clamp(m_req.vgaGain, 0, 47)));
    if (r == HACKRF_SUCCESS)
        r = api.set_amp_enable(m_dev, m_req.ampEnabled ? 1 : 0);
    if (r == HACKRF_SUCCESS)
        r = api.set_antenna_enable(m_dev, 0); // never power the antenna port
    if (r != HACKRF_SUCCESS) {
        error = QStringLiteral("HackRF configuration failed: %1").arg(api.errorName(r));
        return false;
    }
    return true;
}

bool TxWorker::openAndConfigure(QString &error)
{
    HackRfApi &api = HackRfApi::instance();
    if (!api.load()) {
        error = api.errorString();
        emit libraryStatus(false, error);
        return false;
    }
    if (!m_dev) {
        m_dev = openHackRf(error);
        if (!m_dev)
            return false;
    }
    return applyConfig(error);
}

void TxWorker::start(const TxRequest &request)
{
    if (m_active) {
        emit logMessage(QStringLiteral("Transmitter busy (%1)").arg(m_req.owner), true);
        emit finished(request.owner, false);
        return;
    }
    const QString guard = checkTxFrequency(static_cast<double>(request.frequencyHz));
    if (!guard.isEmpty()) {
        emit logMessage(guard, true);
        emit finished(request.owner, false);
        return;
    }
    if (!request.isContinuous() && (!request.burst || request.burst->empty())) {
        emit logMessage(QStringLiteral("Nothing to transmit"), true);
        emit finished(request.owner, false);
        return;
    }

    m_req = request;
    QString error;
    if (!openAndConfigure(error)) {
        closeDevice();
        emit logMessage(error, true);
        emit finished(request.owner, false);
        return;
    }

    m_active = true;
    m_burstIndex = 0;
    m_sessionClock.start();
    m_lastProgressMs = -1000;

    if (m_req.isContinuous()) {
        m_ctx.generator = m_req.continuousSource;
        m_ctx.mode.store(TxCallbackContext::Continuous, std::memory_order_release);
        const int r = HackRfApi::instance().start_tx(m_dev, &txCallback, &m_ctx);
        if (r != HACKRF_SUCCESS) {
            endSession(false, QStringLiteral("hackrf_start_tx failed: %1").arg(HackRfApi::instance().errorName(r)));
            return;
        }
        m_streaming = true;
        m_state = OnAir;
        emit stateChanged(m_state, m_req.owner);
        emit logMessage(QStringLiteral("%1: on air, %2 MHz, VGA %3 dB, amp %4")
                            .arg(m_req.label)
                            .arg(static_cast<double>(m_req.frequencyHz) / 1e6, 0, 'f', 6)
                            .arg(m_req.vgaGain)
                            .arg(m_req.ampEnabled ? QStringLiteral("on") : QStringLiteral("off")),
                        false);
    } else {
        if (!startBurst())
            return;
    }
    m_poll->start();
}

bool TxWorker::startBurst()
{
    HackRfApi &api = HackRfApi::instance();
    QString error;
    if (m_burstIndex > 0 && !applyConfig(error)) {
        endSession(false, error);
        return false;
    }
    m_ctx.mode.store(TxCallbackContext::Zeros, std::memory_order_release);
    m_ctx.burst = m_req.burst.get();
    m_ctx.leadBytes = static_cast<size_t>(kLeadSeconds * m_req.sampleRate) * 2;
    m_ctx.position = 0;
    m_ctx.burstDone.store(false);
    m_ctx.tailBuffers.store(0);
    m_ctx.mode.store(TxCallbackContext::Burst, std::memory_order_release);

    const int r = api.start_tx(m_dev, &txCallback, &m_ctx);
    if (r != HACKRF_SUCCESS) {
        endSession(false, QStringLiteral("hackrf_start_tx failed: %1").arg(api.errorName(r)));
        return false;
    }
    m_streaming = true;
    ++m_burstIndex;
    m_lastBurstStartMs = m_sessionClock.elapsed();
    m_state = OnAir;
    emit stateChanged(m_state, m_req.owner);
    const QString total = m_req.burstCount > 0 ? QString::number(m_req.burstCount) : QStringLiteral("inf");
    emit logMessage(QStringLiteral("%1: burst %2/%3 on %4 MHz")
                        .arg(m_req.label)
                        .arg(m_burstIndex)
                        .arg(total)
                        .arg(static_cast<double>(m_req.frequencyHz) / 1e6, 0, 'f', 6),
                    false);
    emit progress(m_burstIndex, m_req.burstCount, 0.0, m_sessionClock.elapsed() / 1000.0);
    return true;
}

void TxWorker::stopStream()
{
    // Switch the callback to silence first so it no longer touches the
    // generator or burst buffer, then stop the stream (which waits for the
    // in-flight transfers on current libhackrf releases).
    m_ctx.mode.store(TxCallbackContext::Zeros, std::memory_order_release);
    if (m_dev && m_streaming) {
        HackRfApi::instance().stop_tx(m_dev);
        HackRfApi::instance().set_amp_enable(m_dev, 0);
    }
    m_streaming = false;
}

void TxWorker::closeDevice()
{
    closeHackRf(m_dev);
    m_dev = nullptr;
}

void TxWorker::endSession(bool ok, const QString &reason)
{
    m_poll->stop();
    stopStream();
    closeDevice();
    const bool wasActive = m_active;
    m_active = false;
    m_state = Idle;
    m_ctx.generator = nullptr;
    m_ctx.burst = nullptr;
    const QString owner = m_req.owner;
    m_req = TxRequest();
    if (!reason.isEmpty())
        emit logMessage(reason, !ok);
    emit stateChanged(m_state, QString());
    if (wasActive || !ok)
        emit finished(owner, ok);
}

void TxWorker::stop()
{
    if (!m_active)
        return;
    endSession(true, QStringLiteral("%1: stopped").arg(m_req.label));
}

void TxWorker::setGain(int vgaGain, bool ampEnabled)
{
    if (!m_active)
        return;
    m_req.vgaGain = vgaGain;
    m_req.ampEnabled = ampEnabled;
    if (m_dev) {
        HackRfApi &api = HackRfApi::instance();
        api.set_txvga_gain(m_dev, static_cast<uint32_t>(std::clamp(vgaGain, 0, 47)));
        // Keep the amplifier off while waiting between bursts.
        if (m_streaming)
            api.set_amp_enable(m_dev, ampEnabled ? 1 : 0);
    }
}

void TxWorker::poll()
{
    if (!m_active)
        return;
    HackRfApi &api = HackRfApi::instance();
    const qint64 now = m_sessionClock.elapsed();

    if (m_streaming && api.is_streaming(m_dev) != HACKRF_TRUE) {
        endSession(false, QStringLiteral("%1: HackRF stopped streaming (disconnected?)").arg(m_req.label));
        return;
    }

    if (m_req.isContinuous()) {
        if (m_req.maxDurationSec > 0.0 && now >= static_cast<qint64>(m_req.maxDurationSec * 1000.0)) {
            endSession(true, QStringLiteral("%1: auto-stop after %2 min")
                                 .arg(m_req.label)
                                 .arg(m_req.maxDurationSec / 60.0, 0, 'f', 1));
            return;
        }
        if (now - m_lastProgressMs >= 250) {
            m_lastProgressMs = now;
            const double remaining = m_req.maxDurationSec > 0.0 ? m_req.maxDurationSec - now / 1000.0 : 0.0;
            emit progress(0, 0, remaining, now / 1000.0);
        }
        return;
    }

    if (m_state == OnAir) {
        if (m_ctx.burstDone.load(std::memory_order_acquire)
            && m_ctx.tailBuffers.load(std::memory_order_acquire) >= kTailBuffers) {
            stopStream();
            if (m_req.burstCount > 0 && m_burstIndex >= m_req.burstCount) {
                endSession(true, QStringLiteral("%1: done (%2 burst%3)")
                                     .arg(m_req.label)
                                     .arg(m_burstIndex)
                                     .arg(m_burstIndex > 1 ? QStringLiteral("s") : QString()));
                return;
            }
            double interval = m_req.intervalSec;
            if (m_req.jitterSec > 0.0) {
                std::uniform_real_distribution<double> d(-m_req.jitterSec, m_req.jitterSec);
                interval += d(m_rng);
            }
            const double burstSec = static_cast<double>(m_req.burst->size() / 2) / m_req.sampleRate;
            interval = std::max(interval, burstSec + 1.0);
            m_nextBurstAtMs = m_lastBurstStartMs + static_cast<qint64>(interval * 1000.0);
            m_state = Waiting;
            emit stateChanged(m_state, m_req.owner);
        }
        return;
    }

    if (m_state == Waiting) {
        if (now >= m_nextBurstAtMs) {
            startBurst();
            return;
        }
        if (now - m_lastProgressMs >= 200) {
            m_lastProgressMs = now;
            emit progress(m_burstIndex, m_req.burstCount, (m_nextBurstAtMs - now) / 1000.0, now / 1000.0);
        }
    }
}

void TxWorker::shutdown()
{
    if (m_active)
        endSession(true, QString());
    m_poll->stop();
    closeDevice();
}

} // namespace sargen
