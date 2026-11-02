import QtQml
import Test

QtObject {
    id: root

    property int contextProperty: 1
    function contextMethod() { return 1 }

    readonly property QtObject theId: QtObject { id: theId }

    readonly property TestObject scopeProperty: TestObject {
        property int scopeProperty: 1
        scriptString: scopeProperty
    }
    readonly property TestObject scopeMethod: TestObject {
        function scopeMethod() { return 1 }
        scriptString: scopeMethod()
    }
    readonly property TestObject contextObjectProperty: TestObject { scriptString: contextProperty }
    readonly property TestObject contextObjectMethod: TestObject { scriptString: contextMethod() }
    readonly property TestObject idObject: TestObject { scriptString: theId }

    // Neither the scope object nor the context object of these have the names. The names are
    // found in the context of the component that contains the nested component.
    readonly property Component nestedComponent: QtObject {
        readonly property TestObject parentProperty: TestObject { scriptString: contextProperty }
        readonly property TestObject parentMethod: TestObject { scriptString: contextMethod() }
        readonly property TestObject parentId: TestObject { scriptString: theId }
    }
    readonly property QtObject nested: nestedComponent.createObject(null)
    readonly property TestObject parentProperty: nested.parentProperty
    readonly property TestObject parentMethod: nested.parentMethod
    readonly property TestObject parentId: nested.parentId
}
