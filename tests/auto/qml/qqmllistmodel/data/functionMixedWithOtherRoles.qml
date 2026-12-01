import QtQml

QtObject {
    id: root

    property string name
    property int number
    property bool flag
    property int result: 0

    property ListModel model: ListModel {
        Component.onCompleted: {
            append({ name: "mixed", func: function() { return 7 }, number: 42, flag: true })
        }
    }

    property Instantiator instantiator: Instantiator {
        model: root.model
        delegate: QtObject {
            required property string name
            required property var func
            required property int number
            required property bool flag
            Component.onCompleted: {
                root.name = name
                root.number = number
                root.flag = flag
                root.result = func()
            }
        }
    }
}
