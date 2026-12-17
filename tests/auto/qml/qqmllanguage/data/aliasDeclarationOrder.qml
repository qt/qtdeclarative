import QtQml

QtObject {
    component Aliases: QtObject {
        id: root

        // Aliases targeting aliases declared after them, and aliases to other objects, mixed.
        property alias first: root.second
        default property alias content: holder.items
        property alias outside: holder.objectName
        property alias second: root.third
        property alias third: root.objectName
        property int plain

        property QtObject holder: QtObject {
            id: holder
            property list<QtObject> items
        }
    }

    property Aliases aliases: Aliases {
        QtObject { objectName: "child" }
    }
}
