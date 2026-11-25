// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick

// Many small changes far apart from each other
Item {
    width: 480; height: 360
    property int frames: 12
    property int tolerance: 0
    property int movers: dots.count

    Rectangle { anchors.fill: parent; color: "#e8e8f0" }
    Repeater {
        model: 96
        Rectangle {
            required property int index
            x: (index % 12) * 40 + 7; y: Math.floor(index / 12) * 45 + 9.4
            width: 24; height: 4.6
            color: index % 3 ? "#506070" : "#80a04080"
        }
    }
    Repeater {
        id: dots
        model: 48
        Rectangle { width: 3; height: 2; color: "#c02020" }
    }

    function step(f) {
        for (let i = 0; i < dots.count; ++i) {
            const d = dots.itemAt(i) as Rectangle
            d.x = (i % 8) * 60 + 20 + f * 0.4
            d.y = Math.floor(i / 8) * 60 + 25 + (i % 3) * 0.3 + f * 0.3
        }
    }
}
