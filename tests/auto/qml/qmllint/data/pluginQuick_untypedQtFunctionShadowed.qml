import QtQuick
import ShadowsColor
import QtQuick as QQ

Item {
    property color a: Qt.rgba(1, 0, 0, 1)
    property color b: QQ.Color.rgba(1, 0, 0, 1)

    Color { color: "red" }
}
