import QtQuick

GridView {
    id: view
    property bool hasHeader: false
    readonly property bool horizontalFlow: flow === GridView.FlowTopToBottom

    anchors.fill: parent
    // One row per page along the flow, two cells across it.
    cellWidth: horizontalFlow ? width : width / 2
    cellHeight: horizontalFlow ? height / 2 : height
    preferredHighlightBegin: 0
    preferredHighlightEnd: horizontalFlow ? cellWidth : cellHeight
    highlightMoveDuration: 0
    model: 40
    header: hasHeader ? headerComponent : null

    Component {
        id: headerComponent
        Rectangle {
            width: view.horizontalFlow ? 50 : view.width
            height: view.horizontalFlow ? view.height : 50
            color: "gray"
        }
    }

    delegate: Rectangle {
        required property int index
        width: view.cellWidth
        height: view.cellHeight
        color: Qt.rgba(index / 40, 0.3, 0.5, 1)
    }
}
