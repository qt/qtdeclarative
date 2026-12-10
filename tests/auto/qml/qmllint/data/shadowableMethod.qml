import QtQml
import FinalMethods

QtObject {
    property PlainMethodsType a: PlainMethodsType {}
    property int b: a.plain(1)
}
