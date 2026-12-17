import StaticTest
import CompositeRegisteredYepSingleton

import QtQml

QtObject {
    property string s: YepSingleton.s()
}
