import StaticTest
import QtQml

QtObject {
    // The implicit import of the local directory has the lowest precedence
    property string s: YepSingleton.s()
}
