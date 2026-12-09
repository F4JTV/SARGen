import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Frequency entry in MHz bound to a TxModule.
ColumnLayout {
    id: root

    required property QtObject module
    property bool locked: false

    spacing: 4

    RowLayout {
        spacing: 6

        TextField {
            id: field
            Layout.preferredWidth: Theme.compact ? 120 : 150
            enabled: !root.locked
            selectByMouse: true
            horizontalAlignment: Text.AlignRight
            font.family: Theme.mono
            font.pixelSize: Theme.fontBody + 2
            text: (root.module.frequencyHz / 1e6).toFixed(6)
            validator: RegularExpressionValidator { regularExpression: /^[0-9]{1,4}([.,][0-9]{0,6})?$/ }
            Accessible.name: qsTr("Frequency in megahertz")
            onEditingFinished: {
                const mhz = Number(text.replace(",", "."))
                if (!isNaN(mhz) && mhz > 0)
                    root.module.frequencyHz = Math.round(mhz * 1e6)
                text = Qt.binding(() => (root.module.frequencyHz / 1e6).toFixed(6))
            }
        }
        Label {
            text: qsTr("MHz")
            color: Theme.textDim
        }
        ToolButton {
            text: qsTr("Default")
            enabled: !root.locked && root.module.frequencyHz !== root.module.defaultFrequencyHz
            onClicked: root.module.frequencyHz = root.module.defaultFrequencyHz
            ToolTip.visible: hovered
            ToolTip.text: qsTr("Exercise frequency: %1 MHz").arg((root.module.defaultFrequencyHz / 1e6).toFixed(4))
        }
    }

    Label {
        visible: root.module.frequencyError.length > 0
        Layout.fillWidth: true
        Layout.maximumWidth: 420
        text: root.module.frequencyError
        color: Theme.onAir
        wrapMode: Text.WordWrap
        font.pixelSize: Theme.fontSmall
    }
}
