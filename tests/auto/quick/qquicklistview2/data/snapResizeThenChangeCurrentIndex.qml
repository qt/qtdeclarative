import QtQuick

Item {
    width: 400
    height: 300

    ListView {
        id: view
        objectName: "list"
        width: 400
        height: 300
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
            width: ListView.view.width
            height: ListView.view.height
            color: Qt.rgba(index / 10, 0.3, 0.5, 1)
        }
    }
}
