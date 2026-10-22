import QtQuick

ListView {
    objectName: "list"
    anchors.fill: parent
    snapMode: ListView.SnapOneItem
    preferredHighlightBegin: 0
    preferredHighlightEnd: orientation === ListView.Horizontal ? width : height
    highlightMoveDuration: 0
    model: 10
    delegate: Rectangle {
        required property int index
        objectName: "delegate" + index
        width: ListView.view.width
        height: ListView.view.height
        color: Qt.rgba(0.2 + index * 0.08, 0.3, 0.5, 1)
    }
}
