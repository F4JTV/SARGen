#!/usr/bin/env bash
# Builds SARGen on Ubuntu 24.04 / Debian with the distribution's Qt 6.
#
#   packaging/linux/build_linux.sh            build (Release) into build-linux/
#   packaging/linux/build_linux.sh --deps     install build dependencies first
#   SARGEN_TESTS=1 packaging/linux/build_linux.sh   also build the test tools
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build-linux}"
JOBS="$(nproc 2>/dev/null || echo 2)"

BUILD_DEPS=(
    build-essential cmake ninja-build pkg-config
    qt6-base-dev qt6-declarative-dev libgl1-mesa-dev libxkbcommon-dev
)
RUNTIME_DEPS=(
    libhackrf0 hackrf
    qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts
    qml6-module-qtquick-window qml6-module-qtquick-templates qml6-module-qtquick-dialogs
    qml6-module-qtcore qml6-module-qtqml-workerscript qml6-module-qt-labs-folderlistmodel
    qt6-qpa-plugins
)

if [[ "${1:-}" == "--deps" ]]; then
    sudo apt-get update
    sudo apt-get install -y "${BUILD_DEPS[@]}" "${RUNTIME_DEPS[@]}"
fi

GENERATOR=()
if command -v ninja >/dev/null 2>&1; then
    GENERATOR=(-G Ninja)
fi

TEST_FLAG=OFF
if [[ "${SARGEN_TESTS:-0}" == "1" ]]; then
    TEST_FLAG=ON
fi

cmake -S "$ROOT" -B "$BUILD" "${GENERATOR[@]}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DSARGEN_BUILD_TESTS="$TEST_FLAG"
cmake --build "$BUILD" -j"$JOBS"

echo
echo "Built: $BUILD/sargen"
echo "Run it with: $BUILD/sargen"
