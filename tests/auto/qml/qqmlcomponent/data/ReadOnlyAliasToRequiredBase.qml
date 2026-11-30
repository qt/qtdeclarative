import QtQuick

Item {
    readonly property alias ialias: sub.i

    Item {
        id: sub
        required property int i
    }
}
