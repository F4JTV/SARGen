import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// Bottom transmit bar shared by all generators: frequency, HackRF gain,
// action buttons (supplied by the page) and live status.
Rectangle {
    id: root

    required property QtObject module
    default property alias actions: actionRow.data

    readonly property bool mine: root.module.active
    readonly property bool busyElsewhere: Radio.busy && !root.mine
    readonly property var ownerNames: ({
        "beacon": qsTr("121.5 beacon"),
        "pocsag": qsTr("POCSAG"),
        "epirb": qsTr("406 EPIRB")
    })
    readonly property bool canTransmit: !Radio.busy && Radio.libraryLoaded
                                        && root.module.frequencyError.length === 0
    readonly property string statusText: {
        if (root.mine && Radio.onAir) {
            if (Radio.burstTotal !== 0 || Radio.burstIndex > 0)
                return Radio.burstTotal > 0 ? qsTr("Transmitting burst %1 of %2").arg(Radio.burstIndex).arg(Radio.burstTotal)
                                            : qsTr("Transmitting burst %1").arg(Radio.burstIndex)
            return Radio.secondsToNext > 0 ? qsTr("Transmitting for %1 s, auto-stop in %2 s").arg(Radio.elapsedSeconds.toFixed(0)).arg(Radio.secondsToNext.toFixed(0))
                                           : qsTr("Transmitting for %1 s").arg(Radio.elapsedSeconds.toFixed(0))
        }
        if (root.mine && Radio.waiting)
            return Radio.burstTotal > 0 ? qsTr("Next burst in %1 s (%2 of %3 sent)").arg(Radio.secondsToNext.toFixed(1)).arg(Radio.burstIndex).arg(Radio.burstTotal)
                                        : qsTr("Next burst in %1 s (%2 sent)").arg(Radio.secondsToNext.toFixed(1)).arg(Radio.burstIndex)
        if (root.mine)
            return qsTr("Starting...")
        if (root.busyElsewhere)
            return qsTr("HackRF in use by another generator (%1)").arg(root.ownerNames[Radio.owner] ?? Radio.owner)
        if (!Radio.libraryLoaded)
            return qsTr("libhackrf not found: transmission disabled (exports still work)")
        if (!Radio.devicePresent)
            return qsTr("No HackRF detected. Plug it in and press Detect in Device.")
        return qsTr("Ready")
    }

    color: Theme.surfaceRaised
    border.color: root.mine ? (Radio.onAir ? Theme.onAir : Theme.accent) : Theme.border
    radius: Theme.radius
    implicitHeight: layout.implicitHeight + 2 * layout.anchors.margins

    // Wide: frequency | gain | actions | lamp.
    // Compact: frequency + lamp, then gain, then actions (explicit cells).
    GridLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: Theme.compact ? 10 : Theme.pad
        columns: Theme.compact ? 2 : 4
        columnSpacing: Theme.compact ? 10 : 24
        rowSpacing: 8

        // Frequency
        ColumnLayout {
            Layout.row: 0
            Layout.column: 0
            Layout.alignment: Qt.AlignTop
            spacing: 4
            FieldLabel { text: qsTr("Frequency") }
            FrequencyField {
                module: root.module
                locked: root.mine
            }
        }

        // Gain
        GridLayout {
            Layout.row: Theme.compact ? 1 : 0
            Layout.column: Theme.compact ? 0 : 1
            Layout.columnSpan: Theme.compact ? 2 : 1
            Layout.fillWidth: Theme.compact
            Layout.alignment: Qt.AlignTop
            columns: Theme.compact ? 2 : 1
            columnSpacing: 10
            rowSpacing: 4
            FieldLabel {
                Layout.columnSpan: Theme.compact ? 2 : 1
                text: qsTr("TX VGA gain: %1 dB").arg(root.module.vgaGain)
            }
            Slider {
                Layout.preferredWidth: 200
                Layout.fillWidth: Theme.compact
                from: 0
                to: 47
                stepSize: 1
                snapMode: Slider.SnapAlways
                value: root.module.vgaGain
                onMoved: root.module.vgaGain = Math.round(value)
                Accessible.name: qsTr("TX VGA gain")
            }
            CheckBox {
                text: qsTr("RF amplifier (+14 dB)")
                checked: root.module.ampEnabled
                onToggled: root.module.ampEnabled = checked
            }
        }

        // Actions
        ColumnLayout {
            Layout.row: Theme.compact ? 2 : 0
            Layout.column: Theme.compact ? 0 : 2
            Layout.columnSpan: Theme.compact ? 2 : 1
            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            spacing: 8
            RowLayout {
                id: actionRow
                spacing: 8
            }
            Label {
                Layout.fillWidth: true
                text: root.statusText
                color: root.mine ? (Radio.onAir ? Theme.onAir : Theme.accent)
                                 : root.canTransmit && Radio.devicePresent ? Theme.ok : Theme.textDim
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
        }

        OnAirIndicator {
            Layout.row: 0
            Layout.column: Theme.compact ? 1 : 3
            Layout.alignment: Qt.AlignTop | Qt.AlignRight
            live: root.mine && Radio.onAir
            armed: root.mine && !Radio.onAir
        }
    }
}
