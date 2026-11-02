// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#ifndef QACCESSIBLEQUICKDIAL_H
#define QACCESSIBLEQUICKDIAL_H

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

#include "qaccessiblequickcontrol_p.h"

QT_BEGIN_NAMESPACE

class QQuickDial;

class QAccessibleQuickDial : public QAccessibleQuickControl
{
public:
    QAccessibleQuickDial(QQuickDial *dial);
    void doAction(const QString &actionName) override;
    void setCurrentValue(const QVariant &value) override;
};

QT_END_NAMESPACE

#endif // QACCESSIBLEQUICKDIAL_H
