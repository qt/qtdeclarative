// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include "qaccessiblequickdial_p.h"
#include "qquickdial_p.h"

QT_BEGIN_NAMESPACE

QAccessibleQuickDial::QAccessibleQuickDial(QQuickDial *dial)
    : QAccessibleQuickControl(dial)
{
}

void QAccessibleQuickDial::doAction(const QString &actionName)
{
    if (!doRangeControlAction(static_cast<QQuickDial *>(object()), actionName))
        QAccessibleQuickControl::doAction(actionName);
}

void QAccessibleQuickDial::setCurrentValue(const QVariant &value)
{
    setRangeControlValue(static_cast<QQuickDial *>(object()), value.toDouble());
}

QT_END_NAMESPACE
