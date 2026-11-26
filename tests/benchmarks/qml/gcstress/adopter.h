// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <qqmlintegration.h>
#include <QObject>

class Adopter : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    Q_INVOKABLE void adoptChildren(QObject *from)
    {
        const QObjectList children = from->children();
        for (QObject *child : children)
            child->setParent(&holder);
    }

    QObject holder;
};
