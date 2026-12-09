import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Page title with a large frequency read-out.
RowLayout {
    id: root

    property string title
    property string description
    property real frequencyHz
    property string modulation

    spacing: Theme.gap

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Label {
            text: root.title
            color: Theme.text
            font.pixelSize: Theme.fontTitle + 3
            font.bold: true
        }
        Label {
            Layout.fillWidth: true
            text: root.description
            color: Theme.textDim
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontBody
        }
    }

    ColumnLayout {
        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
        spacing: 0
        Label {
            Layout.alignment: Qt.AlignRight
            text: (root.frequencyHz / 1e6).toFixed(4)
            color: Theme.accent
            font.family: Theme.mono
            font.pixelSize: Theme.fontDisplay
            font.bold: true
        }
        Label {
            Layout.alignment: Qt.AlignRight
            text: qsTr("MHz  ·  %1").arg(root.modulation)
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.letterSpacing: 1
        }
    }
}
