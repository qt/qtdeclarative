import QtQuick

Item {
    width: 400
    height: 300

    GridView {
        id: view
        objectName: "grid"
        width: 400
        height: 300
        flow: GridView.FlowTopToBottom
        cellWidth: width
        cellHeight: height
        snapMode: GridView.SnapOneRow
        highlightRangeMode: GridView.StrictlyEnforceRange
        preferredHighlightBegin: 0
        preferredHighlightEnd: width
        highlightMoveDuration: 600
        highlight: Rectangle { color: "yellow" }
        model: 10
        delegate: Rectangle {
            required property int index
            width: GridView.view.cellWidth
            height: GridView.view.cellHeight
            color: Qt.rgba(index / 10, 0.3, 0.5, 1)
        }
    }
}
