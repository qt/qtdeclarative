import QtQml

QtObject {
    property int value: 42
    property var other
    function ping() { return value }
}
