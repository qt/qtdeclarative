import StaticTest
import CompositeYepSingleton

import QtQml

QtObject {
    // StaticTest provides a non-singleton C++ type MyObject, CompositeYepSingleton
    // provides a QML singleton MyObject. Only the singleton has a method s().
    property string s: MyObject.s ? MyObject.s() : "StaticTest MyObject type"
}
