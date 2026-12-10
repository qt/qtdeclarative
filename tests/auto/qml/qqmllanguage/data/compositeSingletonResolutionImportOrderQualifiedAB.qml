import StaticTest as N
import CompositeYepSingleton as N

import QtQml

QtObject {
    // Both StaticTest (C++) and CompositeYepSingleton (QML) provide YepSingleton
    property string s: N.YepSingleton.s()
}
