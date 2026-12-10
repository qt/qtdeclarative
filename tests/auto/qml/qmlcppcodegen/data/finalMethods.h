// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#ifndef FINALMETHODS_H
#define FINALMETHODS_H

#include <QtCore/qobject.h>
#include <QtGui/qcolor.h>
#include <QtQml/qqml.h>

class FinalValue
{
    Q_GADGET
    QML_VALUE_TYPE(finalValue)
    Q_PROPERTY(int value READ value FINAL)

public:
    int value() const { return m_value; }
    Q_INVOKABLE void add(int i) { m_value += i; }

private:
    int m_value = 1;
};

class FinalMethodsType : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_CLASSINFO("__Final", "true")
    Q_PROPERTY(int count READ count CONSTANT)

public:
    int count() const { return 7; }
    Q_INVOKABLE int plain(int i) const { return i + 1; }
    Q_INVOKABLE FinalValue makeValue() const { return {}; }
    Q_INVOKABLE QString colorName(const QColor &color) const { return color.name(); }
};

#endif // FINALMETHODS_H
