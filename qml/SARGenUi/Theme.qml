pragma Singleton
import QtQuick

QtObject {
    // Surfaces
    readonly property color background: "#0e1116"
    readonly property color surface: "#151a21"
    readonly property color surfaceRaised: "#1b222b"
    readonly property color field: "#0f1318"
    readonly property color border: "#273140"
    readonly property color borderStrong: "#36424f"

    // Text
    readonly property color text: "#e6ebf1"
    readonly property color textDim: "#8d99a8"
    readonly property color textFaint: "#5d6876"

    // Signal colours
    readonly property color accent: "#ff7a1a"      // SAR orange
    readonly property color accentSoft: "#3a2414"
    readonly property color onAir: "#ff3b30"
    readonly property color onAirSoft: "#3d1512"
    readonly property color ok: "#3fb96a"
    readonly property color warn: "#e3a72f"
    readonly property color info: "#5aa8ff"

    // Frame/codeword groups
    readonly property color groupSync: "#6b7684"
    readonly property color groupData: "#5aa8ff"
    readonly property color groupData2: "#3fb96a"
    readonly property color groupParity: "#b58cff"
    readonly property color groupAddress: "#ff7a1a"
    readonly property color groupIdle: "#2a323d"

    // Typography
    readonly property string mono: Qt.platform.os === "windows" ? "Consolas"
                                   : Qt.platform.os === "osx" ? "Menlo" : "DejaVu Sans Mono"
    readonly property int fontSmall: 11
    readonly property int fontBody: 13
    readonly property int fontTitle: 17
    readonly property int fontDisplay: 30

    // Metrics
    readonly property int radius: 6
    readonly property int gap: 12
    readonly property int pad: 16
}
