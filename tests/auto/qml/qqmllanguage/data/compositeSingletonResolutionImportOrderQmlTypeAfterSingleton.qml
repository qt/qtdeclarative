import CompositeYepSingleton
import "compositeSingletonPlainQmlType"

import QtQml

QtObject {
    // The later import provides a plain QML type of the same name. Only the singleton has s().
    property string s: YepSingleton.s ? YepSingleton.s() : "plain QML type"
}
