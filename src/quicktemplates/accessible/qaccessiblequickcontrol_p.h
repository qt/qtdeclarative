// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#ifndef QACCESSIBLEQUICKCONTROL_H
#define QACCESSIBLEQUICKCONTROL_H

//
//  W A R N I N G
//  -------------
//
// This file is not part of the Qt API.  It exists purely as an
// implementation detail.  This header file may change from version to
// version without notice, or even be removed.
//
// We mean it.
//

#include <QtQuick/private/qaccessiblequickitem_p.h>

#include <QtCore/qnumeric.h>

QT_BEGIN_NAMESPACE

class QQuickControl;

class QAccessibleQuickControl : public QAccessibleQuickItem
{
#ifdef Q_OS_INTEGRITY
    // force instantiation to avoid error #2045
    struct error2045 : QList<QAccessible::Attribute> {};
#endif
public:
    QAccessibleQuickControl(QQuickControl *control);

    // QAccessibleAttributesInterface
    QList<QAccessible::Attribute> attributeKeys() const override;
    QVariant attributeValue(QAccessible::Attribute key) const override;

protected:
    bool doAttachedAction(const QString &actionName);

    template <typename RangeControl>
    bool doRangeControlAction(RangeControl *control, const QString &actionName);
    template <typename RangeControl>
    static void setRangeControlValue(RangeControl *control, qreal value);

private:
    template <typename RangeControl, typename Change>
    static void changeRangeControlValue(RangeControl *control, Change change);

    QQuickControl *control() const;
};

// Performs increase and decrease actions for range controls such as Dial
// and Slider. Emits moved() if the value was changed. Returns true if the
// action was handled.
template <typename RangeControl>
bool QAccessibleQuickControl::doRangeControlAction(RangeControl *control,
                                                   const QString &actionName)
{
    const bool increase = actionName == QAccessibleActionInterface::increaseAction();
    const bool decrease = actionName == QAccessibleActionInterface::decreaseAction();
    if (!increase && !decrease)
        return false;
    if (doAttachedAction(actionName))
        return true;
    changeRangeControlValue(control, [control, increase] {
        if (increase)
            control->increase();
        else
            control->decrease();
    });
    return true;
}

// Sets the value of a control and emits the moved() signal if the value changed
template <typename RangeControl>
void QAccessibleQuickControl::setRangeControlValue(RangeControl *control, qreal value)
{
    changeRangeControlValue(control, [control, value] { control->setValue(value); });
}

// Applies the given change function to a control, emits moved() if its value was changed
template <typename RangeControl, typename Change>
void QAccessibleQuickControl::changeRangeControlValue(RangeControl *control, Change change)
{
    const qreal oldValue = control->value();
    change();
    if (!qFuzzyCompare(control->value(), oldValue))
        Q_EMIT control->moved();
}

QT_END_NAMESPACE

#endif // QACCESSIBLEQUICKCONTROL_H
