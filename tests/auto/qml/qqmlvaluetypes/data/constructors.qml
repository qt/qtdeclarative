import QtQuick as Q

Q.QtObject {
    property var point: new Q.point()
    property var size: new Q.size()
    property var rect: new Q.rect()
    property var color: new Q.color()
    property var vector2d: new Q.vector2d()
    property var vector3d: new Q.vector3d()
    property var vector4d: new Q.vector4d()
    property var quaternion: new Q.quaternion()
    property var matrix4x4: new Q.matrix4x4()
    property var matrix4x4FromObject: new Q.matrix4x4({ m11: 2, m22: 3, m33: 4, m44: 5 })
    property string matrix4x4String: (new Q.matrix4x4()).toString()
    property var font: new Q.font()
    property var easeCurve: new Q.easingCurve()
}
