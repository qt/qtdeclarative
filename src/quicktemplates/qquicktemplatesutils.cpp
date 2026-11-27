// Copyright (C) 2024 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include "qquicktemplatesutils_p.h"

#include <QtQuickTemplates2/private/qquickcontrol_p.h>
#include <QtQuickTemplates2/private/qquicktextarea_p.h>
#include <QtQuickTemplates2/private/qquicktextfield_p.h>

#include <QtCore/qloggingcategory.h>

QT_BEGIN_NAMESPACE

Q_STATIC_LOGGING_CATEGORY(lcTextFormat, "qt.quick.controls.textformat")

namespace QQuickTemplatesUtils {

/*!
    \internal

    Returns \c true if \a item is a \c QQuickControl or similar interactive
    type that should be a QQuickControl-subclass but cannot due to existing
    inheritance; e.g. \c QQuickTextField or \c QQuickTextArea.

    \c QQuickPopup is not considered a controls type for this function due to
    the original use cases that resulted in this being factored out.

    \c QQuickLabel is not interactive.
*/
bool isInteractiveControlType(const QQuickItem *item)
{
    return qobject_cast<const QQuickControl *>(item)
        || qobject_cast<const QQuickTextField *>(item)
        || qobject_cast<const QQuickTextArea *>(item);
}

// This is used temporarily as preparation for changing the default text format. It will be
// removed once it is no longer needed.
void warnAboutImplicitRichText(const QObject *object)
{
    qCWarning(lcTextFormat)
        << "Rich text support has implicitly been enabled on a component with "
           "the default text format of AutoText. Unexpected rich text support may have "
           "security implications. Therefore, the default text format will change to PlainText "
           "in a future version of Qt. Please explicitly choose the appropriate text format in "
           "your components to avoid errors in a future upgrade. Affected component:" << object;
}

} // namespace QQuickTemplatesUtils

QT_END_NAMESPACE
