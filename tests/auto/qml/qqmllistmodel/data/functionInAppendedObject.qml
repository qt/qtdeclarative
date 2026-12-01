import QtQml

QtObject {
    id: root

    property int appendedResult: 0
    property int insertedResult: 0

    property ListModel model: ListModel {
        Component.onCompleted: {
            append({ name: "appended", func: function() { return 1 } })
            insert(0, { name: "inserted", func: function() { return 2 } })
        }
    }

    property Instantiator instantiator: Instantiator {
        model: root.model
        delegate: QtObject {
            required property string name
            required property var func
            Component.onCompleted: {
                if (name === "appended")
                    root.appendedResult = func()
                else
                    root.insertedResult = func()
            }
        }
    }
}
