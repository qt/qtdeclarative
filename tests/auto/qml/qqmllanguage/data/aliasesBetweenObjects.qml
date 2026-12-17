import QtQml

QtObject {
    component Base: QtObject {
        property int value: 1
    }

    // Aliases of the two objects target each other's aliases, without forming a cycle:
    // first -> b.value -> a.second -> holder.v and third -> b.plain -> a.second.
    property QtObject a: QtObject {
        id: a
        property alias first: b.value
        property alias second: holder.v
        property alias third: b.plain

        property QtObject holder: QtObject {
            id: holder
            property int v: 2
        }
    }

    property Base b: Base {
        id: b
        // Shadows Base.value.
        property alias value: a.second
        property alias plain: a.second
    }
}
