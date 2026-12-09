// SPDX-License-Identifier: GPL-3.0-or-later
// Test double for libhackrf: emulates the TX streaming model (4 transfers
// in flight, refilled through the callback, cancelled by stop_tx) and
// appends every sample that would really have left the radio to the file
// named by MOCK_HACKRF_OUT. Events are logged to stderr.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#if defined(_WIN32)
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif

namespace {
constexpr int kTransferSize = 262144;
constexpr int kTransfers = 4;

struct Transfer {
    void *device;
    uint8_t *buffer;
    int buffer_length;
    int valid_length;
    void *rx_ctx;
    void *tx_ctx;
};
using Callback = int (*)(Transfer *);

struct Device {
    double sampleRate = 2e6;
    uint64_t freq = 0;
    uint32_t vga = 0;
    uint8_t amp = 0;
    std::atomic<bool> streaming{false};
    std::atomic<bool> stopFlag{false};
    std::thread worker;
    std::FILE *out = nullptr;
};

double now()
{
    using namespace std::chrono;
    static const auto t0 = steady_clock::now();
    return duration<double>(steady_clock::now() - t0).count();
}

void run(Device *d, Callback cb, void *ctx)
{
    std::deque<std::vector<uint8_t>> queue;
    auto fill = [&]() -> bool {
        std::vector<uint8_t> buf(kTransferSize);
        Transfer t{d, buf.data(), kTransferSize, kTransferSize, nullptr, ctx};
        const int r = cb(&t);
        if (r != 0)
            return false;
        buf.resize(static_cast<size_t>(t.valid_length));
        queue.push_back(std::move(buf));
        return true;
    };
    for (int i = 0; i < kTransfers; ++i)
        fill();
    const double period = (kTransferSize / 2) / d->sampleRate;
    double next = now() + period;
    while (!d->stopFlag.load()) {
        const double wait = next - now();
        if (wait > 0)
            std::this_thread::sleep_for(std::chrono::duration<double>(std::min(wait, 0.005)));
        if (now() < next)
            continue;
        next += period;
        if (queue.empty())
            break;
        // Oldest transfer completes: its samples were radiated.
        if (d->out)
            std::fwrite(queue.front().data(), 1, queue.front().size(), d->out);
        queue.pop_front();
        if (!fill())
            break;
    }
    // Remaining transfers are cancelled: never radiated.
    std::fprintf(stderr, "[mock %.3f] stream end, %zu transfer(s) cancelled\n", now(), queue.size());
    d->streaming = false;
}
} // namespace

API int hackrf_init() { return 0; }
API int hackrf_exit() { return 0; }
API const char *hackrf_library_version() { return "mock"; }
API const char *hackrf_library_release() { return "mock-1.0"; }

struct DeviceList {
    char **serial_numbers;
    int *usb_board_ids;
    int *usb_device_index;
    int devicecount;
    void **usb_devices;
    int usb_devicecount;
};
static char kSerial[] = "0000000000000000mock000000001234";
static char *kSerials[] = {kSerial};
static int kBoard[] = {0x6089};
static int kIndex[] = {0};

API DeviceList *hackrf_device_list()
{
    auto *l = new DeviceList{kSerials, kBoard, kIndex, 1, nullptr, 0};
    return l;
}
API void hackrf_device_list_free(DeviceList *l) { delete l; }

API int hackrf_open(void **dev)
{
    auto *d = new Device;
    if (const char *path = std::getenv("MOCK_HACKRF_OUT"))
        d->out = std::fopen(path, "ab");
    *dev = d;
    std::fprintf(stderr, "[mock %.3f] open\n", now());
    return 0;
}
API int hackrf_open_by_serial(const char *, void **dev) { return hackrf_open(dev); }
API int hackrf_close(void *dev)
{
    auto *d = static_cast<Device *>(dev);
    if (d->worker.joinable()) {
        d->stopFlag = true;
        d->worker.join();
    }
    if (d->out)
        std::fclose(d->out);
    delete d;
    std::fprintf(stderr, "[mock %.3f] close\n", now());
    return 0;
}
API int hackrf_start_tx(void *dev, Callback cb, void *ctx)
{
    auto *d = static_cast<Device *>(dev);
    d->stopFlag = false;
    d->streaming = true;
    std::fprintf(stderr, "[mock %.3f] start_tx f=%llu rate=%.0f vga=%u amp=%u\n", now(),
                 static_cast<unsigned long long>(d->freq), d->sampleRate, d->vga, d->amp);
    d->worker = std::thread(run, d, cb, ctx);
    return 0;
}
API int hackrf_stop_tx(void *dev)
{
    auto *d = static_cast<Device *>(dev);
    d->stopFlag = true;
    if (d->worker.joinable())
        d->worker.join();
    std::fprintf(stderr, "[mock %.3f] stop_tx\n", now());
    return 0;
}
API int hackrf_is_streaming(void *dev) { return static_cast<Device *>(dev)->streaming ? 1 : -1004; }
API int hackrf_set_freq(void *dev, uint64_t f) { static_cast<Device *>(dev)->freq = f; return 0; }
API int hackrf_set_sample_rate(void *dev, double r) { static_cast<Device *>(dev)->sampleRate = r; return 0; }
API int hackrf_set_baseband_filter_bandwidth(void *, uint32_t) { return 0; }
API uint32_t hackrf_compute_baseband_filter_bw(uint32_t bw) { return bw < 1750000 ? 1750000 : bw; }
API int hackrf_set_txvga_gain(void *dev, uint32_t g) { static_cast<Device *>(dev)->vga = g; return 0; }
API int hackrf_set_amp_enable(void *dev, uint8_t a) { static_cast<Device *>(dev)->amp = a; return 0; }
API int hackrf_set_antenna_enable(void *, uint8_t) { return 0; }
API int hackrf_board_id_read(void *, uint8_t *v) { *v = 2; return 0; }
API const char *hackrf_board_id_name(int) { return "HackRF One (mock)"; }
API int hackrf_version_string_read(void *, char *v, uint8_t len)
{
    std::snprintf(v, len, "mock-fw");
    return 0;
}
API const char *hackrf_error_name(int) { return "MOCK_ERROR"; }
