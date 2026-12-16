// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

// The anchors of a re-parented child bind to its parent.
import QtQuick

Item {
    id: root
    width: 100
    height: 50
    property string label: root.enabled ? "on" : "off"
    Rectangle {
        objectName: "separator"
        parent: root
        height: 1
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
    }
}
