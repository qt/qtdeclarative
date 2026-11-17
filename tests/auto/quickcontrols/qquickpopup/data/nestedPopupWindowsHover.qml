// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick
import QtQuick.Controls

Window {
    id: root
    // Placed away from the screen edges, so that there is room for popup1 to
    // the left of the window without the positioner having to move it back in.
    x: 300
    y: 200
    width: 400
    height: 400

    property alias rootMouseArea: rootMouseArea
    property alias popup1: popup1
    property alias popup1MouseArea: popup1MouseArea
    property alias popup1BackgroundMouseArea: popup1BackgroundMouseArea
    property alias popup2: popup2
    property alias popup2MouseArea: popup2MouseArea
    property alias popup2BackgroundMouseArea: popup2BackgroundMouseArea

    MouseArea {
        id: rootMouseArea
        anchors.fill: parent
        hoverEnabled: true
    }

    Popup {
        id: popup1
        popupType: Popup.Window
        x: -260
        width: 240
        height: 240
        // Some styles, such as FluentWinUI3, set the individual paddings, which take
        // precedence over padding. Set them all, so that the content fills the popup item.
        leftPadding: 0
        topPadding: 0
        rightPadding: 0
        bottomPadding: 0
        // Negative insets make the background extend past the popup item, and the popup
        // window grows to fit it.
        leftInset: -5
        topInset: -5
        rightInset: -5
        bottomInset: -5

        background: Rectangle {
            MouseArea {
                id: popup1BackgroundMouseArea
                anchors.fill: parent
                hoverEnabled: true
            }
        }

        MouseArea {
            id: popup1MouseArea
            anchors.fill: parent
            hoverEnabled: true
        }

        // Covers the top left corner of popup1, leaving the rest of it exposed.
        Popup {
            id: popup2
            popupType: Popup.Window
            x: 10
            y: 10
            width: 100
            height: 100
            leftPadding: 0
            topPadding: 0
            rightPadding: 0
            bottomPadding: 0
            leftInset: -5
            topInset: -5
            rightInset: -5
            bottomInset: -5

            background: Rectangle {
                MouseArea {
                    id: popup2BackgroundMouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                }
            }

            MouseArea {
                id: popup2MouseArea
                anchors.fill: parent
                hoverEnabled: true
            }
        }
    }
}
