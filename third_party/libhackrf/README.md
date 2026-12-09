# libhackrf (patched for Android)

`hackrf.c` and `hackrf.h` come from
[greatscottgadgets/hackrf](https://github.com/greatscottgadgets/hackrf),
tag `v2026.01.3`, directory `host/libhackrf/src`. They are distributed under
the BSD 3-clause license reproduced at the top of each file.

They are used by the Android build and by the Linux AppImage
(`-DSARGEN_BUNDLE_HACKRF=ON`, see `packaging/linux/make_appimage.sh`). The
other desktop builds use the system libhackrf (or `hackrf.dll` on Windows).
On desktop Linux `hackrf_open_by_fd` is compiled but unused, and the
device-discovery change below is Android only.

For the AppImage, libusb is built with `../libusb-linux/config.h`: the
equivalent of `./configure --disable-udev` on glibc. Devices are then found
through sysfs and hotplug events arrive over netlink, so the library needs
nothing but glibc.

## Changes

See `sargen-android.patch`:

* `hackrf_open_by_fd(int fd, hackrf_device **device)` opens a HackRF from an
  already opened usbfs file descriptor (`libusb_wrap_sys_device`). On Android
  this descriptor comes from `UsbDeviceConnection.getFileDescriptor()`. A
  similar function has been proposed upstream (pull request #1150).
* On Android, `hackrf_init()` sets `LIBUSB_OPTION_NO_DEVICE_DISCOVERY`,
  because non-root apps cannot enumerate USB devices.
