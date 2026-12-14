// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qqstylekitstyleandthemebase_p.h"
#include "qqstylekitvariation_p.h"

#include <QtQml/qqmlinfo.h>

QT_BEGIN_NAMESPACE

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED

/*!
    \qmltype AbstractStyle
    \nativetype QQStyleKitStyleAndThemeBase
    \inqmlmodule Qt.labs.StyleKit
    \inherits StylableControls
    \brief Abstract base type with properties common to both \l Style and \l Theme.

    AbstractStyle contains properties, such and fonts and palettes, that are
    common to both a \l Style and a \l Theme.

    \labs
*/

QQStyleKitStyleAndThemeBase::QQStyleKitStyleAndThemeBase(QObject *parent)
    : QQStyleKitControls(parent)
{
}

#if QT_DEPRECATED_SINCE(6, 13)
/*!
    \qmlproperty StyleFont AbstractStyle::fonts
    \deprecated [6.13] Use the \l {TextStyle::font}{font} property of
    \l TextStyle instead.

    Grouped property for configuring per-control \l [QML]{font}{fonts}.
    Fonts can be set for individual control types such as button,
    textField, or label.

    \qml
    Style {
        fonts {
            system.pixelSize: 14
            button.bold: true
            textField.family: "Monospace"
        }
    }
    \endqml
*/
QQStyleKitFont *QQStyleKitStyleAndThemeBase::fonts()
{
    return &m_fonts;
}

/*!
    \qmlproperty StylePalette AbstractStyle::palettes
    \deprecated [6.13] Set the colors directly on the controls instead, for
    example \c {button.text.color}.

    Grouped property for configuring per-control \l [QML]{Palette}{palettes}.
    Palettes can be set system-wide or for individual control types.

    \qml
    light: Theme {
        palettes {
            system {
                window: "gainsboro"
                windowText: "black"
            }
            button.buttonText: "black"
            textField.text: "#4e4e4e"
        }
    }
    \endqml
*/
QQStyleKitPalette *QQStyleKitStyleAndThemeBase::palettes()
{
    return &m_palettes;
}
#endif // QT_DEPRECATED_SINCE(6, 13)

void QQStyleKitStyleAndThemeBase::componentComplete()
{
    QQStyleKitControls::componentComplete();

#if QT_DEPRECATED_SINCE(6, 13)
    if (m_fonts.isAnySet()) {
        qmlWarning(this) << "'fonts' is deprecated and will be removed in a future release. "
                            "Use the 'font' property of TextStyle instead.";
    }

    if (m_palettes.isAnySet()) {
        qmlWarning(this) << "'palettes' is deprecated and will be removed in a future release. "
                            "Set the colors directly on the controls instead, for example "
                            "'button.text.color'.";
    }
#endif
}

QT_WARNING_POP

QT_END_NAMESPACE

#include "moc_qqstylekitstyleandthemebase_p.cpp"


