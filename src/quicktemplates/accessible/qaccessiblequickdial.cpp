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
    const bool increase = actionName == QAccessibleActionInterface::increaseAction();
    const bool decrease = actionName == QAccessibleActionInterface::decreaseAction();
    if (!increase && !decrease) {
        QAccessibleQuickControl::doAction(actionName);
        return;
    }
    if (doAttachedAction(actionName))
        return;
    auto *dial = static_cast<QQuickDial *>(object());
    if (increase)
        dial->accessibilityIncrease();
    else
        dial->accessibilityDecrease();
}

void QAccessibleQuickDial::setCurrentValue(const QVariant &value)
{
    static_cast<QQuickDial *>(object())->accessibilitySetValue(value.toDouble());
}

QT_END_NAMESPACE
