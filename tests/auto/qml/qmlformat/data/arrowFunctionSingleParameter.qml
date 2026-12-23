

import QtQml

QtObject {
    property var regular: (a) => a
    property var defaultValue: (a = 1) => a
    property var rest: (...a) => a
}
