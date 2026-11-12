// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only
import QtQml

QtObject {
    property bool wasTestSuccessful: false

    // Reaction handlers are called with undefined as "this". The handler is strict, so that
    // undefined is not replaced by the global object.
    Component.onCompleted: {
        Promise.resolve(1).then(function () {
            "use strict";
            wasTestSuccessful = (this === undefined);
        });
    }
}
