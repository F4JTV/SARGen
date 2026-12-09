import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// One-line status strip: latest log entry and radio settings.
Rectangle {
    id: root

    readonly property string lastLine: Radio.log.length > 0 ? Radio.log[Radio.log.length - 1] : qsTr("Ready")

    color: Theme.background
    implicitHeight: 28

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 1
        color: Theme.border
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 16

        Label {
            Layout.fillWidth: true
            text: root.lastLine
            color: root.lastLine.indexOf("ERROR") >= 0 ? Theme.onAir : Theme.textDim
            font.family: Theme.mono
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
        Label {
            text: qsTr("%1 MS/s  ·  %2 ppm").arg((Radio.sampleRate / 1e6).toFixed(0)).arg(Radio.ppm.toFixed(1))
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
        }
    }
}
