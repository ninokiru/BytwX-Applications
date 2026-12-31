import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Software Center (M5.6) — PackageKit: search, install, remove.
Q.Window {
    id: root
    visible: true
    width: 560; height: 480
    title: qsTr("Software Center")
    color: Theme.background

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        spacing: Theme.space3

        L.RowLayout {
            L.Layout.fillWidth: true
            SearchField {
                id: searchField
                L.Layout.fillWidth: true
                placeholderText: qsTr("Search packages…")
                onAccepted: Packages.search(text)
            }
            Button { text: qsTr("Search"); onClicked: Packages.search(searchField.text) }
        }

        Text {
            variant: "caption"
            text: Packages.available
                  ? qsTr("Backend: PackageKit (distribution packages)")
                  : qsTr("PackageKit is not running on this system.")
            color: Packages.available ? Theme.textSecondary : Theme.errorText
        }

        C.ScrollView {
            L.Layout.fillWidth: true
            L.Layout.fillHeight: true
            Q.ListView {
                id: results
                model: resultsModel
                spacing: Theme.space2
                clip: true
                delegate: Surface {
                    width: results.width
                    height: 56
                    radius: Theme.radiusSm
                    elevation: 0
                    bordered: true
                    L.RowLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.space2
                        Text { variant: "body"; text: packageId; L.Layout.fillWidth: true; elide: Q.Text.ElideRight; color: Theme.textPrimary }
                        Button { text: qsTr("Install"); onClicked: Packages.install(packageId) }
                        Button { text: qsTr("Remove"); kind: "outlined"; onClicked: Packages.remove(packageId) }
                    }
                }
            }
        }

        Text { id: statusText; variant: "captionSmall"; color: Theme.textDisabled; L.Layout.fillWidth: true }
    }

    Q.ListModel { id: resultsModel }

    Q.Connections {
        target: Packages
        function onSearchResults(results) {
            resultsModel.clear()
            const arr = results
            for (let i = 0; i < arr.length; ++i) {
                resultsModel.append({ "packageId": String(arr[i][0]) })
            }
        }
        function onJobFinished(ok, info) {
            statusText.text = ok ? qsTr("Done: ") + info : qsTr("Failed")
        }
        function onErrorOccurred(message) {
            statusText.text = message
            statusText.color = Theme.errorText
        }
    }
}
