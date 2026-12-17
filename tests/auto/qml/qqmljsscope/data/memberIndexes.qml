import QtQml

// Members deliberately not in meta-object order: there, regular properties come
// before aliases, and the change signals of regular properties come first, then
// those of aliases, then the declared signals, then the functions.
QtObject {
    id: root

    signal lost()
    property alias aliased: root.count
    function bump(): void { ++count }
    signal found(int value)
    property int count: 0
    property alias name: root.objectName
    function reset(): void { count = 0 }
    property string text

    property QtObject child: QtObject {
        function f(): int { return 1 }
        property alias a: inner.objectName
        signal s()
        property int p
        property QtObject inner: QtObject { id: inner }
    }

    // Aliases keep their document order, also when they target aliases declared after them.
    property QtObject forward: QtObject {
        id: forward
        property alias first: forward.second
        property alias self: forward
        property alias outside: root.objectName
        property alias second: forward.third
        property alias third: forward.objectName
        property int plain
    }
}
