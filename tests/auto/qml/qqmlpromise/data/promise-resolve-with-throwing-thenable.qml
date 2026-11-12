// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only
import QtQml

QtObject {
    property bool wasTestSuccessful: false

    // Resolving with a thenable whose then() throws rejects the promise with the thrown value.
    Component.onCompleted: {
        new Promise(resolve => resolve({ then() { throw "boom"; } })).then(
                () => {},
                reason => { wasTestSuccessful = (reason === "boom"); });
    }
}
