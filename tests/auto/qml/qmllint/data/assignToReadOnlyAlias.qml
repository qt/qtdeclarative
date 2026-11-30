import QtQuick

Item {
    component C: Item {
        // aXYZ is an alias to an alias to a property. X, Y and Z tell whether the alias, the
        // alias it points to, and the property are read-only.
        property alias a000: holder.b00
        property alias a001: holder.b01
        property alias a010: holder.b10
        property alias a011: holder.b11
        readonly property alias a100: holder.b00
        readonly property alias a101: holder.b01
        readonly property alias a110: holder.b10
        readonly property alias a111: holder.b11

        // A value type property of a read-only property is read-only, too.
        property alias px: target.pt.x
        property alias readOnlyPx: target.readOnlyPt.x

        // Can't write to an id-only alias
        property alias obj: target

        Item {
            id: holder
            property alias b00: target.p
            property alias b01: target.readOnlyP
            readonly property alias b10: target.p
            readonly property alias b11: target.readOnlyP
        }

        Item {
            id: target
            property int p
            readonly property int readOnlyP: 0
            property point pt
            readonly property point readOnlyPt: Qt.point(0, 0)
        }
    }

    C {
        id: c
        a000: 1
        a001: 1
        a010: 1
        a011: 1
        a100: 1
        a101: 1
        a110: 1
        a111: 1
        px: 1
        readOnlyPx: 1
        obj: null
        Component.onCompleted: c.a100 = 2
    }
}
