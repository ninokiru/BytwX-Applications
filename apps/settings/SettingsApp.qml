import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls
import BytwX.Layout

// BytwX Settings (M5.1) — sidebar pages: Appearance (theme engine), Power,
// Display (brightness), About. All real daemons; pages hide when absent.
Window {
    id: root
    visible: true
    width: 860; height: 600
    title: qsTr("Settings")
    color: Theme.background

    readonly property var pages: [
        { title: "Appearance", icon: "set-personalize" },
        { title: "Power", icon: "set-power" },
        { title: "Display", icon: "set-display" },
        { title: "About", icon: "st-info" }
    ]

    L.RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: 220
            model: root.pages
            currentIndex: 0
        }

        Q.Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            L.ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 0

                Text { variant: "heading1"; text: qsTr("Appearance"); color: Theme.textPrimary }

                Text { variant: "heading3"; text: qsTr("Theme mode"); color: Theme.textSecondary }
                L.RowLayout {
                    Radio { text: qsTr("Light"); checked: Platform.setting("theme.mode", "system") === "light"
                            onClicked: Platform.setSetting("theme.mode", "light") }
                    Radio { text: qsTr("Dark"); checked: Platform.setting("theme.mode", "system") === "dark"
                            onClicked: Platform.setSetting("theme.mode", "dark") }
                    Radio { text: qsTr("System"); checked: Platform.setting("theme.mode", "system") === "system"
                            onClicked: Platform.setSetting("theme.mode", "system") }
                }

                Text { variant: "heading3"; text: qsTr("Accent"); color: Theme.textSecondary }
                Q.Grid {
                    columns: 6
                    columnSpacing: Theme.space2
                    rowSpacing: Theme.space2
                    Repeater {
                        model: ["teal","blue","violet","green","amber","red","pink","cyan","lime","orange","indigo","slate"]
                        delegate: Q.Rectangle {
                            id: accentCell
                            required property string modelData
                            width: 64; height: 40
                            radius: Theme.radiusSm
                            color: Platform.setting("theme.accent", "teal") === accentCell.modelData
                                   ? Theme.accent : Theme.surfaceRaised
                            border.width: 1
                            border.color: Theme.border
                            Text {
                                anchors.centerIn: parent
                                variant: "captionSmall"
                                text: accentCell.modelData
                                color: Theme.textPrimary
                            }
                            Q.MouseArea {
                                anchors.fill: parent
                                onClicked: Platform.setSetting("theme.accent", accentCell.modelData)
                            }
                        }
                    }
                }

                Checkbox {
                    text: qsTr("High contrast")
                    checked: Platform.setting("theme.highContrast", false) === true
                    onClicked: Platform.setSetting("theme.highContrast", !checked)
                }
            }

            L.ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 1

                Text { variant: "heading1"; text: qsTr("Power"); color: Theme.textPrimary }
                Text {
                    variant: "body"
                    visible: Platform.daemonsConnected
                    text: qsTr("Battery: %1% — %2").arg(Platform.batteryPercent).arg(Platform.batteryStatus)
                    color: Theme.textPrimary
                }
                Text {
                    variant: "body"
                    visible: !Platform.daemonsConnected
                    text: qsTr("Platform daemons offline — power actions unavailable.")
                    color: Theme.textSecondary
                }
                L.RowLayout {
                    visible: Platform.daemonsConnected
                    Button { text: qsTr("Suspend"); onClicked: Platform.suspend() }
                    Button { text: qsTr("Reboot"); kind: "outlined"; onClicked: Platform.reboot() }
                    Button { text: qsTr("Shut down"); kind: "destructive"; onClicked: Platform.shutdown() }
                }
            }

            L.ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 2

                Text { variant: "heading1"; text: qsTr("Display"); color: Theme.textPrimary }
                Text {
                    variant: "body"
                    visible: Platform.hasBacklight
                    text: qsTr("Brightness")
                    color: Theme.textSecondary
                }
                Slider {
                    visible: Platform.hasBacklight
                    width: 320
                    from: 0; to: 100
                    value: Platform.brightness
                    onMoved: Platform.setBrightness(value)
                }
                Text {
                    variant: "body"
                    visible: !Platform.hasBacklight
                    text: qsTr("No controllable backlight detected (external displays: DDC/CI planned).")
                    color: Theme.textSecondary
                }
            }

            L.ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 3

                Text { variant: "heading1"; text: qsTr("About BytwX"); color: Theme.textPrimary }
                Text {
                    variant: "body"
                    text: qsTr("BytwX Desktop Environment — independent Linux desktop.\nApplications v0.1.0 · Design System v0.1.0")
                    color: Theme.textSecondary
                }
            }
        }
    }
}
