import CompositeYepSingleton
import StaticTest

import QtQml

QtObject {
    // Both StaticTest (C++) and CompositeYepSingleton (QML) provide YepSingleton
    property string s: YepSingleton.s()
}
