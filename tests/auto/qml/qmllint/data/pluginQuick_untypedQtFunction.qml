import QtQuick

Item {
    property color a: Qt.rgba(1, 0, 0, 1)
    property color b: Qt.darker("red", 1.5)
    property vector3d c: Qt.vector3d(1, 2, 3)
    property font d: Qt.font({ family: "x" })
    property point e: Qt.point(1, 2)
    property color f: Color.rgba(1, 0, 0, 1)
    property vector3d g: ({ x: 1, y: 2, z: 3 })
    property color h: Qt.darker("red")
    property color i: Qt.rgba(1, 0, 0)
}
