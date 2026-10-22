// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#pragma once

#include <QtCore/qobject.h>
#include <QtQml/qqmlregistration.h>

class Object : public QObject
{
    Q_OBJECT
    QML_ELEMENT
};
