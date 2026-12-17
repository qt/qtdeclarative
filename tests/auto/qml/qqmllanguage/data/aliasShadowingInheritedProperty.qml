import QtQml

QtObject {
    component Base: QtObject {
        property int value: 1
    }

    // Targets the alias on the object below, which is declared and resolved later.
    property QtObject other: QtObject {
        property alias foo: derived.value
    }

    property Base derived: Base {
        id: derived

        // Targets the alias declared after it, which shadows Base.value.
        property alias foo: derived.value
        property alias value: holder.v

        property QtObject holder: QtObject {
            id: holder
            property int v: 2
        }
    }
}
