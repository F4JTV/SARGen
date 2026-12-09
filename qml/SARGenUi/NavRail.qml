import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// Left navigation between the generators and the device pages.
Rectangle {
    id: root

    property int currentIndex: 0

    signal navigate(int index)

    color: Theme.background
    implicitWidth: 236

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 4

        Label {
            Layout.leftMargin: 10
            Layout.topMargin: 8
            text: qsTr("GENERATORS")
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
            font.letterSpacing: 1.2
        }
        NavButton {
            Layout.fillWidth: true
            badge: "AM"
            caption: qsTr("121.5 MHz beacon")
            detail: qsTr("Homing swept tone")
            selected: root.currentIndex === 0
            transmitting: Radio.owner === "beacon" && Radio.busy
            onClicked: root.navigate(0)
        }
        NavButton {
            Layout.fillWidth: true
            badge: "FSK"
            caption: qsTr("POCSAG pager")
            detail: qsTr("512 / 1200 / 2400 baud")
            selected: root.currentIndex === 1
            transmitting: Radio.owner === "pocsag" && Radio.busy
            onClicked: root.navigate(1)
        }
        NavButton {
            Layout.fillWidth: true
            badge: "406"
            caption: qsTr("406 MHz EPIRB")
            detail: qsTr("Cospas-Sarsat burst")
            selected: root.currentIndex === 2
            transmitting: Radio.owner === "epirb" && Radio.busy
            onClicked: root.navigate(2)
        }

        Label {
            Layout.leftMargin: 10
            Layout.topMargin: 14
            text: qsTr("SYSTEM")
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
            font.letterSpacing: 1.2
        }
        NavButton {
            Layout.fillWidth: true
            badge: "RF"
            caption: qsTr("Device & settings")
            detail: Radio.devicePresent ? qsTr("HackRF ready") : qsTr("No device")
            selected: root.currentIndex === 3
            onClicked: root.navigate(3)
        }
        NavButton {
            Layout.fillWidth: true
            badge: "LOG"
            caption: qsTr("Activity log")
            detail: qsTr("%1 entries").arg(Radio.log.length)
            selected: root.currentIndex === 4
            onClicked: root.navigate(4)
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.fillWidth: true
            Layout.margins: 4
            implicitHeight: safety.implicitHeight + 20
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border
            Label {
                id: safety
                anchors.fill: parent
                anchors.margins: 10
                text: qsTr("Exercise use only. Use a band-pass filter, an attenuator or a dummy load, and stay on authorised frequencies. 121.5, 243 and 406 MHz are locked.")
                color: Theme.textDim
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSmall
            }
        }
    }
}
