import QtQuick
import QtQuick.Shapes.DesignHelpers

Rectangle {
    width: 320
    height: 240
    color: "white"

    EllipseShape {
        objectName: "ellipseShape"
        x: 60
        y: 60
        width: 100
        height: 100
        borderMode: EllipseShape.Inside
        fillColor: "transparent"
        strokeColor: "red"
        strokeWidth: 2
    }
}
