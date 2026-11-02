import QtQml
import Test

// Same layout as idInOtherComponent.qml, so that the components have the same object indices.
// The components that have a script string there have an id here.
QtObject {
    readonly property QtObject theName: QtObject { objectName: "other document" }
    readonly property QtObject otherScope: QtObject {}

    readonly property Component parentContext: Component {
        TestObject { id: theName }
    }
    readonly property Component parentContextId: Component {
        TestObject {}
    }

    readonly property Component property: Component {
        TestObject { id: scriptStringError }
    }
    readonly property Component propertyId: Component {
        TestObject {}
    }

    readonly property Component method: Component {
        TestObject { id: testMethod }
    }
    readonly property Component methodId: Component {
        TestObject {}
    }
}
