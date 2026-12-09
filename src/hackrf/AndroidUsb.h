// SPDX-License-Identifier: GPL-3.0-or-later
// Android only: HackRF access through the Android USB Host API
// (org.sargen.UsbHelper, see android/src). Non-root apps cannot enumerate
// USB devices, so the device is opened in Java and its usbfs file descriptor
// is passed to the patched libhackrf (hackrf_open_by_fd).
#pragma once

#include <QString>

namespace sargen::androidusb {

enum Status : int {
    NoDevice = -1,
    PermissionPending = -2,
    OpenFailed = -3,
};

// usbfs file descriptor (>= 0) or a negative Status. Shows the system USB
// permission dialog when needed.
int openHackRf();
// Closes the Java connection. Call after hackrf_close().
void closeHackRf();
// Model of the attached HackRF, or an empty string.
QString describeHackRf();
// Human-readable text for a negative Status.
QString statusText(int status);
void setKeepScreenOn(bool on);

} // namespace sargen::androidusb
