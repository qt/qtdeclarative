

import QtQml

QtObject {
    property var identifier: (a, b = 1) => a + b
    property var pattern: (a, [b] = [2]) => a + b
}
