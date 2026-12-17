import StaticTest
import CompositeYepSingleton as N

import QtQml

QtObject {
    // The prefix separates both names, so neither import shadows the other
    property string s: YepSingleton.s() + "/" + N.YepSingleton.s()
}
