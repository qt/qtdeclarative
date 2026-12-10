import QtQuick
import FinalMethods

QtObject {
    property FinalMethodsType a: FinalMethodsType {}
    property int b: a.plain(1)
    property int c: a.count

    function modifiedValue(): int {
        const v = a.makeValue();
        v.add(3);
        return v.value;
    }

    function colorName(): string {
        return a.colorName(Qt.rgba(1, 0, 0, 1));
    }
}
