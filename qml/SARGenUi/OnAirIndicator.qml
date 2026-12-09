import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "ON AIR" lamp. Pulses while the HackRF is radiating.
Rectangle {
    id: root

    property bool live: false
    property bool armed: false   // session active but between bursts
    property string label: live ? qsTr("ON AIR") : armed ? qsTr("ARMED") : qsTr("STANDBY")

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 28
    radius: height / 2
    color: live ? Theme.onAirSoft : armed ? Theme.accentSoft : Theme.surfaceRaised
    border.color: live ? Theme.onAir : armed ? Theme.accent : Theme.border

    Accessible.role: Accessible.Indicator
    Accessible.name: label

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 8

        Rectangle {
            id: lamp
            Layout.preferredWidth: 10
            Layout.preferredHeight: 10
            radius: 5
            color: root.live ? Theme.onAir : root.armed ? Theme.accent : Theme.textFaint

            SequentialAnimation on opacity {
                running: root.live && root.visible
                loops: Animation.Infinite
                alwaysRunToEnd: true
                OpacityAnimator { from: 1.0; to: 0.25; duration: 450 }
                OpacityAnimator { from: 0.25; to: 1.0; duration: 450 }
            }
        }
        Label {
            text: root.label
            color: root.live ? Theme.onAir : root.armed ? Theme.accent : Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.bold: true
            font.letterSpacing: 1.2
        }
    }
}
