import QtQuick

ListView {
    id: root
    width: 200
    height: 200
    reuseItems: true

    property ListModel modelA: ListModel {}
    property ListModel modelB: ListModel {}

    Component.onCompleted: {
        for (let i = 0; i < 100; ++i) {
            modelA.append({ name: "A" + i })
            modelB.append({ name: "B" + i })
        }
        model = modelA
    }

    delegate: Text {
        required property int index
        required property string name
        width: ListView.view.width
        height: 20
        text: name
    }
}
