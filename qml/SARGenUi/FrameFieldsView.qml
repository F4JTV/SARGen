import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 144-bit Cospas-Sarsat frame: bit map plus a decoded field table.
ColumnLayout {
    id: root

    property var fields: []

    // One entry per bit: { bit: "0"/"1", group: "sync"|"pdf1"|"bch"|"pdf2" }
    readonly property var bitCells: {
        const cells = []
        for (let i = 0; i < root.fields.length; ++i) {
            const f = root.fields[i]
            for (let k = 0; k < f.bits.length; ++k)
                cells.push({ bit: f.bits[k], group: f.group })
        }
        return cells
    }

    function groupColor(group) {
        switch (group) {
        case "sync": return Theme.groupSync
        case "pdf1": return Theme.groupData
        case "pdf2": return Theme.groupData2
        default: return Theme.groupParity
        }
    }

    spacing: 10

    RowLayout {
        spacing: 14
        Repeater {
            model: [
                { group: "sync", label: qsTr("Sync (1-24)") },
                { group: "pdf1", label: qsTr("PDF-1 (25-85)") },
                { group: "bch", label: qsTr("BCH-1 / BCH-2") },
                { group: "pdf2", label: qsTr("PDF-2 (107-132)") }
            ]
            delegate: RowLayout {
                required property var modelData
                spacing: 5
                Rectangle {
                    Layout.preferredWidth: 10
                    Layout.preferredHeight: 10
                    radius: 2
                    color: root.groupColor(modelData.group)
                }
                Label {
                    text: modelData.label
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 1
        Accessible.role: Accessible.Graphic
        Accessible.name: qsTr("Frame bit map")

        Repeater {
            model: root.bitCells
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: 11
                height: 17
                color: modelData.bit === "1" ? root.groupColor(modelData.group)
                                             : Qt.darker(root.groupColor(modelData.group), 3.2)
                Label {
                    anchors.centerIn: parent
                    text: modelData.bit
                    color: modelData.bit === "1" ? Theme.background : Theme.textDim
                    font.family: Theme.mono
                    font.pixelSize: 9
                }
            }
        }
    }

    ScrollView {
        id: tableScroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth

        ColumnLayout {
            width: tableScroll.availableWidth
            spacing: 0

            Repeater {
                model: root.fields
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    implicitHeight: 26
                    color: index % 2 === 0 ? Theme.surface : Theme.surfaceRaised

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 4
                            Layout.preferredHeight: 14
                            color: root.groupColor(modelData.group)
                        }
                        Label {
                            Layout.preferredWidth: 62
                            text: modelData.first === modelData.last ? modelData.first
                                                                     : modelData.first + "-" + modelData.last
                            color: Theme.textFaint
                            font.family: Theme.mono
                            font.pixelSize: Theme.fontSmall
                        }
                        Label {
                            Layout.preferredWidth: 130
                            text: modelData.name
                            color: Theme.textDim
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.value
                            color: Theme.text
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.maximumWidth: 200
                            text: modelData.bits
                            color: Theme.textFaint
                            font.family: Theme.mono
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
