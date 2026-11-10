// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick
import QtQml

Item {
    id: root
    property bool when: true
    property int source: 1

    Item {
        id: item
        objectName: "target"
        property int a: 5
        property int b: 6
    }

    // Several entries in one Binding. With RestoreNone nothing is restored, but the
    // Binding must still stop updating the target while when is false.
    Binding {
        item.a: root.source
        item.b: root.source * 2
        when: root.when
        restoreMode: Binding.RestoreNone
    }
}
