import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Terminal (M5.3) — single session, prompt line, scrollback.
Window {
    id: root

    visible: true
    width: 780
    height: 480
    title: qsTr("Terminal")
    color: Theme.background

    readonly property string buffer: ""

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space3
        spacing: Theme.space2

        C.ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Q.TextArea {
                id: output
                readOnly: true
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.sizeMono
                color: Theme.textPrimary
                wrapMode: Q.TextArea.WrapAnywhere
                text: ""
            }
        }

        L.RowLayout {
            Layout.fillWidth: true
            spacing: Theme.space2

            Text { variant: "mono"; text: "$"; color: Theme.accent }
            TextField {
                id: input
                Layout.fillWidth: true
                placeholderText: qsTr("Type a command…")
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.sizeMono
                onAccepted: {
                    Shell.write(input.text)
                    input.clear()
                }
            }
        }
    }

    Connections {
        target: Shell
        function onOutputReady(text) {
            output.append(text)
            scroll.ScrollBar.vertical.position = 1.0
        }
    }

    Component.onCompleted: Shell.start()
    onClosing: Shell.terminate()
}
