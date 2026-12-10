import QtQml
import FinalMethods

QtObject {
    property FinalMethodsType a: FinalMethodsType {}
    property int b: a.plain(1)
}
