import QtQml
import Test

QtObject {
    readonly property QtObject theName: QtObject { objectName: "parent context" }
    readonly property QtObject otherScope: QtObject {}

    // None of the component roots declares any properties, signals or methods. Therefore, they
    // all share the property cache of TestObject. Their contexts are internal, but only the ones
    // with "Id" in their names have ids.

    readonly property Component parentContext: Component {
        TestObject { scriptString: theName }
    }
    readonly property Component parentContextId: Component {
        TestObject { id: theName }
    }

    readonly property Component property: Component {
        TestObject { scriptString: scriptStringError }
    }
    readonly property Component propertyId: Component {
        TestObject { id: scriptStringError }
    }

    readonly property Component method: Component {
        TestObject { scriptString: testMethod }
    }
    readonly property Component methodId: Component {
        TestObject { id: testMethod }
    }
}
