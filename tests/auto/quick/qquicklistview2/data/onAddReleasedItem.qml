// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick

ListView {
    id: view
    width: 240
    height: 320

    property var addedDelegates: []

    function populate() {
        for (let i = 0; i < 50; ++i)
            listModel.append({ value: i })
    }

    model: ListModel {
        id: listModel
    }

    delegate: Rectangle {
        required property int index
        required property int value
        width: view.width
        height: 10

        ListView.onAdd: view.addedDelegates.push(value)
        Component.onCompleted: {
            if (index === 1)
                view.positionViewAtEnd()
        }
    }
}
