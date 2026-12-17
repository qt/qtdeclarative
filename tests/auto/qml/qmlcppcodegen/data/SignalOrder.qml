pragma Strict
import QtQml

// Members deliberately not in meta-object order: there, the change signals of
// properties come first, then those of aliases, then the declared signals,
// then the functions.
QtObject {
    id: self

    signal lost()
    property alias aliased: self.count
    function bump(): void { ++count }
    signal found(int value)
    property int count: 0
    property int received: 0

    onLost: received += 1
    onFound: (value) => received += value
}
