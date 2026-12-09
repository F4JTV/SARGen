import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// HackRF detection, radio settings, protected bands and about.
Item {
    id: page

    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.margins: Theme.compact ? 8 : 20
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.min(scroll.availableWidth, 900)
            spacing: Theme.gap

            Label {
                text: qsTr("Device & settings")
                color: Theme.text
                font.pixelSize: Theme.fontTitle + 3
                font.bold: true
            }

            Card {
                Layout.fillWidth: true
                title: qsTr("HackRF")

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 14
                    rowSpacing: 8

                    FieldLabel { text: qsTr("Device") }
                    Label {
                        Layout.fillWidth: true
                        text: Radio.deviceInfo
                        color: Radio.devicePresent ? Theme.ok : Theme.warn
                        wrapMode: Text.WordWrap
                    }

                    FieldLabel { text: qsTr("libhackrf") }
                    Label {
                        Layout.fillWidth: true
                        text: Radio.libraryInfo.length > 0 ? Radio.libraryInfo : qsTr("Not loaded yet")
                        color: Radio.libraryLoaded ? Theme.text : Theme.onAir
                        wrapMode: Text.WrapAnywhere
                        font.pixelSize: Theme.fontSmall
                    }
                }

                RowLayout {
                    Button {
                        text: Radio.detecting ? qsTr("Detecting...") : qsTr("Detect")
                        enabled: !Radio.detecting && !Radio.busy
                        onClicked: Radio.detect()
                    }
                    Label {
                        Layout.fillWidth: true
                        text: Qt.platform.os === "android"
                              ? qsTr("Android: connect the HackRF with a USB OTG adapter and accept the USB permission dialog. Transmitting drains the phone: a powered OTG hub or Y cable is recommended, especially with the RF amplifier. Keep SARGen in the foreground while on air (the screen stays on).")
                              : Qt.platform.os === "windows"
                              ? qsTr("Windows: hackrf.dll, libusb-1.0.dll and pthreadVC*.dll must sit next to SARGen.exe (the installer does it). If the device is not seen, install the WinUSB driver with Zadig.")
                              : Ui.appImage
                              ? qsTr("AppImage: libhackrf is bundled. A normal user can open the HackRF once a udev rule allows it: install the hackrf package, or 52-sargen-hackrf.rules from SARGen. Re-plug the HackRF afterwards.")
                              : qsTr("Linux: install libhackrf0 (sudo apt install libhackrf0 hackrf). The package adds the udev rule; re-plug the HackRF afterwards.")
                        color: Theme.textFaint
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                title: qsTr("Radio")
                subtitle: Radio.busy ? qsTr("locked while transmitting") : ""

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 14
                    rowSpacing: 8
                    enabled: !Radio.busy

                    FieldLabel { text: qsTr("Sample rate") }
                    ComboBox {
                        readonly property var rates: [2e6, 4e6, 8e6, 10e6]
                        Layout.preferredWidth: 180
                        model: [qsTr("2 MS/s"), qsTr("4 MS/s"), qsTr("8 MS/s"), qsTr("10 MS/s")]
                        currentIndex: Math.max(0, rates.indexOf(Radio.sampleRate))
                        onActivated: index => Radio.sampleRate = rates[index]
                    }

                    FieldLabel { text: qsTr("Frequency correction") }
                    NumberField {
                        value: Radio.ppm
                        from: -100; to: 100; decimals: 1
                        suffix: qsTr("ppm (positive when the HackRF transmits high)")
                        accessibleName: qsTr("Frequency correction in ppm")
                        onCommitted: v => Radio.ppm = v
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("The signals are synthesised directly at the selected rate. 2 MS/s is enough for all three generators; higher rates push the DAC images further away at the cost of USB bandwidth. Without a TCXO a HackRF can be 10-20 ppm off (about 4-9 kHz at 433 MHz): measure it once and enter the correction.")
                    color: Theme.textFaint
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }
            }

            Card {
                Layout.fillWidth: true
                title: qsTr("Appearance")

                RowLayout {
                    spacing: 14
                    FieldLabel { text: qsTr("Theme") }
                    ComboBox {
                        Layout.preferredWidth: 220
                        model: Ui.systemThemeSupported ? [qsTr("Dark"), qsTr("Light"), qsTr("Follow the system")]
                                                       : [qsTr("Dark"), qsTr("Light")]
                        currentIndex: Ui.themeMode
                        onActivated: index => Ui.themeMode = index
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                title: qsTr("Protected frequencies")
                subtitle: qsTr("transmission is refused within 25 kHz")

                Repeater {
                    model: Radio.protectedBandsText
                    delegate: Label {
                        required property string modelData
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: "•  " + modelData
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                title: qsTr("Operating safely")

                Label {
                    Layout.fillWidth: true
                    text: qsTr("These signals imitate distress beacons. Only use the exercise frequencies and the power your authorisation allows, keep the HackRF behind a band-pass filter (its harmonics and DAC images are strong), and prefer a dummy load or an attenuator plus a short antenna. Tell the local authorities and the receiving teams before any exercise.")
                    color: Theme.textDim
                    wrapMode: Text.WordWrap
                }
            }

            Card {
                Layout.fillWidth: true
                title: qsTr("About")

                Label {
                    Layout.fillWidth: true
                    text: qsTr("SARGen %1 — GPL-3.0-or-later. 121.5 MHz homing beacon, POCSAG and Cospas-Sarsat 406 MHz generators for HackRF. libhackrf is loaded at run time.").arg(Qt.application.version)
                    color: Theme.textDim
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
