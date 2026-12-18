// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick
import QtQuick.Controls.Windows

ApplicationWindow {
    width: 200
    height: 100

    readonly property color buttonTextColor: button.palette.buttonText

    Button {
        id: button
        text: "Button"
    }
}
