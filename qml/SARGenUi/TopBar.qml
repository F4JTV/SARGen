import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// Application header: name, device status and global stop.
Rectangle {
    id: root

    signal deviceClicked()

    color: Theme.background
    implicitHeight: 58

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.border
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 14
        spacing: 14

        Image {
            source: "qrc:/icons/sargen.png"
            sourceSize.width: 34
            sourceSize.height: 34
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34
            Accessible.ignored: true
        }
        ColumnLayout {
            spacing: 0
            Label {
                text: "SARGen"
                color: Theme.text
                font.pixelSize: Theme.fontTitle
                font.bold: true
                font.letterSpacing: 0.5
            }
            Label {
                text: qsTr("Search and rescue exercise signal generator")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
            }
        }

        Item { Layout.fillWidth: true }

        Button {
            text: Radio.detecting ? qsTr("Detecting...")
                  : Radio.devicePresent ? qsTr("HackRF connected") : qsTr("No HackRF")
            flat: true
            onClicked: root.deviceClicked()
            ToolTip.visible: hovered
            ToolTip.text: Radio.deviceInfo
            palette.buttonText: Radio.devicePresent ? Theme.ok : Theme.warn
        }

        OnAirIndicator {
            live: Radio.onAir
            armed: Radio.busy && !Radio.onAir
        }

        Button {
            text: qsTr("STOP ALL")
            enabled: Radio.busy
            palette.button: Radio.busy ? Theme.onAir : Theme.surfaceRaised
            palette.buttonText: "white"
            font.bold: true
            onClicked: Radio.stop()
            Accessible.description: qsTr("Stops any transmission immediately")
        }
    }
}
