import "compositeSingletonPlainQmlType"
import CompositeYepSingleton

import QtQml

QtObject {
    property string s: YepSingleton.s ? YepSingleton.s() : "plain QML type"
}
