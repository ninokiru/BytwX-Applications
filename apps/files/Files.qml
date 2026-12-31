import QtQuick as Q
import QtQuick.Layouts as L
import QtQuick.Controls as C
import QtCore
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Files (M5.2) — navigation, list, context actions, trash, undo-friendly.
Q.Window {
    id: root
    visible: true
    width: 820; height: 560
    title: qsTr("Files") + " — " + Files.path
    color: Theme.background

    property string selectedPath: ""

    function openEntry(entryPath, isDir) {
        if (isDir) {
            Files.navigate(entryPath)
        } else {
            Files.openFile(entryPath)
        }
    }

    L.ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Toolbar (M1.4 §1: breadcrumbs-lite + actions).
        L.RowLayout {
            L.Layout.fillWidth: true
            L.Layout.margins: Theme.space2
            spacing: Theme.space2

            Button { text: "←"; kind: "ghost"; onClicked: Files.navigateUp() }
            Button { text: qsTr("Home"); kind: "ghost"; onClicked: Files.navigateHome() }
            Text {
                variant: "caption"
                text: Files.path
                color: Theme.textSecondary
                elide: Q.Text.ElideMiddle
                L.Layout.fillWidth: true
            }
            Button {
                text: qsTr("New folder")
                kind: "ghost"
                onClicked: Files.mkdir(Files.uniqueName(qsTr("New folder")))
            }
        }

        Divider { orientation: Qt.Horizontal; L.Layout.fillWidth: true }

        C.ScrollView {
            L.Layout.fillWidth: true
            L.Layout.fillHeight: true

            Q.ListView {
                id: list
                model: Files
                clip: true
                spacing: 2

                delegate: Surface {
                    width: list.width
                    height: 40
                    radius: Theme.radiusSm
                    elevation: 0
                    bordered: false
                    color: itemMouse.containsMouse ? Theme.interactiveHover : Theme.surface

                    L.RowLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.space2
                        spacing: Theme.space2

                        Icon {
                            name: isDir ? "file-folder" : "file-doc"
                            size: 16
                            color: Theme.textSecondary
                        }
                        Text {
                            variant: "body"
                            text: name
                            color: Theme.textPrimary
                            L.Layout.fillWidth: true
                            elide: Q.Text.ElideRight
                        }
                        Text {
                            variant: "captionSmall"
                            text: isDir ? qsTr("Folder") : (size / 1024).toFixed(0) + " KB"
                            color: Theme.textDisabled
                        }
                    }

                    Q.MouseArea {
                        id: itemMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onDoubleClicked: root.openEntry(Files.path + "/" + name, isDir)
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        onClicked: (mouse) => {
                            if (mouse.button === Qt.RightButton) {
                                root.selectedPath = Files.path + "/" + name
                                fileMenu.popup()
                            } else {
                                root.selectedPath = Files.path + "/" + name
                            }
                        }
                    }
                }
            }
        }

        Divider { orientation: Qt.Horizontal; L.Layout.fillWidth: true }

        Text {
            L.Layout.fillWidth: true
            L.Layout.margins: Theme.space2
            variant: "captionSmall"
            color: Theme.textDisabled
            text: qsTr("%1 items · double-click to open · right-click for actions")
                  .arg(Files.count)
        }
    }

    Dialog {
        id: renameDialog
        title: qsTr("Rename")
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        width: 320
        property string target: ""
        TextField {
            id: renameField
            width: parent.width - Theme.space6 * 2
            anchors.centerIn: parent
            placeholderText: qsTr("New name")
        }
        onAccepted: Files.rename(renameDialog.target, renameField.text)
    }

    Menu {
        id: fileMenu
        Q.ListModel {
            id: fileMenuModel
            ListElement { label: "Open"; iconName: "act-open" }
            ListElement { label: "Rename…"; iconName: "act-edit" }
            ListElement { label: "Copy here"; iconName: "act-copy" }
            ListElement { separator: true }
            ListElement { label: "Move to Trash"; iconName: "file-trash"; destructive: true }
        }
        model: fileMenuModel
        onActivated: (index) => {
            const label = fileMenuModel.get(index).label
            if (label === "Open") {
                root.openEntry(root.selectedPath, false)
            } else if (label === "Move to Trash") {
                Files.trash(root.selectedPath)
            } else if (label === "Rename…") {
                renameDialog.target = root.selectedPath
                renameField.text = root.selectedPath.split("/").pop()
                renameDialog.open()
            } else if (label === "Copy here") {
                Files.copy(root.selectedPath, Files.path)
            }
        }
    }
}
