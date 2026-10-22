import QtQuick

ListView {
    id: view
    width: 400
    height: 300
    orientation: ListView.Horizontal
    snapMode: ListView.SnapOneItem
    model: ListModel {
        id: items
        Component.onCompleted: {
            for (let i = 0; i < 30; ++i)
                append({ name: "item" + i })
        }
    }
    delegate: Rectangle {
        required property string name
        objectName: name
        width: ListView.view.width
        height: ListView.view.height
    }

    function changeModel(change: string) {
        if (change === "insertBefore")
            items.insert(0, { name: "new" })
        else if (change === "removeBefore")
            items.remove(0, 2)
        else if (change === "removeShown")
            items.remove(13)
        else if (change === "moveShown")
            items.move(13, 2, 1)
    }
}
