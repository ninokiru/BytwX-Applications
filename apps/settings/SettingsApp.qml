import QtQuick as Q
import QtQuick.Controls as C
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls
import BytwX.Layout

// BytwX Settings (Phase 4) — full page set with real daemon integration.
Q.Window {
    id: root
    visible: true
    width: 900; height: 620
    title: qsTr("Settings")
    color: Theme.background

    readonly property var pages: [
        { title: "Appearance", icon: "set-personalize" },
        { title: "Network", icon: "set-network" },
        { title: "Power", icon: "set-power" },
        { title: "Display", icon: "set-display" },
        { title: "Privacy", icon: "set-apps" },
        { title: "About", icon: "st-info" }
    ]

    L.RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            L.Layout.fillHeight: true
            L.Layout.preferredWidth: 220
            model: root.pages
            currentIndex: 0
        }

        Q.Item {
            L.Layout.fillWidth: true
            L.Layout.fillHeight: true

            // --- Appearance ---
            L.ColumnLayout {
                anchors.fill: parent; anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 0

                Text { variant: "heading1"; text: qsTr("Appearance"); color: Theme.textPrimary }

                Text { variant: "heading3"; text: qsTr("Theme mode"); color: Theme.textSecondary }
                L.RowLayout {
                    Radio { text: qsTr("Light"); checked: Platform.setting("theme.mode","system")==="light"
                            onClicked: Platform.setSetting("theme.mode","light") }
                    Radio { text: qsTr("Dark"); checked: Platform.setting("theme.mode","system")==="dark"
                            onClicked: Platform.setSetting("theme.mode","dark") }
                    Radio { text: qsTr("System"); checked: Platform.setting("theme.mode","system")==="system"
                            onClicked: Platform.setSetting("theme.mode","system") }
                }

                Text { variant: "heading3"; text: qsTr("Accent"); color: Theme.textSecondary }
                Q.Grid {
                    columns: 6
                    columnSpacing: Theme.space2; rowSpacing: Theme.space2
                    Q.Repeater {
                        model: ["teal","blue","violet","green","amber","red","pink","cyan","lime","orange","indigo","slate"]
                        delegate: Q.Rectangle {
                            id: sw
                            required property string modelData
                            width: 56; height: 36; radius: Theme.radiusSm
                            color: Platform.setting("theme.accent","teal")===sw.modelData ? Theme.accent : Theme.surfaceRaised
                            border.width: 1; border.color: Theme.border
                            Text { anchors.centerIn: parent; variant:"captionSmall"; text: sw.modelData; color: Theme.textPrimary }
                            Q.MouseArea { anchors.fill: parent; onClicked: Platform.setSetting("theme.accent",sw.modelData) }
                        }
                    }
                }

                Text { variant: "heading3"; text: qsTr("Text scaling"); color: Theme.textSecondary }
                Slider {
                    id: scaleSlider
                    width: 280; from: 0.9; to: 1.5; stepSize: 0.05
                    value: parseFloat(Platform.setting("theme.textScale","1.0"))
                    onMoved: Platform.setSetting("theme.textScale", value.toFixed(2))
                }

                Checkbox {
                    text: qsTr("High contrast")
                    checked: Platform.setting("theme.highContrast",false)===true
                    onClicked: Platform.setSetting("theme.highContrast",!checked)
                }
                Checkbox {
                    text: qsTr("Reduced motion")
                    checked: Platform.setting("theme.reducedMotion",false)===true
                    onClicked: Platform.setSetting("theme.reducedMotion",!checked)
                }
            }

            // --- Network ---
            L.ColumnLayout {
                anchors.fill: parent; anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 1

                Text { variant: "heading1"; text: qsTr("Network"); color: Theme.textPrimary }

                Text {
                    variant: "body"
                    text: Platform.daemonsConnected
                          ? qsTr("Network daemon connected — wired and Wi-Fi managed via NetworkManager.")
                          : qsTr("Network daemon offline.")
                    color: Platform.daemonsConnected ? Theme.textPrimary : Theme.textSecondary
                }

                Text { variant: "heading3"; text: qsTr("Quick actions"); color: Theme.textSecondary }
                L.RowLayout {
                    Button { text: qsTr("Wi-Fi ")+(Platform.wirelessEnabled?qsTr("on"):qsTr("off"))
                             onClicked: Platform.setWirelessEnabled(!Platform.wirelessEnabled) }
                    Button { text: qsTr("Bluetooth ")+(Platform.bluetoothPowered?qsTr("on"):qsTr("off"))
                             visible: Platform.bluetoothAvailable
                             onClicked: Platform.setBluetoothPowered(!Platform.bluetoothPowered) }
                }

                Text {
                    variant: "caption"
                    text: qsTr("Static IP / VPN / hidden-network editing is provided by the network daemon's Scan and ActivateConnection APIs.")
                    color: Theme.textDisabled
                    wrapMode: Q.Text.WordWrap
                    L.Layout.fillWidth: true
                }
            }

            // --- Power ---
            L.ColumnLayout {
                anchors.fill: parent; anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 2

                Text { variant: "heading1"; text: qsTr("Power"); color: Theme.textPrimary }

                Text {
                    variant: "body"
                    visible: Platform.daemonsConnected
                    text: qsTr("Battery: %1% — %2").arg(Platform.batteryPercent).arg(Platform.batteryStatus)
                    color: Theme.textPrimary
                }

                L.RowLayout {
                    visible: Platform.daemonsConnected
                    Button { text: qsTr("Suspend"); onClicked: Platform.suspend() }
                    Button { text: qsTr("Reboot"); kind: "outlined"; onClicked: Platform.reboot() }
                    Button { text: qsTr("Shut down"); kind: "destructive"; onClicked: Platform.shutdown() }
                }
            }

            // --- Display ---
            L.ColumnLayout {
                anchors.fill: parent; anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 3

                Text { variant: "heading1"; text: qsTr("Display"); color: Theme.textPrimary }

                Text {
                    variant: "body"
                    visible: Platform.hasBacklight
                    text: qsTr("Brightness")
                    color: Theme.textSecondary
                }
                Slider {
                    visible: Platform.hasBacklight
                    width: 320; from: 0; to: 100
                    value: Platform.brightness
                    onMoved: Platform.setBrightness(value)
                }
                Text {
                    variant: "body"
                    visible: !Platform.hasBacklight
                    text: qsTr("No controllable backlight detected")
                    color: Theme.textSecondary
                }
            }

            // --- About ---
            // --- Privacy (Phase 5) ---
            L.ColumnLayout {
                anchors.fill: parent; anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 4

                Text { variant: "heading1"; text: qsTr("Privacy"); color: Theme.textPrimary }

                Banner {
                    width: 480; kind: "info"
                    message: qsTr("BytwX collects no telemetry. Network access is opt-in per feature.")
                }

                Text { variant: "heading3"; text: qsTr("Data locations"); color: Theme.textSecondary }
                Text {
                    variant: "body"; color: Theme.textPrimary
                    text: qsTr("Settings: ~/.config/bytwx/
State: ~/.local/state/bytwx/
Cache: ~/.cache/bytwx/")
                }

                Text { variant: "heading3"; text: qsTr("Permissions"); color: Theme.textSecondary }
                Text {
                    variant: "body"; color: Theme.textPrimary
                    text: qsTr("Screen capture: requires user consent per use
Microphone: not accessed by shell
Camera: not accessed by shell")
                }

                Text { variant: "heading3"; text: qsTr("Network access"); color: Theme.textSecondary }
                Text {
                    variant: "body"; color: Theme.textSecondary
                    text: qsTr("Features that access the network (weather, updates) will
always ask before the first connection.")
                }

                Divider { width: 400 }

                Button {
                    text: qsTr("Clear all saved data")
                    kind: "destructive"
                    // Destructive action requires explicit confirmation
                    // (audit P1: the button fired immediately and cleared
                    // less than its label promised).
                    onClicked: clearConfirm.open()
                }

                Text {
                    id: clearResult
                    variant: "body"; color: Theme.textSecondary
                    visible: text.length > 0
                }

                Dialog {
                    id: clearConfirm
                    title: qsTr("Clear all saved data?")
                    standardButtons: C.Dialog.Yes | C.Dialog.Cancel
                    destructiveButton: "Yes"
                    Text {
                        variant: "body"; color: Theme.textPrimary
                        width: parent.implicitWidth - Theme.space6 * 2
                        text: qsTr("This resets appearance settings, deletes notification history (state) and BytwX cache. It cannot be undone.")
                    }
                    onAccepted: {
                        Platform.setSetting("personalization.wallpaper", "")
                        Platform.setSetting("calendar.icsPath", "")
                        clearResult.text = qsTr("Cleared: %1").arg(Platform.clearSavedData())
                    }
                }
            }

            // --- About ---
            L.ColumnLayout {
                anchors.fill: parent; anchors.margins: Theme.space6
                spacing: Theme.space4
                visible: sidebar.currentIndex === 5

                Text { variant: "heading1"; text: qsTr("About BytwX"); color: Theme.textPrimary }
                Text {
                    variant: "body"
                    text: qsTr("BytwX Desktop Environment\nUbuntu 26.04 LTS base\nVersion 0.1.1")
                    color: Theme.textSecondary
                }
            }
        }
    }
}
