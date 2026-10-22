import QtQuick

GridView {
    width: 430
    height: 400
    snapMode: GridView.SnapToRow
    cellWidth: 100
    cellHeight: 100
    model: 100
    delegate: Rectangle {
        required property int index
        width: 100
        height: 100
        color: Qt.rgba(index / 100, 0.3, 0.5, 1)
    }
}
