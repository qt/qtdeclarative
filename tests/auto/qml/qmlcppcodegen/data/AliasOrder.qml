pragma Strict
import QtQml

// Aliases targeting aliases declared after them, and aliases to other objects,
// mixed.
QtObject {
    id: self
    property alias first: self.second
    property alias outside: inner.objectName
    property alias second: self.third
    property alias third: self.objectName
    property int plain

    property QtObject inner: QtObject { id: inner }
}
