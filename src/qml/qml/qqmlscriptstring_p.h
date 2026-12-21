// Copyright (C) 2018 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant

#ifndef QQMLSCRIPTSTRING_P_H
#define QQMLSCRIPTSTRING_P_H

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

#include "qqmlscriptstring.h"
#include <QtQml/qqmlcontext.h>
#include <QtCore/private/qglobal_p.h>

QT_BEGIN_NAMESPACE

class Q_QML_EXPORT QQmlScriptStringPrivate : public QSharedData
{
public:
    enum class Kind : quint8 {
        Script,        // script is the expression, and bindingId the compiled binding, if any
        StringLiteral, // script is the quoted string
        NumberLiteral, // script is the number's text, and numberValue holds the number
    };

    //for testing
    static const QQmlScriptStringPrivate* get(const QQmlScriptString &script);

    static QQmlScriptString create(const QString &script, QQmlContext *context, QObject *scope);

    // -1 if this isn't a compiled binding.
    int compiledBindingId() const { return kind == Kind::Script ? bindingId : -1; }

    QQmlContext *context = nullptr;
    QObject *scope = nullptr;
    QString script;
    union {
        int bindingId = -1; // Kind::Script
        double numberValue; // Kind::NumberLiteral
    };
    quint16 lineNumber = 0;
    quint16 columnNumber = 0;
    Kind kind = Kind::Script;
};

QT_END_NAMESPACE

#endif // QQMLSCRIPTSTRING_P_H
