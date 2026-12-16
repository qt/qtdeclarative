// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

// A composite type with bindings of its own, like a Controls CheckBox.
import QtQuick

Item {
    property bool checked: false
    property int base: 3
    implicitWidth: base + 1
    implicitHeight: base + 2
}
