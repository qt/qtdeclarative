// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick

Item {
    id: root
    width: 200
    height: 100

    property bool supportsAtlas: false

    // Small images end up in the same atlas texture.
    Image { id: red; source: "red16.png"; visible: false }
    Image { id: blue; source: "blue16.png"; visible: false }

    // Same shaders and constants, the only difference is the value of
    // qt_SubRect_source, so these must not be rendered with the uniform data
    // of one another.
    ShaderEffect {
        x: 0
        width: 100
        height: 100
        property variant source: red
        supportsAtlasTextures: root.supportsAtlas
        fragmentShader: "subRect.frag.qsb"
    }

    ShaderEffect {
        x: 100
        width: 100
        height: 100
        property variant source: blue
        supportsAtlasTextures: root.supportsAtlas
        fragmentShader: "subRect.frag.qsb"
    }
}
