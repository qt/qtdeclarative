import QtQml
import TestTypes

QtObject {
    property QtObject holder: FinalMethodsType { id: finalObject }
    property int plainResult: finalObject.plain(5)
    property int countResult: finalObject.count
    property int valueResult: {
        const v = finalObject.makeValue();
        v.add(3);
        return v.value;
    }
    property string colorResult: finalObject.colorName(Qt.rgba(1, 0, 0, 1))
}
