import QtQml

InlineComponentBase {
    property int extra: 1
    property QtObject ic: InlineComponentBase.IC1 {}
    property QtObject derivedIc: InlineComponentBase.IC1 { property int more: 2 }
    property QtObject nested: QtObject { property int plain: 3 }
}
