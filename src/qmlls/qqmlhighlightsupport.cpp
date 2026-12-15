// Copyright (C) 2024 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include "qqmlcodemodel_p.h"
#include "qqmlsemantictokens_p.h"
#include <qqmlhighlightsupport_p.h>
#include <qqmldiffer_p.h>

QT_BEGIN_NAMESPACE

using namespace Qt::StringLiterals;
using namespace QLspSpecification;
using namespace QQmlJS::Dom;
using namespace QmlHighlighting;

/*!
\internal
Make a list of enum names to register the supported token
types and modifiers. It is case-sensitive in the protocol
thus we need to lower the first characters of the enum names.
*/
template <typename EnumType>
static QList<QByteArray> enumToByteArray()
{
    QList<QByteArray> result;
    QMetaEnum metaEnum = QMetaEnum::fromType<EnumType>();
    for (auto i = 0; i < metaEnum.keyCount(); ++i) {
        auto &&enumName = QByteArray(metaEnum.key(i));
        enumName.front() = std::tolower(enumName.front());
        result.emplace_back(std::move(enumName));
    }

    return result;
}

QList<QByteArray> defaultTokenModifiersList()
{
    return enumToByteArray<QLspSpecification::SemanticTokenModifiers>();
}

QList<QByteArray> extendedTokenTypesList()
{
    return enumToByteArray<SemanticTokenProtocolTypes>();
}

// Highlights computed for a document state without a version are never reused
static bool isDocumentVersionCached(const std::optional<VersionedHighlights> &cached,
                                    const DocumentVersion &version)
{
    return cached && !std::holds_alternative<std::monostate>(version) && cached->version == version;
}

struct RequestedDocument
{
    explicit RequestedDocument(QmlLsp::OpenDocument doc, SemanticTokensCache &cache);

    const QmlLsp::OpenDocumentSnapshot &snapshot() const { return doc.snapshot; }

    const HighlightsContainer &currentHighlights();
    const HighlightsContainer &lastValidHighlights();
    bool hasCurrentHighlights() const;
    bool isValid() const;
    SemanticTokensCache &semanticTokensCache() { return cache; }
    QString text() const;
    const DomItem &fileDom() const { return file; }

private:
    QmlLsp::OpenDocument doc;
    SemanticTokensCache &cache;
    DomItem file;
    DocumentVersion version;
};

RequestedDocument::RequestedDocument(QmlLsp::OpenDocument doc, SemanticTokensCache &cache)
    : doc(doc), cache(cache), file(doc.snapshot.doc.fileObject(GoTo::MostLikely))
{
    if (isValid() && snapshot().docVersion) {
        version = DomVersion{ *snapshot().docVersion };
    } else if (const auto &textDocument = doc.textDocument) {
        QMutexLocker l(textDocument->mutex());
        if (const auto textVersion = textDocument->version())
            version = TextVersion{ *textVersion };
    }
}

/*!
\internal
Returns the highlights of the last valid version of the document, computing them if the cached
ones belong to another version.
*/
const HighlightsContainer &RequestedDocument::lastValidHighlights()
{
    DocumentVersion validVersion;
    if (const auto validDocVersion = snapshot().validDocVersion)
        validVersion = DomVersion{ *validDocVersion };

    if (isDocumentVersionCached(cache.lastValidVersionedHighlights(), validVersion))
        return cache.lastValidVersionedHighlights()->highlights;

    auto highlights = QmlHighlighting::Utils::visitTokens(
            snapshot().validDoc.fileObject(GoTo::MostLikely), std::nullopt);
    return cache
            .recordLastValidVersionedHighlights(
                    VersionedHighlights{ validVersion, std::move(highlights) })
            .highlights;
}

bool RequestedDocument::hasCurrentHighlights() const
{
    return isDocumentVersionCached(cache.currentVersionedHighlights(), version);
}

bool RequestedDocument::isValid() const
{
    const auto fo = file.ownerAs<QmlFile>();
    return fo && fo->isValid();
}

QString RequestedDocument::text() const
{
    const auto &textDocument = doc.textDocument;
    if (!textDocument)
        return { };
    QMutexLocker l(textDocument->mutex());
    return textDocument->toPlainText();
}

