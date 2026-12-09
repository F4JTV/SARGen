import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

ApplicationWindow {
    id: window

    width: 1320
    height: 860
    minimumWidth: 1100
    minimumHeight: 720
    visible: true
    title: Radio.busy ? qsTr("SARGen - transmitting") : qsTr("SARGen")
    color: Theme.background

    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.field
    palette.alternateBase: Theme.surface
    palette.text: Theme.text
    palette.button: Theme.surfaceRaised
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: "#ffffff"
    palette.mid: Theme.border
    palette.dark: Theme.background
    palette.light: Theme.borderStrong
    palette.midlight: Theme.borderStrong
    palette.shadow: "#000000"
    palette.toolTipBase: Theme.surfaceRaised
    palette.toolTipText: Theme.text
    palette.placeholderText: Theme.textFaint
    palette.brightText: "#ffffff"
    palette.link: Theme.info
    palette.disabled.text: Theme.textFaint
    palette.disabled.windowText: Theme.textFaint
    palette.disabled.buttonText: Theme.textFaint

    header: TopBar {
        onDeviceClicked: nav.currentIndex = 3
    }

    footer: StatusFooter {}

    RowLayout {
        anchors.fill: parent
        spacing: 0

        NavRail {
            id: nav
            Layout.fillHeight: true
        }
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Theme.border
        }
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: nav.currentIndex

            BeaconPage {}
            PocsagPage {}
            EpirbPage {}
            SettingsPage {}
            LogPage {}
        }
    }
}
