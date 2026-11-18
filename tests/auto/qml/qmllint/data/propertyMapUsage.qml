import QtQuick
import org.kde.foo

Item {

    width: t.map["width"]
    height: t.map.height

    x: t.derivedMap["x"]
    y: t.derivedMap.y

    property var mapKeys: t.map.keys()
    property var derivedMapKeys: t.derivedMap.keys()
    property string mapObjectName: t.map.objectName

    Component.onCompleted: {
        t.map.valueChanged.connect((key, value) => console.log(key, value))
    }

    Thing {
        id: t
    }
}
