import QtQuick as Q
import QtQuick.Layouts as L
import QtQuick.Dialogs as D
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Archive Manager (M5.7) — create/extract via tar/zip (arg arrays).
Q.Window {
    id: root
    visible: true
    width: 460; height: 280
    title: qsTr("Archive Manager")
    color: Theme.background

    D.FileDialog { id: pickArchive; title: qsTr("Pick archive"); onAccepted: archiveField.text = pickArchive.selectedFile.toString().replace("file://","") }
    D.FileDialog { id: pickDest; title: qsTr("Extract to"); fileMode: D.FileDialog.Directory; onAccepted: Archives.extract(archiveField.text, pickDest.selectedFile.toString().replace("file://","")) }

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        spacing: Theme.space3

        Text { variant: "heading2"; text: qsTr("Extract archive"); color: Theme.textPrimary }
        TextField { id: archiveField; L.Layout.fillWidth: true; placeholderText: qsTr("Path to .zip / .tar.gz…") }
        L.RowLayout {
            Button { text: qsTr("Browse…"); kind: "ghost"; onClicked: pickArchive.open() }
            Button { text: qsTr("Extract…"); onClicked: pickDest.open() }
            Q.Item { L.Layout.fillWidth: true }
            Progress { width: 100; visible: Archives.busy; indeterminate: true }
        }

        Divider { orientation: Qt.Horizontal; L.Layout.fillWidth: true }

        Text { variant: "heading2"; text: qsTr("Create archive"); color: Theme.textPrimary }
        L.RowLayout {
            Button { text: qsTr("New .tar.gz of Home Documents"); kind: "outlined"
                     onClicked: Archives.createTarGz(StandardPaths.writableLocation(StandardPaths.HomeLocation) + "/archive.tar.gz",
                                                     [StandardPaths.writableLocation(StandardPaths.HomeLocation) + "/Documents"]) }
        }
        Text { id: statusText; variant: "captionSmall"; color: Theme.textDisabled; L.Layout.fillWidth: true }
    }

    Q.Connections {
        target: Archives
        function onFinished(ok, errorText) {
            statusText.text = ok ? qsTr("Done.") : qsTr("Failed: ") + errorText
            statusText.color = ok ? Theme.textDisabled : Theme.errorText
        }
    }
}
