// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import Qt.labs.StyleKit
import Qt.labs.StyleKit.impl

T.SplitView {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    leftPadding: styleReader.leftPadding
    rightPadding: styleReader.rightPadding
    topPadding: styleReader.topPadding
    bottomPadding: styleReader.bottomPadding

    leftInset: styleReader.background.leftMargin
    rightInset: styleReader.background.rightMargin
    topInset: styleReader.background.topMargin
    bottomInset: styleReader.background.bottomMargin

    spacing: styleReader.spacing

    StyleVariation.controlType: styleReader.controlType
    StyleReader {
        id: styleReader
        controlType: StyleReader.SplitView
        enabled: control.enabled
        focused: control.activeFocus
        hovered: control.hovered
        palette: control.palette
        vertical: control.orientation === Qt.Vertical
    }

    // Wrap the handle in an Item, since its visibility is set in two places:
    // QQuickSplitView hides handles next to hidden items, and HandleDelegate
    // binds it to the style. With the wrapper, the template sets the outer item
    // and the style sets the inner one.
    handle: Item {
        id: handleItem
        implicitWidth: handleDelegate.implicitWidth
        implicitHeight: handleDelegate.implicitHeight

        HandleDelegate {
            id: handleDelegate
            anchors.fill: parent
            quickControl: control
            handleStyle: handleReader.handle
        }

        // Each handle has its own hovered/pressed state (SplitHandle attached
        // properties), separate from the control's, so it needs its own reader.
        StyleReader {
            id: handleReader
            controlType: StyleReader.SplitView
            enabled: control.enabled
            hovered: handleItem.T.SplitHandle.hovered
            pressed: handleItem.T.SplitHandle.pressed
            palette: control.palette
            vertical: control.orientation === Qt.Vertical
        }
    }

    background: BackgroundDelegate {
        quickControl: control
        backgroundStyle: styleReader.background
    }
}
