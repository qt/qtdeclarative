// Copyright (C) 2023 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include "qqmlgototypedefinitionsupport_p.h"
#include "qqmllsutils_p.h"
#include <QtLanguageServer/private/qlanguageserverspectypes_p.h>
#include <QtQmlDom/private/qqmldomexternalitems_p.h>
#include <QtQmlDom/private/qqmldomtop_p.h>

QT_BEGIN_NAMESPACE

using namespace Qt::StringLiterals;

QmlGoToTypeDefinitionSupport::QmlGoToTypeDefinitionSupport(QmlLsp::QQmlCodeModelManager *codeModel)
    : BaseT(codeModel)
{
}

void QmlGoToTypeDefinitionSupport::setupCapabilities(QLspSpecification::ServerCapabilities &caps)
{
    // just assume caps.typeDefinitionProvider is a bool for now
    // handle the TypeDefinitionOptions and TypeDefinitionRegistrationOptions cases later on, if
    // needed (as they just allow more fancy go-to-type-definition action).
    caps.typeDefinitionProvider = true;
}

void QmlGoToTypeDefinitionSupport::registerHandlers(QLanguageServer *,
                                                    QLanguageServerProtocol *protocol)
{
    protocol->registerTypeDefinitionRequestHandler(getRequestHandler());
}

void QmlGoToTypeDefinitionSupport::process(RequestPointerArgument request)
{
    QList<QLspSpecification::Location> results;
    ResponseScopeGuard guard(results, request->m_response);

    auto itemsFound = itemsForRequest(request);
    if (!itemsFound.has_value()) {
        guard.setError(itemsFound.error());
        return;
    }

    auto &front = itemsFound.value().front();

    const std::shared_ptr<QQmlJSResourceFileMapper> mapper = front.domItem.resourceFileMapper();
    if (!mapper)
        return;

    auto base = QQmlLSUtils::findTypeDefinitionOf(front.domItem);

    if (!base || !base->isInSourceFolder(mapper.get())) {
        qDebug() << u"Could not obtain the base from the item"_s;
        return;
    }

    QLspSpecification::Location l;
    l.uri = QUrl::fromLocalFile(base->filename()).toEncoded();
    l.range = QQmlLSUtils::qmlLocationToLspLocation(*base);

    results.append(l);
}

QT_END_NAMESPACE
