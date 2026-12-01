// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 400
    height: 400

    property alias contextMenu: contextMenu

    Menu {
        id: contextMenu
        objectName: "menu"
        popupType: Popup.Native

        Action {
            objectName: text
            text: "action1"
            icon.source: Qt.resolvedUrl("nativeIcon.png")
        }

        Menu {
            id: subMenu
            objectName: "subMenu"
            title: objectName
            popupType: Popup.Native
            icon.source: Qt.resolvedUrl("nativeIcon.png")

            Action {
                objectName: text
                text: "subAction1"
                icon.source: Qt.resolvedUrl("nativeIcon.png")
            }
        }
    }
}
