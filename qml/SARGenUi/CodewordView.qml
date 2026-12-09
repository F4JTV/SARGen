import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// POCSAG transmission map: preamble, then batches of sync + 16 codewords.
ColumnLayout {
    id: root

    property var codewords: []
    property int preambleBits: 576

    function kindColor(kind) {
        switch (kind) {
        case "sync": return Theme.groupSync
        case "address": return Theme.groupAddress
        case "message": return Theme.groupData
        default: return Theme.groupIdle
        }
    }

    spacing: 8

    RowLayout {
        spacing: 14
        Repeater {
            model: [
                { kind: "sync", label: qsTr("Sync") },
                { kind: "address", label: qsTr("Address") },
                { kind: "message", label: qsTr("Message") },
                { kind: "idle", label: qsTr("Idle") }
            ]
            delegate: RowLayout {
                required property var modelData
                spacing: 5
                Rectangle {
                    Layout.preferredWidth: 10
                    Layout.preferredHeight: 10
                    radius: 2
                    color: root.kindColor(modelData.kind)
                }
                Label {
                    text: modelData.label
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
        }
    }

    ScrollView {
        id: scroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth

        Flow {
            width: scroll.availableWidth
            spacing: 4

            Rectangle {
                width: 180
                height: 22
                radius: 3
                color: Theme.field
                border.color: Theme.border
                Label {
                    anchors.centerIn: parent
                    text: qsTr("Preamble · %1 bits 1010…").arg(root.preambleBits)
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }

            Repeater {
                model: root.codewords
                delegate: Rectangle {
                    required property var modelData
                    width: 76
                    height: 22
                    radius: 3
                    color: modelData.kind === "idle" ? Theme.field : Qt.darker(root.kindColor(modelData.kind), 2.6)
                    border.color: root.kindColor(modelData.kind)
                    Label {
                        anchors.centerIn: parent
                        text: modelData.hex
                        color: modelData.kind === "idle" ? Theme.textFaint : Theme.text
                        font.family: Theme.mono
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }
        }
    }
}
