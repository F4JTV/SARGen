import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Page title with a large frequency read-out.
GridLayout {
    id: root

    property string title
    property string description
    property real frequencyHz
    property string modulation

    columns: Theme.compact ? 1 : 2
    columnSpacing: Theme.gap
    rowSpacing: 4

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Label {
            text: root.title
            color: Theme.text
            font.pixelSize: Theme.compact ? Theme.fontTitle : Theme.fontTitle + 3
            font.bold: true
        }
        Label {
            Layout.fillWidth: true
            visible: !Theme.compact
            text: root.description
            color: Theme.textDim
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontBody
        }
    }

    GridLayout {
        Layout.alignment: Theme.compact ? Qt.AlignLeft : Qt.AlignRight | Qt.AlignVCenter
        columns: Theme.compact ? 2 : 1
        columnSpacing: 10
        rowSpacing: 0
        Label {
            Layout.alignment: Theme.compact ? Qt.AlignVCenter : Qt.AlignRight
            text: (root.frequencyHz / 1e6).toFixed(4)
            color: Theme.accent
            font.family: Theme.mono
            font.pixelSize: Theme.compact ? Theme.fontTitle + 5 : Theme.fontDisplay
            font.bold: true
        }
        Label {
            Layout.alignment: Theme.compact ? Qt.AlignVCenter : Qt.AlignRight
            text: qsTr("MHz  ·  %1").arg(root.modulation)
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.letterSpacing: 1
        }
    }
}
