# SARGen

**Search and rescue exercise signal generator for HackRF One.**

SARGen is a C++17 / Qt 6 / QML application for Windows, Linux and Android.
It synthesises three kinds of training signals and transmits them with a
HackRF One. No GNU Radio, no audio files: every waveform is generated directly at the
HackRF sample rate.

| Generator | Signal | Default exercise frequency |
|---|---|---|
| **121.5 MHz beacon** | AM carrier, downward swept audio tone (ELT/EPIRB/PLB homing signal), continuous | 121.375 MHz |
| **POCSAG pager** | ITU-R M.584 paging, 2-FSK ±4.5 kHz, 512 / 1200 / 2400 baud | 173.5125 MHz |
| **406 MHz EPIRB** | Cospas-Sarsat first-generation long message, 400 bit/s Biphase-L, FM or PM | 433.025 MHz |

![406 MHz EPIRB page](docs/screenshots/epirb.png)

<img src="docs/screenshots/phone-beacon.png" width="270" alt="Beacon page on a phone"> <img src="docs/screenshots/phone-epirb.png" width="270" alt="406 page on a phone"> <img src="docs/screenshots/phone-epirb-light.png" width="270" alt="406 page on a phone, light theme">

> **Safety and regulations.** These signals imitate distress beacons. Use them
> only on frequencies and at power levels you are authorised to use, behind a
> band-pass filter (the HackRF's harmonics and DAC images are strong), and
> preferably into a dummy load or through an attenuator. Warn the authorities
> and the receiving teams before any exercise. SARGen refuses to transmit on
> 121.45–121.55 MHz, 242.95–243.05 MHz and 405.95–406.15 MHz (plus a 25 kHz
> margin for the occupied bandwidth). This lock cannot be disabled from the UI.

---

## Generators

### 121.5 MHz homing beacon

* AM (A3X) with an envelope normalised to full scale: the depth can be set up
  to 100 % with no overmodulation or clipping.
* The swept tone is computed sample by sample at the HackRF rate with
  continuous audio phase. Parameter changes are applied **live** while
  transmitting.
* Presets:
  * *Recorded beacon siren*: 1700 → 860 Hz, 2.42 sweeps/s, exponential
    (RC-discharge) law with a 0.185 s time constant. This reproduces the
    classic recorded distress-beacon siren.
  * *ICAO linear sweep*: 1600 → 600 Hz, 3 sweeps/s, linear. This stays inside
    the ICAO Annex 10 limits (downward sweep of at least 700 Hz between 1600
    and 300 Hz, 2–4 sweeps/s, depth ≥ 0.85).
* An optional auto-stop (minutes) ends long exercises automatically.
* The page shows whether the current settings meet the ICAO limits.

### POCSAG

* 576-bit preamble, batches of a sync word (`0x7CD215D8`) followed by 16
  codewords, BCH(31,21) and even parity, and idle codewords (`0x7A89C197`).
* The address codeword is placed in the frame given by `RIC mod 8`. Messages
  may span several batches and are always terminated by an idle codeword.
* Alphanumeric (7-bit, LSB first), numeric (BCD: `0-9 space - U * [ ] ( )`)
  and tone-only pages, with function bits 0–3.
* Character sets:
  * **ASCII**: accents are removed (`é` → `e`).
  * **French ISO 646-FR**: `à é è ù ç ° § £ µ ¨` are sent with the national
    variant codes used by French alphanumeric pagers (decode with
    `multimon-ng -C FR`).
* Standard polarity: bit 1 is sent on the lower frequency. An *Inverted*
  option is available for non-standard networks.
* A message can be repeated N times at a fixed interval, or until stopped.

### 406 MHz EPIRB (Cospas-Sarsat, first generation)

* Long message (144 bits) with Standard Location protocols: EPIRB-MMSI,
  EPIRB/PLB/ELT serial, ELT 24-bit aircraft address, ship security and
  standard test.
* The frame contains:
  * 15-bit bit sync and a normal or self-test frame sync;
  * PDF-1 (country, protocol, 24-bit identification, coarse position at a
    15-minute resolution) protected by BCH-1 (82,61);
  * PDF-2 (position offset at a 4-second resolution, position source,
    121.5 MHz homing flag) protected by BCH-2 (38,26).
* Positions are accepted as DMS (`43°45'12.5"N`, `43 45 12.5 N`), DM
  (`43°45.208'N`) or decimal degrees (`43.7535`, `-7.425`). The page shows
  the position a decoder will display and its distance from the input.
* Burst: 160 ms of unmodulated carrier, then 144 bits at 400 bit/s Biphase-L
  (520 ms in total). The transitions are shaped with a 150 µs raised cosine.
* Modulation:
  * **FM Biphase-L**: the Biphase-L waveform is placed on the frequency
    deviation (2 kHz by default). An NFM discriminator then outputs the
    square wave directly, which suits decoders fed with NFM audio (dec406).
  * **PM ±1.1 rad**: phase modulation as specified in C/S T.001 and radiated
    by real beacons. Use it for IQ decoders and 406 receivers.
* Burst schedule: set the interval (start to start), the burst count (0 =
  until stopped) and an optional ±5 % random jitter. A real beacon transmits
  every 50 s ± 2.5 s.
* The page shows the 30-hex-digit message, a colour bit map of the frame, a
  decoded field table and the baseband waveform.

### Exports

Each generator can export its signal without a radio, for decoder tests:

| | WAV (demodulated audio) | IQ (HackRF `cs8`) |
|---|---|---|
| 121.5 beacon | 10 s siren, 48 kHz | 5 s of AM IQ |
| POCSAG | NFM discriminator audio, 22.05 kHz | one transmission |
| 406 | 3 Biphase-L bursts, 48 kHz | one burst |

The IQ files are interleaved signed 8-bit at the selected sample rate:

```bash
hackrf_transfer -t beacon406.cs8 -f 433025000 -s 2000000 -x 30
```

A POCSAG WAV can be checked with multimon-ng (strip the 44-byte header):

```bash
tail -c +45 pocsag_60540.wav > p.raw
multimon-ng -a POCSAG1200 -t raw p.raw            # add -C FR for the French charset
```

---

## Using the HackRF

* **TX VGA gain** goes from 0 to 47 dB. The **RF amplifier** adds about
  14 dB. Gain changes are applied live.
* **Sample rate** (Device & settings) can be 2, 4, 8 or 10 MS/s. 2 MS/s is
  enough for all three generators.
* **Frequency correction (ppm)**: without a TCXO a HackRF can be 10–20 ppm
  off, which is 4–9 kHz at 433 MHz. Measure the error once and enter it; the
  tuned frequency is then corrected.
* **Theme**: dark or light, or follow the system colour scheme (Qt 6.5+),
  in Device & settings → Appearance.
* Only one generator transmits at a time. **STOP ALL** in the header stops
  any transmission immediately.
* Between bursts the HackRF is fully stopped (no carrier, amplifier off).
  Every burst is padded so that it is never truncated by USB buffering.

---

## Building

SARGen needs **Qt 6.4 or newer** (Core, Gui, Qml, Quick, QuickControls2) and
CMake 3.16+. **libhackrf is not a build dependency**: it is loaded at run
time, so SARGen always starts. Without the library, transmission is disabled
but the exports still work.

### Linux (Ubuntu 24.04, Debian, Raspberry Pi OS)

```bash
packaging/linux/build_linux.sh --deps   # first time: installs build + runtime packages
packaging/linux/build_linux.sh          # builds build-linux/sargen
packaging/linux/make_deb.sh             # builds dist/sargen_<version>_<arch>.deb
```

The `.deb` depends on `libhackrf0` and the Qt QML modules it uses. Install the
`hackrf` package too: it provides the udev rule that lets a normal user open
the device. Unplug and replug the HackRF afterwards.

### Linux AppImage (any distribution)

A single file that bundles Qt, libhackrf and libusb, with no package to
install:

```bash
packaging/linux/make_appimage.sh        # -> dist/SARGen-<version>-x86_64.AppImage
chmod +x dist/SARGen-*.AppImage && dist/SARGen-*.AppImage
```

The script needs **Docker or Podman**. An AppImage only runs on systems whose
glibc is at least as recent as the one it was built against. The build
therefore runs in a container based on an old distribution, created on the
first run and reused afterwards:

| Architecture | Container | Qt | Runs on |
|---|---|---|---|
| x86_64 | AlmaLinux 8 | 6.8 LTS (official binaries) | glibc 2.28+: Debian 10+, Ubuntu 20.04+, RHEL/Alma/Rocky 8+, Fedora, openSUSE Leap 15.3+, Arch, Mint… |
| aarch64 | Debian 12 | 6.4 (Debian) | glibc 2.36+: Raspberry Pi OS Bookworm, Debian 12+, Ubuntu 22.10+ |

The script prints the glibc version the AppImage actually requires at the end.
On systems without FUSE (some containers, minimal installs), start the
AppImage with `--appimage-extract-and-run`.
Useful options (`--help` lists them all):

* `--native` builds with the Qt and compiler of the current machine
  (Ubuntu 24.04: `qt6-declarative-dev-tools` and the QML module packages
  listed by the script). It is faster, but the AppImage only runs on systems
  as recent as the build machine.
* `--arch aarch64` builds the ARM version on an x86_64 PC. This needs
  `qemu-user-static` and is slow; building on a Raspberry Pi 4/5 is quicker.
* `--qt-version 6.9.x` uses another Qt for the x86_64 image.

libhackrf and libusb are built from `third_party/` (the same sources as the
Android build). libusb is built without libudev, so it has no dependencies
beyond glibc. Only the Qt **xcb** platform plugin is bundled: on Wayland
desktops SARGen runs through XWayland.

A normal user can only open the HackRF if udev grants access. The `hackrf`
or `libhackrf0` package of most distributions installs such a rule. Without
it, install the rule shipped with SARGen:

```bash
sudo cp packaging/linux/52-sargen-hackrf.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
```

Then unplug and replug the HackRF.

### Windows (x64, Visual Studio 2022)

1. Install Qt 6.5+ for **MSVC 2022 64-bit**, Visual Studio 2022 (C++ workload)
   and [Inno Setup 6.3+](https://jrsoftware.org/isinfo.php).
2. Get the HackRF runtime: `hackrf.dll`, `libusb-1.0.dll` and
   `pthreadVC2.dll`/`pthreadVC3.dll`. They are available from radioconda
   (`Library\bin`) or an SDR++ Windows build, for example.
3. From the **x64 Native Tools Command Prompt for VS 2022**:

   ```bat
   set QTDIR=C:\Qt\6.8.3\msvc2022_64
   set HACKRF_DIR=C:\path\to\hackrf\dlls
   packaging\windows\build_windows.bat
   ```

   The script builds the app, runs `windeployqt`, copies the HackRF DLLs and
   produces `dist\SARGen-<version>-setup.exe` and a portable zip.

If Windows does not see the HackRF, install the WinUSB driver with
[Zadig](https://zadig.akeo.ie/).

### Android (arm64, Qt 6.8+)

On Android, non-root apps cannot enumerate USB devices. SARGen therefore
finds and opens the HackRF through the Android USB Host API (Java,
`android/src`). It then passes the usbfs file descriptor to a patched
libhackrf that adds `hackrf_open_by_fd` (`third_party/libhackrf`, see its
README). libusb 1.0.30 is fetched from GitHub at configure time, and both
libraries are built and packaged in the APK.

Requirements: Qt for Android (arm64-v8a) **and** the matching desktop Qt
(`gcc_64`) from the Qt online installer, the Android SDK (platform 34), the
NDK version required by your Qt release, JDK 17 and Ninja.

```bash
export QT_ANDROID=~/Qt/6.8.3/android_arm64_v8a
export ANDROID_SDK_ROOT=~/Android/Sdk
packaging/android/build_android.sh      # -> dist/SARGen-<version>-android-arm64-v8a.apk
adb install -r dist/SARGen-*-android-arm64-v8a.apk
```

Without `QT_ANDROID_KEYSTORE_*` variables the APK is signed with the Android
debug key, so it can be installed directly. With Qt 6.9+, the app name and
icon are taken from `QT_ANDROID_APP_NAME` / `QT_ANDROID_APP_ICON`.

Using it:

* Connect the HackRF with a USB OTG adapter and accept the USB permission
  dialog (Device & settings → Detect, or simply start a transmission).
* Phones often cannot power a transmitting HackRF, especially with the RF
  amplifier on. Use a powered OTG hub or a Y cable.
* Android suspends background apps. The screen is kept on while
  transmitting; keep SARGen in the foreground during a session.
* On narrow screens the interface switches to a single column with a
  navigation drawer. The transmit bar stays at the bottom.

---

## Tests

Configure with `-DSARGEN_BUILD_TESTS=ON` to build:

* `sargen_dsp_tool`: command-line front end of the DSP core (no Qt). It
  writes WAV/IQ files for external decoders and prints 406 frames field by
  field.
* `txtest/sargen_tx_harness` with a **mock libhackrf** (`txtest/libhackrf.so.0`).
  The mock emulates the real streaming model (4 USB transfers in flight,
  cancelled on stop) and writes everything that would have been radiated to
  `$MOCK_HACKRF_OUT`:

  ```bash
  cd build/txtest
  MOCK_HACKRF_OUT=$PWD/pocsag.cs8 ./sargen_tx_harness pocsag   # 2 pages, FR charset
  MOCK_HACKRF_OUT=$PWD/e406.cs8   ./sargen_tx_harness epirb pm # 3 bursts, 2.5 s apart
  ./sargen_tx_harness guard                                     # protected-band refusal
  ```

The following checks were run during development:

* **POCSAG.** multimon-ng decodes the generated audio at 512, 1200 and 2400
  baud (alpha, numeric and tone-only). It also decodes the IQ after FM
  demodulation with noise and a 300 Hz offset. With the French charset,
  multimon-ng `-C FR` shows the accented text.
* **406.** The frames are bit-identical to an independent Python
  implementation of the same encoder. Both BCH codes verify. All 144 bits
  are recovered from the FM (±2000 Hz) and PM (±1.1 rad) IQ of every
  radiated burst, and each burst lasts exactly 520 ms.
* **121.5.** A curve fitted to the generated sweep gives the same constants
  as the reference siren recording: period 0.413 s, time constant 0.185 s.
  The AM depth is 0.90, and harmonics are below −40 dBc.

---

## Project layout

```
src/dsp/          signal generation (plain C++17, no Qt)
src/hackrf/       runtime libhackrf binding, TX worker thread, frequency guard,
                  Android USB bridge (JNI)
src/app/          QML-facing modules (beacon, POCSAG, 406) and plot item
qml/SARGenUi/     QML user interface (static QML module, wide and compact layouts)
android/          Android package sources: USB helper (Java), launcher icons
third_party/      libusb build and patched libhackrf (Android, Linux AppImage)
packaging/        Linux build/.deb/AppImage, Windows build/Inno Setup, Android APK scripts
tests/            DSP tool, mock libhackrf, headless TX harness
```

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