/*!
\internal
Returns the highlights of the whole document for its current state. They are computed at most
once per document state, so that full, delta and range requests for the same state share them.
*/
const HighlightsContainer &RequestedDocument::currentHighlights()
{
    if (hasCurrentHighlights())
        return cache.currentVersionedHighlights()->highlights;

    HighlightsContainer highlights;
    if (isValid()) {
        highlights = QmlHighlighting::Utils::visitTokens(file, std::nullopt);
        // lastValidHighlights() looks the entry up by the Dom version only
        if (std::holds_alternative<DomVersion>(version))
            cache.recordLastValidVersionedHighlights(VersionedHighlights{ version, highlights });
    } else if (const auto lastValidItem = snapshot().validDoc.ownerAs<QmlFile>()) {
        highlights = QmlHighlighting::Utils::shiftHighlights(lastValidHighlights(),
                                                             lastValidItem->code(), text());
    } else {
        highlights = QmlHighlighting::Utils::regexFallbackHighlights(text(), std::nullopt);
    }

    return cache
            .recordCurrentVersionedHighlights(VersionedHighlights{ version, std::move(highlights) })
            .highlights;
}

/*!
\internal
A wrapper class that handles the semantic tokens request for a whole file as described in
https://microsoft.github.io/language-server-protocol/specifications/specification-3-16/#semanticTokens_fullRequest
Sends a QLspSpecification::SemanticTokens data as response that is generated for the entire file.
*/
SemanticTokenFullHandler::SemanticTokenFullHandler(QmlLsp::QQmlCodeModelManager *codeModelManager)
    : QQmlBaseModule(codeModelManager), m_mode(HighlightingMode::Default)
{
}

void SemanticTokenFullHandler::process(
        QQmlBaseModule<SemanticTokensRequest>::RequestPointerArgument request)
{
    if (!request) {
        qCWarning(semanticTokens) << "No semantic token request is available!";
        return;
    }

    Responses::SemanticTokensResultType result;
    ResponseScopeGuard guard(result, request->m_response);
    const QByteArray &url = QQmlLSUtils::lspUriToQmlUrl(request->m_parameters.textDocument.uri);
    RequestedDocument document(m_codeModelManager->openDocumentByUrl(url),
                               m_codeModelManager->semanticTokensCache(url));
    const auto encoded =
            QmlHighlighting::Utils::encodeSemanticTokens(document.currentHighlights(), m_mode);

    if (encoded.isEmpty())
        return;

    auto &cached = document.semanticTokensCache();
    cached.recordEncodedTokens(encoded);
    result = SemanticTokens{ cached.resultIdString(), encoded };
}

void SemanticTokenFullHandler::registerHandlers(QLanguageServer *, QLanguageServerProtocol *protocol)
{
    protocol->registerSemanticTokensRequestHandler(getRequestHandler());
}

/*!
\internal
A wrapper class that handles the semantic tokens delta request for a file
https://microsoft.github.io/language-server-protocol/specifications/specification-3-16/#semanticTokens_deltaRequest
Sends either SemanticTokens or SemanticTokensDelta data as response.
This is generally requested when the text document is edited after receiving full highlighting data.
*/
SemanticTokenDeltaHandler::SemanticTokenDeltaHandler(QmlLsp::QQmlCodeModelManager *codeModelManager)
    : QQmlBaseModule(codeModelManager), m_mode(HighlightingMode::Default)
{
}

void SemanticTokenDeltaHandler::process(
        QQmlBaseModule<SemanticTokensDeltaRequest>::RequestPointerArgument request)
{
    if (!request) {
        qCWarning(semanticTokens) << "No semantic token request is available!";
        return;
    }

    Responses::SemanticTokensDeltaResultType result;
    ResponseScopeGuard guard(result, request->m_response);
    const QByteArray &url = QQmlLSUtils::lspUriToQmlUrl(request->m_parameters.textDocument.uri);
    RequestedDocument document(m_codeModelManager->openDocumentByUrl(url),
                               m_codeModelManager->semanticTokensCache(url));
    const auto encoded =
            QmlHighlighting::Utils::encodeSemanticTokens(document.currentHighlights(), m_mode);
    auto &cached = document.semanticTokensCache();

    if (cached.resultIdString() != request->m_parameters.previousResultId) {
        cached.recordEncodedTokens(encoded);
        // The client does not have the tokens of our last result: send all tokens
        result = QLspSpecification::SemanticTokens{ cached.resultIdString(), encoded };
    } else {
        auto edits = QmlHighlighting::Utils::computeDiff(cached.encodedTokens(), encoded);
        cached.recordEncodedTokens(encoded);
        result =
                QLspSpecification::SemanticTokensDelta{ cached.resultIdString(), std::move(edits) };
    }
}

