import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// Cospas-Sarsat 406 MHz first-generation beacon burst generator.
Item {
    id: page

    readonly property string identKind: Epirb.identKind
    readonly property bool locked: Epirb.active

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.gap

        PageHeader {
            Layout.fillWidth: true
            title: qsTr("406 MHz EPIRB")
            description: qsTr("First-generation long message, Standard Location protocols: 160 ms of carrier then 144 bits Biphase-L at 400 bit/s with BCH-protected position.")
            frequencyHz: Epirb.frequencyHz
            modulation: Epirb.modulation === 1 ? qsTr("PM ±1.1 rad") : qsTr("FM ±%1 kHz").arg((Epirb.fmDeviationHz / 1000).toFixed(1))
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.gap

            ScrollView {
                id: leftScroll
                Layout.preferredWidth: 430
                Layout.fillHeight: true
                contentWidth: availableWidth

                ColumnLayout {
                    width: leftScroll.availableWidth
                    spacing: Theme.gap
                    enabled: !page.locked

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Position")
                        subtitle: qsTr("DMS, DM or decimal degrees")

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Latitude") }
                            TextField {
                                Layout.fillWidth: true
                                text: Epirb.latitudeText
                                selectByMouse: true
                                font.family: Theme.mono
                                color: Epirb.latitudeValid ? Theme.text : Theme.onAir
                                placeholderText: "43°45'12.5\"N"
                                onEditingFinished: Epirb.latitudeText = text
                                Accessible.name: qsTr("Latitude")
                            }

                            FieldLabel { text: qsTr("Longitude") }
                            TextField {
                                Layout.fillWidth: true
                                text: Epirb.longitudeText
                                selectByMouse: true
                                font.family: Theme.mono
                                color: Epirb.longitudeValid ? Theme.text : Theme.onAir
                                placeholderText: "7°25'30.2\"E"
                                onEditingFinished: Epirb.longitudeText = text
                                Accessible.name: qsTr("Longitude")
                            }

                            FieldLabel { text: qsTr("Transmitted") }
                            Label {
                                Layout.fillWidth: true
                                text: Epirb.latitudeValid && Epirb.longitudeValid
                                      ? qsTr("%1  (%2 m from input)").arg(Epirb.encodedPosition).arg(Epirb.positionErrorM.toFixed(0))
                                      : qsTr("Invalid coordinate")
                                color: Epirb.latitudeValid && Epirb.longitudeValid ? Theme.text : Theme.onAir
                                font.family: Theme.mono
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Beacon identity")

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Protocol") }
                            ComboBox {
                                Layout.fillWidth: true
                                model: Epirb.protocolNames
                                currentIndex: Epirb.protocolIndex
                                onActivated: index => Epirb.protocolIndex = index
                            }

                            FieldLabel { text: qsTr("Country (MID)") }
                            NumberField {
                                value: Epirb.countryCode
                                from: 0; to: 999; decimals: 0
                                fieldWidth: 70
                                suffix: Epirb.countryName
                                accessibleName: qsTr("Country code")
                                onCommitted: v => Epirb.countryCode = Math.round(v)
                            }

                            FieldLabel {
                                visible: page.identKind === "mmsi" || page.identKind === "mmsiBeacon"
                                text: qsTr("MMSI")
                            }
                            TextField {
                                visible: page.identKind === "mmsi" || page.identKind === "mmsiBeacon"
                                Layout.preferredWidth: 130
                                text: Epirb.mmsi
                                selectByMouse: true
                                font.family: Theme.mono
                                validator: RegularExpressionValidator { regularExpression: /^[0-9]{1,9}$/ }
                                onEditingFinished: Epirb.mmsi = text
                                Accessible.name: qsTr("MMSI")
                            }

                            FieldLabel {
                                visible: page.identKind === "mmsiBeacon"
                                text: qsTr("Beacon number")
                            }
                            NumberField {
                                visible: page.identKind === "mmsiBeacon"
                                value: Epirb.beaconNumber
                                from: 0; to: 15; decimals: 0
                                fieldWidth: 60
                                accessibleName: qsTr("Beacon number")
                                onCommitted: v => Epirb.beaconNumber = Math.round(v)
                            }

                            FieldLabel {
                                visible: page.identKind === "serial"
                                text: qsTr("Type approval (TAC)")
                            }
                            NumberField {
                                visible: page.identKind === "serial"
                                value: Epirb.typeApproval
                                from: 0; to: 1023; decimals: 0
                                fieldWidth: 80
                                accessibleName: qsTr("Type approval certificate number")
                                onCommitted: v => Epirb.typeApproval = Math.round(v)
                            }

                            FieldLabel {
                                visible: page.identKind === "serial"
                                text: qsTr("Serial number")
                            }
                            NumberField {
                                visible: page.identKind === "serial"
                                value: Epirb.serialNumber
                                from: 0; to: 16383; decimals: 0
                                fieldWidth: 80
                                accessibleName: qsTr("Serial number")
                                onCommitted: v => Epirb.serialNumber = Math.round(v)
                            }

                            FieldLabel {
                                visible: page.identKind === "address" || page.identKind === "test"
                                text: page.identKind === "address" ? qsTr("Aircraft address") : qsTr("Test data")
                            }
                            TextField {
                                visible: page.identKind === "address" || page.identKind === "test"
                                Layout.preferredWidth: 110
                                text: Epirb.hexIdent
                                selectByMouse: true
                                font.family: Theme.mono
                                validator: RegularExpressionValidator { regularExpression: /^[0-9A-Fa-f]{1,6}$/ }
                                onEditingFinished: Epirb.hexIdent = text
                                Accessible.name: qsTr("24-bit hexadecimal identification")
                            }
                        }

                        ColumnLayout {
                            spacing: 0
                            CheckBox {
                                text: qsTr("Self-test frame sync (011010000)")
                                checked: Epirb.selfTest
                                onToggled: Epirb.selfTest = checked
                            }
                            CheckBox {
                                text: qsTr("121.5 MHz homing fitted")
                                checked: Epirb.homing121
                                onToggled: Epirb.homing121 = checked
                            }
                            CheckBox {
                                text: qsTr("Position from internal GNSS")
                                checked: Epirb.internalPosition
                                onToggled: Epirb.internalPosition = checked
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Modulation")

                        ComboBox {
                            Layout.fillWidth: true
                            model: [qsTr("FM Biphase-L (dec406 via NFM discriminator)"),
                                    qsTr("PM ±1.1 rad (Cospas-Sarsat T.001, real beacon)")]
                            currentIndex: Epirb.modulation
                            onActivated: index => Epirb.modulation = index
                        }
                        RowLayout {
                            visible: Epirb.modulation === 0
                            FieldLabel { text: qsTr("Deviation") }
                            NumberField {
                                value: Epirb.fmDeviationHz
                                from: 100; to: 10000; decimals: 0
                                suffix: qsTr("Hz")
                                accessibleName: qsTr("FM deviation")
                                onCommitted: v => Epirb.fmDeviationHz = v
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: Epirb.modulation === 0
                                  ? qsTr("For decoders fed with NFM audio: the discriminator outputs the Biphase-L square wave directly.")
                                  : qsTr("Phase modulation as radiated by real beacons, for IQ decoders and 406 receivers.")
                            color: Theme.textFaint
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.WordWrap
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Burst schedule")

                        GridLayout {
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Interval") }
                            NumberField {
                                value: Epirb.intervalSec
                                from: 2; to: 3600; decimals: 1
                                fieldWidth: 80
                                suffix: qsTr("s between burst starts")
                                accessibleName: qsTr("Burst interval")
                                onCommitted: v => Epirb.intervalSec = v
                            }
                            FieldLabel { text: qsTr("Bursts") }
                            NumberField {
                                value: Epirb.burstCount
                                from: 0; to: 10000; decimals: 0
                                fieldWidth: 80
                                suffix: qsTr("0 = until stopped")
                                accessibleName: qsTr("Number of bursts")
                                onCommitted: v => Epirb.burstCount = Math.round(v)
                            }
                        }
                        CheckBox {
                            text: qsTr("Randomise interval ±5 % (real beacon: 50 s ± 2.5 s)")
                            checked: Epirb.randomize
                            onToggled: Epirb.randomize = checked
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Export")
                        subtitle: qsTr("decoder tests")

                        RowLayout {
                            spacing: 8
                            ExportButton {
                                text: qsTr("Audio WAV")
                                enabled: Epirb.frameValid
                                fileName: "beacon406.wav"
                                defaultSuffix: "wav"
                                nameFilters: [qsTr("WAV audio (*.wav)")]
                                onFileChosen: file => Epirb.exportWav(file)
                            }
                            ExportButton {
                                text: qsTr("IQ cs8 (1 burst)")
                                enabled: Epirb.frameValid
                                fileName: "beacon406.cs8"
                                defaultSuffix: "cs8"
                                nameFilters: [qsTr("HackRF IQ (*.cs8 *.iq)")]
                                onFileChosen: file => Epirb.exportIq(file)
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Theme.gap

                Card {
                    Layout.fillWidth: true
                    title: qsTr("Message")
                    subtitle: qsTr("bits 25-144, hexadecimal")

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        TextField {
                            Layout.fillWidth: true
                            readOnly: true
                            selectByMouse: true
                            text: Epirb.frameHex
                            font.family: Theme.mono
                            font.pixelSize: Theme.fontBody + 3
                            font.letterSpacing: 1
                            Accessible.name: qsTr("Message in hexadecimal")
                        }
                        Label {
                            text: Epirb.frameValid ? qsTr("BCH OK") : qsTr("INVALID")
                            color: Epirb.frameValid ? Theme.ok : Theme.onAir
                            font.bold: true
                        }
                    }
                }

                Card {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: qsTr("Frame")
                    subtitle: qsTr("144 bits, numbering as in C/S T.001")

                    FrameFieldsView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        fields: Epirb.fields
                    }
                }

                Card {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 190
                    title: qsTr("Baseband")
                    subtitle: Epirb.modulation === 1 ? qsTr("phase, ±1.1 rad") : qsTr("frequency, ±deviation")

                    Plot {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        points: Epirb.basebandCurve
                        xMin: 0
                        xMax: 520
                        yMin: -1.4
                        yMax: 1.4
                        xTicks: 13
                        yTicks: 2
                        xUnit: qsTr("ms")
                        lineWidth: 1
                        lineColor: Theme.groupData2
                        gridColor: Theme.border
                        labelColor: Theme.textFaint
                    }
                }
            }
        }

        TxPanel {
            id: txPanel
            Layout.fillWidth: true
            module: Epirb

            Button {
                text: qsTr("Send one burst")
                visible: !Epirb.active
                enabled: txPanel.canTransmit && Epirb.frameValid
                onClicked: Epirb.sendOnce()
            }
            Button {
                text: Epirb.active ? qsTr("Stop") : (Epirb.burstCount > 0 ? qsTr("Send %1 bursts").arg(Epirb.burstCount)
                                                                           : qsTr("Start beacon"))
                enabled: Epirb.active || (txPanel.canTransmit && Epirb.frameValid)
                font.bold: true
                palette.button: Epirb.active ? Theme.onAir : Theme.accent
                palette.buttonText: "white"
                onClicked: Epirb.active ? Epirb.stop() : Epirb.startRepeating()
            }
        }
    }
}
