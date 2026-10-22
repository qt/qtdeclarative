import QtQuick

ListView {
    id: view
    anchors.fill: parent
    orientation: ListView.Horizontal
    snapMode: ListView.SnapOneItem
    highlightRangeMode: ListView.StrictlyEnforceRange
    preferredHighlightBegin: 0
    preferredHighlightEnd: width
    highlightMoveDuration: 600
    highlight: Rectangle { color: "yellow" }
    model: 10
    delegate: Rectangle {
        required property int index
        width: view.width
        height: view.height
        color: Qt.rgba(index / 10, 0.3, 0.5, 1)
    }
}