void SemanticTokenDeltaHandler::registerHandlers(QLanguageServer *, QLanguageServerProtocol *protocol)
{
    protocol->registerSemanticTokensDeltaRequestHandler(getRequestHandler());
}

/*!
\internal
A wrapper class that handles the semantic tokens range request for a file
https://microsoft.github.io/language-server-protocol/specifications/specification-3-16/#semanticTokens_rangeRequest
Sends a QLspSpecification::SemanticTokens data as response that is generated for a range of file.
*/
SemanticTokenRangeHandler::SemanticTokenRangeHandler(QmlLsp::QQmlCodeModelManager *codeModelManager)
    : QQmlBaseModule(codeModelManager), m_mode(HighlightingMode::Default)
{
}

void SemanticTokenRangeHandler::process(
        QQmlBaseModule<SemanticTokensRangeRequest>::RequestPointerArgument request)
{
    if (!request) {
        qCWarning(semanticTokens) << "No semantic token request is available!";
        return;
    }

    Responses::SemanticTokensRangeResultType result;
    ResponseScopeGuard guard(result, request->m_response);
    const QByteArray &url = QQmlLSUtils::lspUriToQmlUrl(request->m_parameters.textDocument.uri);
    RequestedDocument document(m_codeModelManager->openDocumentByUrl(url),
                               m_codeModelManager->semanticTokensCache(url));
    const auto &range = request->m_parameters.range;
    const QString text = document.text();
    const QmlHighlighting::HighlightsRange highlightsRange{
        int(QQmlLSUtils::textOffsetFrom(text, range.start.line, range.start.character)),
        int(QQmlLSUtils::textOffsetFrom(text, range.end.line, range.end.character))
    };

    HighlightsContainer highlights;
    if (document.hasCurrentHighlights() || !document.isValid()) {
        // reuse (or compute and cache) the highlights of the whole document
        highlights = QmlHighlighting::Utils::highlightsInRange(document.currentHighlights(),
                                                               highlightsRange);
    } else {
        // only visit the part of the Dom overlapping the range
        highlights = QmlHighlighting::Utils::visitTokens(document.fileDom(), highlightsRange);
    }

    auto encodedTokens = QmlHighlighting::Utils::encodeSemanticTokens(highlights, m_mode);
    if (encodedTokens.isEmpty())
        return;
    // A range result is not a base for delta requests, so it does not get a result id.
    result = SemanticTokens{ std::nullopt, std::move(encodedTokens) };
}

void SemanticTokenRangeHandler::registerHandlers(QLanguageServer *, QLanguageServerProtocol *protocol)
{
    protocol->registerSemanticTokensRangeRequestHandler(getRequestHandler());
}

QQmlHighlightSupport::QQmlHighlightSupport(QmlLsp::QQmlCodeModelManager *codeModelManager)
    : m_full(codeModelManager), m_delta(codeModelManager), m_range(codeModelManager)
{
}

void QQmlHighlightSupport::registerHandlers(QLanguageServer *server, QLanguageServerProtocol *protocol)
{
    m_full.registerHandlers(server, protocol);
    m_delta.registerHandlers(server, protocol);
    m_range.registerHandlers(server, protocol);

    QObject::connect(server, &QLanguageServer::clientInitialized, this,
                     &QQmlHighlightSupport::clientInitialized, Qt::SingleShotConnection);

    QObject::connect(
            m_full.manager(), &QmlLsp::QQmlCodeModelManager::configurationChanged, this,
            [protocol]() { protocol->requestWorkspaceSemanticTokensRefresh({ }, []() { }); });
}

void QQmlHighlightSupport::clientInitialized(QLanguageServer *server)
{
    if (auto clientInitOptions = server->clientInfo().initializationOptions) {
        if ((*clientInitOptions)[u"qtCreatorHighlighting"_s].toBool(false)) {
            const auto mode = HighlightingMode::QtCHighlighting;
            m_delta.setHighlightingMode(mode);
            m_full.setHighlightingMode(mode);
            m_range.setHighlightingMode(mode);
        }
    }
}

void QQmlHighlightSupport::setupCapabilities(QLspSpecification::ServerCapabilities &caps)
{
    QLspSpecification::SemanticTokensOptions options;
    options.range = true;
    options.full = SemanticTokensFullDelta{ true };

    options.legend.tokenTypes = extendedTokenTypesList();
    options.legend.tokenModifiers = defaultTokenModifiersList();
    caps.semanticTokensProvider = options;
}

QT_END_NAMESPACE
