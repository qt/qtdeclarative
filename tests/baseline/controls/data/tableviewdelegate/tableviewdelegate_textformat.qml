import QtQuick
import QtQuick.Controls
import Qt.labs.qmlmodels

Item {
    id: root
    width: 1000
    height: 200

    readonly property var formats: [undefined, Text.PlainText, Text.RichText,
                                    Text.StyledText, Text.AutoText, Text.MarkdownText]

    TableView {
        anchors.fill: parent
        anchors.margins: 10
        columnWidthProvider: function(column) { return 160 }
        model: TableModel {
            TableModelColumn { display: "c0" }
            TableModelColumn { display: "c1" }
            TableModelColumn { display: "c2" }
            TableModelColumn { display: "c3" }
            TableModelColumn { display: "c4" }
            TableModelColumn { display: "c5" }
            rows: ["<b>Bold</b> and <i>italic</i>", "1 < 2 and 3 > 2", "**Bold** and *italic*"].map(
                      s => ({ c0: s, c1: s, c2: s, c3: s, c4: s, c5: s }))
        }
        delegate: TableViewDelegate {
            textFormat: root.formats[column]
        }
    }
}
