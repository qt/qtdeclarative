import QtQuick
import TestTypes

Item {
    id: root

    property QtObject target: withoutEscape

    // NameHolder has an "escape" property, as the global object has an escape function.
    readonly property QtObject withEscape: NameHolder {
        property string result
    }

    readonly property QtObject withoutEscape: QtObject {
        property string result
    }

    states: State {
        name: "changed"
        PropertyChanges {
            target: root.target
            result: "" + (escape === 0)
        }
    }
}
