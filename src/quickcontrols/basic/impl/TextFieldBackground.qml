// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

import QtQuick
import QtQuick.Controls.impl

Rectangle {
    required property Item control

    implicitWidth: 200
    implicitHeight: 40
    border.width: control.activeFocus ? 2 : 1
    color: control.palette.base
    border.color: {
        if (control.activeFocus)
            return control.palette.highlight
        else if (Qt.styleHints.accessibility.contrastPreference !== Qt.HighContrast)
            return control.palette.mid
        else
            return Color.blend(control.palette.text, control.palette.base,
                               control.enabled ? 0.0 : 0.5)
    }
}
