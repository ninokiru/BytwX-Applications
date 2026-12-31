import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Media Controls (M5.10) — MPRIS players with transport controls.
Q.Window {
    id: root
    visible: true
    width: 420; height: 320
    title: qsTr("Media Controls")
    color: Theme.background

    Q.Timer {
        interval: 5000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: Mpris.refresh()
    }

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        spacing: Theme.space3

        Text { variant: "heading1"; text: qsTr("Media players"); color: Theme.textPrimary }
        Text {
            variant: "caption"
            visible: Mpris.players.length === 0
            text: qsTr("No players detected — install/launch any MPRIS-capable player.")
            color: Theme.textSecondary
        }

        Q.Repeater {
            model: Mpris.players

            delegate: Surface {
                id: playerCard
                required property string modelData
                L.Layout.fillWidth: true
                height: 96
                radius: Theme.radiusMd
                elevation: 0
                bordered: true

                readonly property var info: Mpris.playerInfo(modelData)

                L.ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.space3
                    spacing: Theme.space1

                    Text { variant: "body"; text: info.identity || playerCard.modelData; color: Theme.textPrimary }
                    Text {
                        variant: "caption"
                        text: (info.title || qsTr("No track")) + (info.artist ? " — " + info.artist : "")
                        color: Theme.textSecondary
                        elide: Q.Text.ElideRight
                        L.Layout.fillWidth: true
                    }
                    L.RowLayout {
                        Button { text: "⏮"; kind: "ghost"; onClicked: Mpris.control(playerCard.modelData, "Previous") }
                        Button { text: info.status === "Playing" ? "⏸" : "▶"; onClicked: Mpris.control(parent.playerCard.modelData, info.status === "Playing" ? "Pause" : "Play") }
                        Button { text: "⏭"; kind: "ghost"; onClicked: Mpris.control(parent.playerCard.modelData, "Next") }
                        Q.Item { L.Layout.fillWidth: true }
                        Text { variant: "captionSmall"; text: info.status || ""; color: Theme.textDisabled }
                    }
                }
            }
        }

        Q.Item { L.Layout.fillHeight: true }
    }
}
