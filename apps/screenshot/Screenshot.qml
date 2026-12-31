import QtQuick as Q
import QtCore
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Screenshot (M5.5, Experimental) — fullscreen capture with save/copy.
Q.Window {
    id: root
    visible: true
    width: 420; height: 240
    title: qsTr("Screenshot")
    color: Theme.background

    property string lastPath: ""

    function capture() {
        const screen = root.screen
        const grab = screen.grabWindow(0)
        const path = StandardPaths.writableLocation(StandardPaths.PicturesLocation)
                     + "/bytwx-screenshot-" + new Date().toISOString().replace(/[:.]/g, "-") + ".png"
        grab.saveToFile(path)
        root.lastPath = path
        statusText.text = qsTr("Saved: %1").arg(path)
    }

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        spacing: Theme.space3

        Text {
            variant: "heading2"
            text: qsTr("Screenshot — Experimental")
            color: Theme.textPrimary
        }
        Text {
            variant: "caption"
            text: qsTr("Fullscreen capture. Wayland support coming.")
            color: Theme.textSecondary
            wrapMode: Q.Text.WordWrap
            L.Layout.fillWidth: true
        }
        Button { text: qsTr("Capture screen"); onClicked: root.capture() }
        Text {
            id: statusText
            variant: "captionSmall"
            color: Theme.textDisabled
            L.Layout.fillWidth: true
            elide: Q.Text.ElideMiddle
        }
    }
}
