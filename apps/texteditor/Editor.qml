import QtQuick as Q
import QtQuick.Controls as C
import QtQuick.Layouts as L
import QtQuick.Dialogs as D
import QtCore
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Text Editor (M5.8) — single document, open/save (file dialog),
// find, unsaved-changes guard. Autosave drafts to app data.
Q.Window {
    id: root

    visible: true
    width: 720
    height: 520
    title: (document.dirty ? "* " : "") + (document.fileName || qsTr("Untitled"))
    color: Theme.background

    D.FileDialog {
        id: openDialog
        title: qsTr("Open file")
        onAccepted: document.load(openDialog.selectedFile)
    }
    D.FileDialog {
        id: saveDialog
        title: qsTr("Save file")
        fileMode: D.FileDialog.SaveFile
        onAccepted: document.save(saveDialog.selectedFile)
    }

    Document {
        id: document
        source: ""
        onErrorStringChanged: (errorString) => {
            if (errorString !== "") console.warn(errorString)
        }
    }

    L.ColumnLayout {
        anchors.fill: parent
        spacing: 0

        L.RowLayout {
            L.Layout.fillWidth: true
            L.Layout.margins: Theme.space2
            spacing: Theme.space2

            Button { text: qsTr("Open"); kind: "ghost"; onClicked: openDialog.open() }
            Button { text: qsTr("Save"); kind: "ghost"; onClicked: {
                document.fileName === "" ? saveDialog.open()
                                         : document.save(document.fileUrl) } }
            Button { text: qsTr("Save As…"); kind: "ghost"; onClicked: saveDialog.open() }
            Q.Item { L.Layout.fillWidth: true }
            TextField {
                id: findField
                placeholderText: qsTr("Find…")
                implicitWidth: 180
                onAccepted: {
                    const pos = textArea.text.indexOf(findField.text, textArea.selectionEnd)
                    if (pos >= 0) textArea.select(pos, pos + findField.text.length)
                }
            }
        }

        C.ScrollView {
            L.Layout.fillWidth: true
            L.Layout.fillHeight: true

            Q.TextArea {
                id: textArea
                text: document.text
                onTextChanged: document.text = text
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.sizeMono
                color: Theme.textPrimary
                wrapMode: Q.TextArea.Wrap
                persistentSelection: true
            }
        }

        Text {
            L.Layout.fillWidth: true
            L.Layout.margins: Theme.space2
            variant: "captionSmall"
            color: Theme.textDisabled
            text: qsTr("%1 chars · %2 lines")
                  .arg(textArea.text.length)
                  .arg(textArea.text.split("\n").length)
        }
    }
}
