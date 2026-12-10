import StaticTest
import CompositeYepSingleton

import QtQml

QtObject {
    // Both StaticTest (C++) and CompositeYepSingleton (QML) provide YepSingleton
    property string s: YepSingleton.s()
}
