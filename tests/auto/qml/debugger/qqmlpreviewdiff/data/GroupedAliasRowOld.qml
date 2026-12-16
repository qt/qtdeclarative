// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

// The reloaded file. "box" is an alias to an object of a composite type that is created in a
// descendant of the root. The outer component binds a property of it through the alias.
import QtQuick

Item {
    id: row
    property alias box: innerBox
    property string label: row.enabled ? "on" : "off"
    Item {
        GroupedAliasBox {
            id: innerBox
        }
    }
}
