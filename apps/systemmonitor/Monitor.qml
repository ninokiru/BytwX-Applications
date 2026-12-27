import QtQuick as Q
import QtQuick.Layouts as L
import QtQuick.Controls as C
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX System Monitor (M5.4) — live /proc data: CPU, memory, processes, kill.
Window {
    id: root
    visible: true
    width: 760; height: 540
    title: qsTr("System Monitor")
    color: Theme.background

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        spacing: Theme.space3

        L.RowLayout {
            Layout.fillWidth: true
            spacing: Theme.space4

            Group {
                Layout.fillWidth: true
                title: "CPU"
                Text {
                    variant: "heading1"
                    text: Math.round(Processes.cpuPercent) + "%"
                    color: Theme.textPrimary
                }
            }
            Group {
                Layout.fillWidth: true
                title: "MEMORY"
                Text {
                    variant: "heading1"
                    text: (Processes.memUsedKb / 1024 / 1024).toFixed(1) + " / " +
                          (Processes.memTotalKb / 1024 / 1024).toFixed(1) + " GB"
                    color: Theme.textPrimary
                }
            }
        }

        Text { variant: "heading2"; text: qsTr("Processes") ; color: Theme.textPrimary }

        C.ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: list
                model: Processes
                clip: true
                spacing: 2

                header: L.RowLayout {
                    width: list.width
                    Text { variant: "label"; text: qsTr("PID"); Layout.preferredWidth: 70; color: Theme.textSecondary }
                    Text { variant: "label"; text: qsTr("Name"); Layout.fillWidth: true; color: Theme.textSecondary }
                    Text { variant: "label"; text: qsTr("CPU %"); Layout.preferredWidth: 60; color: Theme.textSecondary }
                    Text { variant: "label"; text: qsTr("Memory"); Layout.preferredWidth: 90; color: Theme.textSecondary }
                    Item { Layout.preferredWidth: 70 }
                }

                delegate: Surface {
                    width: list.width
                    height: 40
                    radius: Theme.radiusSm
                    elevation: 0
                    bordered: true

                    L.RowLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.space2
                        Text { variant: "mono"; text: pid; Layout.preferredWidth: 70; color: Theme.textSecondary }
                        Text { variant: "body"; text: name; Layout.fillWidth: true; elide: Q.Text.ElideRight; color: Theme.textPrimary }
                        Text { variant: "body"; text: cpuPercent.toFixed(1); Layout.preferredWidth: 60; color: Theme.textSecondary }
                        Text {
                            variant: "body"
                            text: rssKb > 1048576 ? (rssKb/1048576).toFixed(1)+" GB" : (rssKb/1024).toFixed(0)+" MB"
                            Layout.preferredWidth: 90
                            color: Theme.textSecondary
                        }
                        Button {
                            text: qsTr("End")
                            kind: "destructive"
                            onClicked: Processes.terminate(pid)
                        }
                    }
                }
            }
        }
    }
}
