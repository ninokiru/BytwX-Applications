import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Calculator (M5.9) — expression input, live result, history.
Q.Window {
    id: root

    visible: true
    width: 340
    height: 480
    title: qsTr("Calculator")
    color: Theme.background

    property string expression: ""
    property string result: ""

    function evaluate() {
        const out = Calculator.evaluate(expression)
        if (out.error === "") {
            result = String(out.value)
            if (result !== "") {
                historyModel.insert(0, { "expr": expression, "value": result })
            }
        } else {
            result = out.error
        }
    }

    Q.ListModel { id: historyModel }

    // Parser bridge (C++).
    Q.QtObject {
        id: engineBridge
        property var evaluateFn: null
    }

    L.ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        spacing: Theme.space3

        Surface {
            L.Layout.fillWidth: true
            height: 84
            radius: Theme.radiusMd
            elevation: 0
            bordered: true

            Q.Column {
                anchors.fill: parent
                anchors.margins: Theme.space3
                spacing: 2

                Text {
                    variant: "mono"
                    text: root.expression === "" ? "0" : root.expression
                    color: Theme.textSecondary
                    elide: Q.Text.ElideLeft
                    width: parent.width
                    horizontalAlignment: Q.Text.AlignRight
                }
                Text {
                    variant: "heading2"
                    text: root.result
                    color: Theme.textPrimary
                    elide: Q.Text.ElideRight
                    width: parent.width
                    horizontalAlignment: Q.Text.AlignRight
                }
            }
        }

        Q.GridView {
            id: history
            L.Layout.fillWidth: true
            L.Layout.preferredHeight: 72
            model: historyModel
            visible: historyModel.count > 0
            clip: true
            cellWidth: width / 2
            cellHeight: 32
            delegate: Text {
                variant: "caption"
                color: Theme.textSecondary
                text: expr + " = " + value
                elide: Q.Text.ElideRight
                width: history.cellWidth
            }
        }

        Q.Grid {
            columns: 4
            columnSpacing: Theme.space2
            rowSpacing: Theme.space2
            L.Layout.fillWidth: true
            L.Layout.fillHeight: true

            Q.Repeater {
                model: [
                    "C", "(", ")", "/",
                    "7", "8", "9", "*",
                    "4", "5", "6", "-",
                    "1", "2", "3", "+",
                    "0", ".", "^", "="
                ]

                delegate: Button {
                    required property string modelData
                    L.Layout.fillWidth: true
                    L.Layout.fillHeight: true
                    text: modelData
                    kind: modelData === "=" ? "filled"
                        : (modelData === "C" ? "destructive" : "outlined")
                    font.pixelSize: Theme.sizeHeading3
                    onClicked: {
                        if (modelData === "=") {
                            root.evaluate()
                        } else if (modelData === "C") {
                            root.expression = ""
                            root.result = ""
                        } else {
                            root.expression += modelData
                        }
                    }
                }
            }
        }
    }
}
