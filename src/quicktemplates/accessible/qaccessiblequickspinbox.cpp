// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include "qaccessiblequickspinbox_p.h"
#include "qquickdoublespinbox_p.h"
#include "qquickspinbox_p.h"

QT_BEGIN_NAMESPACE

QAccessibleQuickSpinBox::QAccessibleQuickSpinBox(QQuickControl *spinBox)
    : QAccessibleQuickControl(spinBox)
{
}

void QAccessibleQuickSpinBox::doAction(const QString &actionName)
{
    const bool increase = actionName == QAccessibleActionInterface::increaseAction();
    const bool decrease = actionName == QAccessibleActionInterface::decreaseAction();
    if (!increase && !decrease) {
        QAccessibleQuickControl::doAction(actionName);
        return;
    }
    if (doAttachedAction(actionName))
        return;
    if (auto *spinBox = qobject_cast<QQuickSpinBox *>(object())) {
        if (increase)
            spinBox->accessibilityIncrease();
        else
            spinBox->accessibilityDecrease();
    } else if (auto *doubleSpinBox = qobject_cast<QQuickDoubleSpinBox *>(object())) {
        if (increase)
            doubleSpinBox->accessibilityIncrease();
        else
            doubleSpinBox->accessibilityDecrease();
    }
}

void QAccessibleQuickSpinBox::setCurrentValue(const QVariant &value)
{
    if (auto *spinBox = qobject_cast<QQuickSpinBox *>(object()))
        spinBox->accessibilitySetValue(qRound(value.toDouble()));
    else if (auto *doubleSpinBox = qobject_cast<QQuickDoubleSpinBox *>(object()))
        doubleSpinBox->accessibilitySetValue(value.toDouble());
}

QT_END_NAMESPACE
