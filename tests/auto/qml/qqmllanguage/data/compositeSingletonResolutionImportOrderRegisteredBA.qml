import CompositeRegisteredYepSingleton
import StaticTest

import QtQml

QtObject {
    property string s: YepSingleton.s()
}
