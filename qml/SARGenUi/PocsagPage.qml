import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SARGen.Backend

// POCSAG pager message generator.
Item {
    id: page

    readonly property bool toneOnly: Pocsag.messageType === 2
    readonly property bool numeric: Pocsag.messageType === 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.gap

        PageHeader {
            Layout.fillWidth: true
            title: qsTr("POCSAG pager")
            description: qsTr("ITU-R M.584 paging: 576-bit preamble, batches of a sync word and 16 BCH(31,21) codewords, 2-FSK at ±%1 kHz.").arg((Pocsag.deviationHz / 1000).toFixed(1))
            frequencyHz: Pocsag.frequencyHz
            modulation: qsTr("2-FSK %1 baud").arg(Pocsag.baud)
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
                        title: qsTr("Recipient")

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Address (RIC)") }
                            NumberField {
                                value: Pocsag.address
                                from: 0; to: 2097151; decimals: 0
                                fieldWidth: 120
                                suffix: qsTr("frame %1").arg(Pocsag.address % 8)
                                accessibleName: qsTr("Pager address")
                                onCommitted: v => Pocsag.address = Math.round(v)
                            }

                            FieldLabel { text: qsTr("Message type") }
                            ComboBox {
                                Layout.fillWidth: true
                                model: [qsTr("Alphanumeric"), qsTr("Numeric"), qsTr("Tone only")]
                                currentIndex: Pocsag.messageType
                                onActivated: index => Pocsag.messageType = index
                            }

                            FieldLabel { text: qsTr("Function bits") }
                            ComboBox {
                                Layout.fillWidth: true
                                model: [qsTr("0 (A)"), qsTr("1 (B)"), qsTr("2 (C)"), qsTr("3 (D)")]
                                currentIndex: Pocsag.functionBits
                                onActivated: index => Pocsag.functionBits = index
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Message")
                        subtitle: page.toneOnly ? qsTr("not used for tone-only pages")
                                                : qsTr("%1 characters").arg(Pocsag.message.length)
                        enabled: !page.toneOnly

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            color: Theme.field
                            border.color: messageArea.activeFocus ? Theme.accent : Theme.border
                            radius: 3

                            ScrollView {
                                anchors.fill: parent
                                anchors.margins: 1
                                TextArea {
                                    id: messageArea
                                    text: Pocsag.message
                                    wrapMode: TextEdit.Wrap
                                    selectByMouse: true
                                    placeholderText: page.numeric ? qsTr("Digits, space, -, U, [ ]")
                                                                  : qsTr("Message text")
                                    font.family: Theme.mono
                                    onTextChanged: {
                                        if (text !== Pocsag.message)
                                            Pocsag.message = text
                                    }
                                    Accessible.name: qsTr("Message text")
                                }
                            }
                        }

                        RowLayout {
                            visible: !page.numeric
                            FieldLabel { text: qsTr("Character set") }
                            ComboBox {
                                Layout.fillWidth: true
                                model: [qsTr("ASCII (accents removed)"), qsTr("French ISO 646-FR (é è à ù ç °)")]
                                currentIndex: Pocsag.charset
                                onActivated: index => Pocsag.charset = index
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            FieldLabel { text: Pocsag.encodedOk ? qsTr("Pager will display") : qsTr("Encoding error") }
                            Label {
                                Layout.fillWidth: true
                                text: Pocsag.encodedOk ? (Pocsag.pagerText.length > 0 ? Pocsag.pagerText : qsTr("(empty)"))
                                                       : Pocsag.encodeError
                                color: Pocsag.encodedOk ? Theme.text : Theme.onAir
                                font.family: Theme.mono
                                wrapMode: Text.WrapAnywhere
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Modulation")

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Data rate") }
                            ComboBox {
                                id: baudBox
                                readonly property var rates: [512, 1200, 2400]
                                Layout.fillWidth: true
                                model: [qsTr("512 baud"), qsTr("1200 baud"), qsTr("2400 baud")]
                                currentIndex: rates.indexOf(Pocsag.baud)
                                onActivated: index => Pocsag.baud = rates[index]
                            }

                            FieldLabel { text: qsTr("Deviation") }
                            NumberField {
                                value: Pocsag.deviationHz / 1000
                                from: 1; to: 10; decimals: 1
                                suffix: qsTr("kHz")
                                accessibleName: qsTr("FSK deviation")
                                onCommitted: v => Pocsag.deviationHz = v * 1000
                            }

                            FieldLabel { text: qsTr("Polarity") }
                            CheckBox {
                                text: qsTr("Inverted (bit 1 = upper tone)")
                                checked: Pocsag.invert
                                onToggled: Pocsag.invert = checked
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Repetition")

                        GridLayout {
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            FieldLabel { text: qsTr("Send") }
                            NumberField {
                                value: Pocsag.repeatCount
                                from: 0; to: 1000; decimals: 0
                                fieldWidth: 70
                                suffix: qsTr("time(s), 0 = until stopped")
                                accessibleName: qsTr("Number of transmissions")
                                onCommitted: v => Pocsag.repeatCount = Math.round(v)
                            }
                            FieldLabel { text: qsTr("Every") }
                            NumberField {
                                value: Pocsag.repeatInterval
                                from: 1; to: 3600; decimals: 1
                                fieldWidth: 70
                                suffix: qsTr("s")
                                accessibleName: qsTr("Repetition interval")
                                onCommitted: v => Pocsag.repeatInterval = v
                            }
                        }
                    }

                    Card {
                        Layout.fillWidth: true
                        title: qsTr("Export")
                        subtitle: qsTr("multimon-ng / SDR tests")

                        RowLayout {
                            spacing: 8
                            ExportButton {
                                text: qsTr("Audio WAV")
                                enabled: Pocsag.encodedOk
                                fileName: "pocsag_%1.wav".arg(Pocsag.address)
                                defaultSuffix: "wav"
                                nameFilters: [qsTr("WAV audio (*.wav)")]
                                onFileChosen: file => Pocsag.exportWav(file)
                            }
                            ExportButton {
                                text: qsTr("IQ cs8")
                                enabled: Pocsag.encodedOk
                                fileName: "pocsag_%1.cs8".arg(Pocsag.address)
                                defaultSuffix: "cs8"
                                nameFilters: [qsTr("HackRF IQ (*.cs8 *.iq)")]
                                onFileChosen: file => Pocsag.exportIq(file)
                            }
                        }
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Transmission")
                subtitle: Pocsag.encodedOk
                          ? qsTr("%1 batch(es) · %2 codewords · %3 s on air").arg(Pocsag.batches).arg(Pocsag.codewordCount).arg(Pocsag.durationSec.toFixed(2))
                          : Pocsag.encodeError

                CodewordView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    codewords: Pocsag.codewords
                }
            }
        }

        TxPanel {
            id: txPanel
            Layout.fillWidth: true
            module: Pocsag

            Button {
                text: Pocsag.active ? qsTr("Stop") : qsTr("Send page")
                enabled: Pocsag.active || (txPanel.canTransmit && Pocsag.encodedOk)
                font.bold: true
                palette.button: Pocsag.active ? Theme.onAir : Theme.accent
                palette.buttonText: "white"
                onClicked: Pocsag.active ? Pocsag.stop() : Pocsag.send()
            }
        }
    }
}
