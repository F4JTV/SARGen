import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

// Button that asks for a destination file and emits fileChosen(url).
Button {
    id: root

    property string fileName: "export.bin"
    property var nameFilters: [qsTr("All files (*)")]
    property string defaultSuffix

    signal fileChosen(url file)

    onClicked: dialogLoader.active = true

    Loader {
        id: dialogLoader
        active: false
        sourceComponent: FileDialog {
            title: root.text
            fileMode: FileDialog.SaveFile
            acceptLabel: qsTr("Save")
            nameFilters: root.nameFilters
            defaultSuffix: root.defaultSuffix
            currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
            selectedFile: currentFolder + "/" + root.fileName
            onAccepted: {
                root.fileChosen(selectedFile)
                dialogLoader.active = false
            }
            onRejected: dialogLoader.active = false
        }
        onLoaded: item.open()
    }
}
