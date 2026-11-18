// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window

    readonly property int explicitWidth: processTable.implicitWidth + 2 * processTable.anchors.margins
    readonly property int explicitHeight: processTable.implicitHeight + 2 * processTable.anchors.margins

    width: window.explicitWidth
    height: window.explicitHeight
    maximumWidth: window.explicitWidth
    maximumHeight: window.explicitHeight
    visible: true
    title: qsTr("Process Viewer - SortFilterProxyModel Usage")

    //! [main]
    ProcessModel {
        id: processModel
    }

    ProcessTable {
        id: processTable
        anchors.fill: parent
        anchors.margins: 8
        sourceModel: processModel
    }
    //! [main]
}
