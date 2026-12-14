// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#ifndef QQSTYLEKITTSTYLEANDTHEMEBASE_P_H
#define QQSTYLEKITTSTYLEANDTHEMEBASE_P_H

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

#include <QtQml/QtQml>
#include "qqstylekitcontrols_p.h"
#include "qqstylekitfont_p.h"
#include "qqstylekitpalette_p.h"

QT_BEGIN_NAMESPACE

class QQStyleKitVariation;

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
class Q_LABSSTYLEKIT_EXPORT QQStyleKitStyleAndThemeBase : public QQStyleKitControls
{
    Q_OBJECT
#if QT_DEPRECATED_SINCE(6, 13)
    Q_PROPERTY(QQStyleKitFont *fonts READ fonts NOTIFY fontsChanged FINAL)
    Q_PROPERTY(QQStyleKitPalette *palettes READ palettes NOTIFY palettesChanged FINAL)
#endif
    QML_UNCREATABLE("This component is abstract, and cannot be instantiated")
    QML_NAMED_ELEMENT(AbstractStyle)

public:
    QQStyleKitStyleAndThemeBase(QObject *parent = nullptr);

#if QT_DEPRECATED_SINCE(6, 13)
    QT_DEPRECATED_VERSION_X_6_13("Use the 'font' property of TextStyle instead.")
    QQStyleKitFont *fonts();
    QT_DEPRECATED_VERSION_X_6_13("Set the colors directly on the controls instead, for example "
                                 "'button.text.color'.")
    QQStyleKitPalette *palettes();
#endif

    void componentComplete() override;

signals:
#if QT_DEPRECATED_SINCE(6, 13)
    void fontsChanged();
    void palettesChanged();
#endif

protected:
    QList<QQStyleKitVariation *> m_styleVariations;

private:
#if QT_DEPRECATED_SINCE(6, 13)
    QQStyleKitFont m_fonts;
    QQStyleKitPalette m_palettes;
#endif

    Q_DISABLE_COPY(QQStyleKitStyleAndThemeBase)

    friend class QQStyleKitPropertyResolver;
    friend class QQStyleKitVariation;
};

QT_WARNING_POP

QT_END_NAMESPACE

#endif // QQSTYLEKITTSTYLEANDTHEMEBASE_P_H
