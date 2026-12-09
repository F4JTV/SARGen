#!/usr/bin/env bash
# Builds SARGen and packages it as a .deb (Ubuntu 24.04, Debian 12/13,
# Raspberry Pi OS). The package is written to dist/.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build-linux}"
DIST="$ROOT/dist"

VERSION="$(sed -n 's/^[[:space:]]*VERSION[[:space:]]\+\([0-9.]\+\).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
ARCH="$(dpkg --print-architecture)"
PKG="sargen_${VERSION}_${ARCH}"
STAGE="$BUILD/deb/$PKG"

BUILD_DIR="$BUILD" "$ROOT/packaging/linux/build_linux.sh"

rm -rf "$STAGE"
DESTDIR="$STAGE" cmake --install "$BUILD" --strip

# Shared-library dependencies of the binary, as computed by dpkg.
SHLIBS=""
if command -v dpkg-shlibdeps >/dev/null 2>&1; then
    TMP="$(mktemp -d)"
    mkdir -p "$TMP/debian"
    printf 'Source: sargen\n\nPackage: sargen\nArchitecture: any\n' > "$TMP/debian/control"
    SHLIBS="$(cd "$TMP" && dpkg-shlibdeps -O "$STAGE/usr/bin/sargen" 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
    rm -rf "$TMP"
fi
if [[ -z "$SHLIBS" ]]; then
    SHLIBS="libqt6core6t64 | libqt6core6, libqt6gui6t64 | libqt6gui6, libqt6qml6, libqt6quick6, libqt6quickcontrols2-6"
fi

# Loaded at run time, so dpkg-shlibdeps cannot see them.
EXTRA="libhackrf0, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, \
qml6-module-qtquick-window, qml6-module-qtquick-templates, qml6-module-qtquick-dialogs, \
qml6-module-qtcore, qml6-module-qtqml-workerscript, qml6-module-qt-labs-folderlistmodel, qt6-qpa-plugins"

SIZE_KB="$(du -sk "$STAGE" | cut -f1)"
mkdir -p "$STAGE/DEBIAN" "$STAGE/usr/share/doc/sargen"
cat > "$STAGE/DEBIAN/control" <<EOF
Package: sargen
Version: $VERSION
Section: hamradio
Priority: optional
Architecture: $ARCH
Installed-Size: $SIZE_KB
Depends: $SHLIBS, $EXTRA
Recommends: hackrf
Maintainer: SARGen contributors <sargen@localhost>
Description: Search and rescue exercise signal generator for HackRF
 Generates training signals with a HackRF One:
  - 121.5 MHz-style AM homing beacon (downward swept tone),
  - POCSAG pager messages at 512/1200/2400 baud,
  - Cospas-Sarsat 406 MHz first-generation beacon bursts.
 Transmission on 121.5, 243 and 406 MHz is blocked.
EOF

cat > "$STAGE/usr/share/doc/sargen/copyright" <<EOF
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: SARGen

Files: *
Copyright: SARGen contributors
License: GPL-3.0-or-later
 On Debian systems the full text is in /usr/share/common-licenses/GPL-3.
EOF

mkdir -p "$DIST"
dpkg-deb --build --root-owner-group "$STAGE" "$DIST/$PKG.deb"
echo
echo "Package: $DIST/$PKG.deb"
echo "Install: sudo apt install $DIST/$PKG.deb"
