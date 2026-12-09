import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Skeleton shared by the generator pages: header, settings column, preview
// column and the transmit bar.
//  - Wide windows: settings and previews side by side.
//  - Compact (phones, narrow windows): one column.
// The content scrolls as a whole; the transmit bar stays pinned at the bottom
// so Start/Stop is always reachable.
Item {
    id: root

    property alias header: headerSlot.data
    property alias controls: controlColumn.data
    property alias previews: previewColumn.data
    property alias txBar: txSlot.data
    property int controlsWidth: 430
    property bool controlsEnabled: true

    readonly property int spacing: Theme.compact ? 8 : Theme.gap

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.compact ? 8 : 20
        spacing: root.spacing

        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            contentHeight: grid.implicitHeight

            // No explicit height: the grid takes its implicit height.
            GridLayout {
                id: grid
                width: scroll.availableWidth
                columns: Theme.compact ? 1 : 2
                columnSpacing: Theme.gap
                rowSpacing: root.spacing

                ColumnLayout {
                    id: headerSlot
                    Layout.columnSpan: grid.columns
                    Layout.fillWidth: true
                }
                ColumnLayout {
                    id: controlColumn
                    enabled: root.controlsEnabled
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: Theme.compact ? -1 : root.controlsWidth
                    Layout.maximumWidth: Theme.compact ? Number.POSITIVE_INFINITY : root.controlsWidth
                    Layout.fillWidth: Theme.compact
                    spacing: root.spacing
                }
                ColumnLayout {
                    id: previewColumn
                    Layout.alignment: Qt.AlignTop
                    Layout.fillWidth: true
                    spacing: root.spacing
                }
            }
        }

        ColumnLayout {
            id: txSlot
            Layout.fillWidth: true
        }
    }
}
