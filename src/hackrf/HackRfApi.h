// SPDX-License-Identifier: GPL-3.0-or-later
// Runtime binding to libhackrf (hackrf.dll / libhackrf.so.0 / libhackrf.dylib).
// The library is loaded with QLibrary so SARGen builds without the HackRF SDK
// and still starts (with transmission disabled) when the library is missing.
#pragma once

#include <QLibrary>
#include <QString>

#include <cstdint>
#include <type_traits>

#if defined(_WIN32)
#define SARGEN_HACKRF_CALL __cdecl
#else
#define SARGEN_HACKRF_CALL
#endif

namespace sargen {

// Mirrors of the public libhackrf ABI (stable since 2017.02).
struct hackrf_device;

struct HackRfTransfer {
    hackrf_device *device;
    uint8_t *buffer;
    int buffer_length;
    int valid_length;
    void *rx_ctx;
    void *tx_ctx;
};

struct HackRfDeviceList {
    char **serial_numbers;
    int *usb_board_ids;
    int *usb_device_index;
    int devicecount;
    void **usb_devices;
    int usb_devicecount;
};

enum HackRfResult : int {
    HACKRF_SUCCESS = 0,
    HACKRF_TRUE = 1,
};

using HackRfSampleCallback = int(SARGEN_HACKRF_CALL *)(HackRfTransfer *);

class HackRfApi
{
public:
    static HackRfApi &instance();

    // Loads the library and calls hackrf_init(). Safe to call repeatedly.
    bool load();
    bool isLoaded() const { return m_loaded; }
    QString errorString() const { return m_error; }
    QString libraryPath() const { return m_libraryPath; }
    QString libraryVersion() const;
    QString errorName(int code) const;

    void shutdown();

    // Function table
    int(SARGEN_HACKRF_CALL *init)() = nullptr;
    int(SARGEN_HACKRF_CALL *exit)() = nullptr;
    HackRfDeviceList *(SARGEN_HACKRF_CALL *device_list)() = nullptr;
    void(SARGEN_HACKRF_CALL *device_list_free)(HackRfDeviceList *) = nullptr;
    int(SARGEN_HACKRF_CALL *open)(hackrf_device **) = nullptr;
    int(SARGEN_HACKRF_CALL *open_by_serial)(const char *, hackrf_device **) = nullptr;
    int(SARGEN_HACKRF_CALL *close)(hackrf_device *) = nullptr;
    int(SARGEN_HACKRF_CALL *start_tx)(hackrf_device *, HackRfSampleCallback, void *) = nullptr;
    int(SARGEN_HACKRF_CALL *stop_tx)(hackrf_device *) = nullptr;
    int(SARGEN_HACKRF_CALL *is_streaming)(hackrf_device *) = nullptr;
    int(SARGEN_HACKRF_CALL *set_freq)(hackrf_device *, uint64_t) = nullptr;
    int(SARGEN_HACKRF_CALL *set_sample_rate)(hackrf_device *, double) = nullptr;
    int(SARGEN_HACKRF_CALL *set_baseband_filter_bandwidth)(hackrf_device *, uint32_t) = nullptr;
    uint32_t(SARGEN_HACKRF_CALL *compute_baseband_filter_bw)(uint32_t) = nullptr;
    int(SARGEN_HACKRF_CALL *set_txvga_gain)(hackrf_device *, uint32_t) = nullptr;
    int(SARGEN_HACKRF_CALL *set_amp_enable)(hackrf_device *, uint8_t) = nullptr;
    int(SARGEN_HACKRF_CALL *set_antenna_enable)(hackrf_device *, uint8_t) = nullptr;
    int(SARGEN_HACKRF_CALL *board_id_read)(hackrf_device *, uint8_t *) = nullptr;
    const char *(SARGEN_HACKRF_CALL *board_id_name)(int) = nullptr;
    int(SARGEN_HACKRF_CALL *version_string_read)(hackrf_device *, char *, uint8_t) = nullptr;
    const char *(SARGEN_HACKRF_CALL *error_name)(int) = nullptr;
    // Optional (absent from older releases)
    const char *(SARGEN_HACKRF_CALL *library_version)() = nullptr;
    const char *(SARGEN_HACKRF_CALL *library_release)() = nullptr;
    // SARGen patch, required on Android (third_party/libhackrf)
    int(SARGEN_HACKRF_CALL *open_by_fd)(int, hackrf_device **) = nullptr;

private:
    HackRfApi() = default;
    bool resolveAll();

    QLibrary m_lib;
    bool m_loaded = false;
    bool m_initialised = false;
    QString m_error;
    QString m_libraryPath;
};

} // namespace sargen
