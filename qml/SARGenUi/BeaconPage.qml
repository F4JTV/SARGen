import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// 121.5 MHz-style homing beacon generator.
Item {
    id: page

    readonly property bool exponential: Beacon.law === 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.gap

        PageHeader {
            Layout.fillWidth: true
            title: qsTr("121.5 MHz distress beacon")
            description: qsTr("AM carrier modulated by a downward swept tone, the homing signal of ELT, EPIRB and PLB beacons. Synthesised in real time: changes apply live while transmitting.")
            frequencyHz: Beacon.frequencyHz
            modulation: qsTr("AM (A3X)")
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

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Sweep")

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Preset") }
                            ComboBox {
                                Layout.fillWidth: true
                                model: Beacon.presetNames
                                currentIndex: Beacon.preset
                                onActivated: index => Beacon.preset = index
                            }

                            FieldLabel { text: qsTr("Start frequency") }
                            NumberField {
                                value: Beacon.startHz
                                from: 100; to: 4000; decimals: 0
                                suffix: qsTr("Hz")
                                accessibleName: qsTr("Sweep start frequency")
                                onCommitted: v => Beacon.startHz = v
                            }

                            FieldLabel { text: qsTr("End frequency") }
                            NumberField {
                                value: Beacon.endHz
                                from: 100; to: 4000; decimals: 0
                                suffix: qsTr("Hz")
                                accessibleName: qsTr("Sweep end frequency")
                                onCommitted: v => Beacon.endHz = v
                            }

                            FieldLabel { text: qsTr("Sweep rate") }
                            NumberField {
                                value: Beacon.sweepRateHz
                                from: 0.5; to: 10; decimals: 2
                                suffix: qsTr("sweeps/s  (%1 ms)").arg((1000 / Beacon.sweepRateHz).toFixed(0))
                                accessibleName: qsTr("Sweep rate")
                                onCommitted: v => Beacon.sweepRateHz = v
                            }

                            FieldLabel { text: qsTr("Sweep law") }
                            ComboBox {
                                Layout.fillWidth: true
                                model: [qsTr("Linear"), qsTr("Exponential (RC discharge)")]
                                currentIndex: Beacon.law
                                onActivated: index => Beacon.law = index
                            }

                            FieldLabel {
                                text: qsTr("Curvature")
                                visible: page.exponential
                            }
                            RowLayout {
                                visible: page.exponential
                                Slider {
                                    Layout.fillWidth: true
                                    from: 0.5; to: 6; stepSize: 0.01
                                    value: Beacon.curvature
                                    onMoved: Beacon.curvature = value
                                    Accessible.name: qsTr("Sweep curvature")
                                }
                                Label {
                                    text: Beacon.curvature.toFixed(2)
                                    color: Theme.textDim
                                    font.family: Theme.mono
                                }
                            }

                            FieldLabel { text: qsTr("Modulation depth") }
                            RowLayout {
                                Slider {
                                    Layout.fillWidth: true
                                    from: 0.3; to: 1.0; stepSize: 0.01
                                    value: Beacon.depth
                                    onMoved: Beacon.depth = value
                                    Accessible.name: qsTr("AM modulation depth")
                                }
                                Label {
                                    text: qsTr("%1 %").arg((Beacon.depth * 100).toFixed(0))
                                    color: Theme.textDim
                                    font.family: Theme.mono
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            text: Beacon.complianceText
                            color: Beacon.compliant ? Theme.ok : Theme.warn
                            wrapMode: Text.WordWrap
                            font.pixelSize: Theme.fontSmall
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Session")

                        RowLayout {
                            FieldLabel { text: qsTr("Auto-stop after") }
                            NumberField {
                                value: Beacon.autoStopMinutes
                                from: 0; to: 1440; decimals: 0
                                fieldWidth: 80
                                suffix: qsTr("min (0 = never)")
                                accessibleName: qsTr("Auto-stop delay in minutes")
                                onCommitted: v => Beacon.autoStopMinutes = Math.round(v)
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Export")
                        subtitle: qsTr("for listening or offline tests")

                        RowLayout {
                            spacing: 8
                            ExportButton {
                                text: qsTr("Audio WAV (10 s)")
                                fileName: "beacon_siren.wav"
                                defaultSuffix: "wav"
                                nameFilters: [qsTr("WAV audio (*.wav)")]
                                onFileChosen: file => Beacon.exportWav(file, 10)
                            }
                            ExportButton {
                                text: qsTr("IQ cs8 (5 s)")
                                fileName: "beacon_am.cs8"
                                defaultSuffix: "cs8"
                                nameFilters: [qsTr("HackRF IQ (*.cs8 *.iq)")]
                                onFileChosen: file => Beacon.exportIq(file, 5)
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
                    Layout.fillHeight: true
                    title: qsTr("Audio frequency")
                    subtitle: qsTr("two sweep periods")

                    Plot {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 180
                        points: Beacon.sweepCurve
                        xMin: 0
                        xMax: 2000 / Beacon.sweepRateHz
                        yMin: 0
                        yMax: 2000
                        xTicks: 4
                        yTicks: 4
                        xUnit: qsTr("ms")
                        yUnit: qsTr("Hz")
                        lineColor: Theme.accent
                        fillColor: Qt.rgba(1, 0.48, 0.1, 0.10)
                        gridColor: Theme.border
                        labelColor: Theme.textFaint
                    }
                }

                Card {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 230
                    title: qsTr("RF envelope")
                    subtitle: qsTr("first 6 ms, relative to full scale")

                    Plot {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        points: Beacon.envelopeCurve
                        xMin: 0
                        xMax: 6
                        yMin: 0
                        yMax: 1
                        xTicks: 6
                        yTicks: 2
                        xUnit: qsTr("ms")
                        lineWidth: 1.5
                        lineColor: Theme.info
                        fillColor: Qt.rgba(0.35, 0.66, 1, 0.12)
                        gridColor: Theme.border
                        labelColor: Theme.textFaint
                    }
                }
            }
        }

        TxPanel {
            id: txPanel
            Layout.fillWidth: true
            module: Beacon

            Button {
                text: Beacon.active ? qsTr("Stop beacon") : qsTr("Start beacon")
                enabled: Beacon.active || txPanel.canTransmit
                font.bold: true
                palette.button: Beacon.active ? Theme.onAir : Theme.accent
                palette.buttonText: "white"
                onClicked: Beacon.active ? Beacon.stop() : Beacon.start()
            }
        }
    }
}
