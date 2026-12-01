import QtQml

QtObject {
    id: root

    property string conflictingValue: "unset"

    property ListModel model: ListModel {
        Component.onCompleted: {
            append({ func: "plain string" })
            append({ func: function() { return 3 } })
        }
    }

    property Instantiator instantiator: Instantiator {
        model: root.model
        delegate: QtObject {
            required property int index
            required property var func
            Component.onCompleted: {
                if (index === 1)
                    root.conflictingValue = typeof func === "function" ? "function" : String(func)
            }
        }
    }
}
