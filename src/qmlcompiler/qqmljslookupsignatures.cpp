// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only WITH Qt-GPL-exception-1.0
// Qt-Security score:significant

#include "qqmljslookupsignatures_p.h"

#include <private/qqmljstyperesolver_p.h>
#include <private/qqmlsignalnames_p.h>

using namespace Qt::StringLiterals;

QT_BEGIN_NAMESPACE

QQmlJSLookupSignaturesRecorder::QQmlJSLookupSignaturesRecorder(
        const QString &currentFilePath, const QQmlJSTypeResolver *typeResolver,
        AliasIndexCache *aliasIndexCache)
    : m_currentFilePath(currentFilePath)
    , m_typeResolver(typeResolver)
    , m_aliasIndexCache(aliasIndexCache)
{
    Q_ASSERT(!m_currentFilePath.isEmpty());
    Q_ASSERT(m_typeResolver);
    Q_ASSERT(m_aliasIndexCache);
}

#define CHECKED_OPT_ASSIGN(var, expr)   \
    {                                   \
        const auto opt = expr;          \
        if (!opt.has_value())           \
            return false;               \
        var = opt.value();              \
    }

std::optional<QQmlPrivate::AOTLookupValidation::Type>
QQmlJSLookupSignaturesRecorder::type(const QQmlJSScope::ConstPtr &type)
{
    using namespace QQmlPrivate::AOTLookupValidation;

    QQmlPrivate::AOTLookupValidation::Type res;
    if (!type->isComposite()) {
        if (type->accessSemantics() == QQmlSA::AccessSemantics::Value && type->isSelfExtension()) {
            res.name = type->internalName();
            res.icNameOrExtensionTypeName = type->extensionTypeName();
        } else {
            res.name = type->internalName();
        }

        return res;
    }

    res.isComposite = IsComposite::Yes;
    if (isUnnamedCompositeType(type)) {
        // An unnamed type can only be used as the base of a lookup, not the type in a property or
        // method declaration. Assume the target property/method is declared on a base type, and
        // record the base type of \a type as the base of the lookup. Otherwise, we would have
        // discarded the lookup earlier. See recordPropertyLookup.
        if (!type->baseType()) {
            const QString msg = "unknown base type for composite object at %1:%2"_L1;
            m_rejectMessage = msg.arg(type->filePath(), QString::number(type->lineNumber()));
            return {};
        }
        return QQmlJSLookupSignaturesRecorder::type(type->baseType());
    }

    QQmlJSScope::ConstPtr root = type;
    while (!root->isFileRootComponent())
        root = root->parentScope();

    bool isFileBeingCompiled = root->filePath() == m_typeResolver->logger()->filePath();

    Q_ASSERT(!root->internalName().isEmpty());
    if (isFileBeingCompiled) {
        res.module = s_thisCuModule;
        res.name = s_thisCuType;
    } else {
        // At run time, the type is looked up by name through an import of its module. Record an
        // import a document has. Prefer the imports of the document being compiled, since they
        // are registered first.
        const auto imports = m_typeResolver->importer()->versionedImports(root->filePath());
        const auto import = std::find_if(imports.cbegin(), imports.cend(),
                                         [&](const QQmlJSImporter::VersionedImport &import) {
                                             return import.module == root->moduleName();
                                         });
        if (import == imports.cend()) {
            m_rejectMessage = "%1 is not imported through its module %2"_L1.arg(root->filePath(),
                                                                                root->moduleName());
            return {};
        }

        res.module = import->module;
        res.name = import->name;
        res.version = import->version;

        // A C++ type of the same name takes precedence there. Then we cannot find this type that
        // way.
        const QQmlJSScope::ConstPtr found =
                m_typeResolver->importer()
                        ->importModule(res.module, 0, QString(), res.version)
                        .type(res.name)
                        .scope;
        if (found && !found->isComposite()) {
            m_rejectMessage = "%1 is shadowed by C++ type %2 in module %3"_L1.arg(
                    root->filePath(), res.name, res.module);
            return {};
        }
    }

    if (type->isInlineComponent()) {
        res.isInlineComponent = IsIC::Yes;
        res.icNameOrExtensionTypeName = *type->inlineComponentName();
        return res;
    }

    return res;
}

bool QQmlJSLookupSignaturesRecorder::cantDesync(const QQmlJSScope::ConstPtr &type) const
{
    Q_ASSERT(!m_typeResolver->logger()->filePath().isEmpty());
    // Same file -> If one changes the other also gets recompiled and adapts to the change
    return type->filePath() == m_typeResolver->logger()->filePath();
}

bool QQmlJSLookupSignaturesRecorder::safeBase(const QQmlJSScope::ConstPtr &base) const
{
    return base == m_typeResolver->varType() || base == m_typeResolver->jsValueType()
            || base->inherits(m_typeResolver->qmlPropertyMapType())
            || base->inherits(m_typeResolver->variantMapType())
            || base->inherits(m_typeResolver->jsPrimitiveType());
}

bool QQmlJSLookupSignaturesRecorder::isUnnamedCompositeType(const QQmlJSScope::ConstPtr &type) const
{
    return type->isComposite() && !type->isFileRootComponent() && !type->isInlineComponent();
}

// On the MetaObject, the aliases are in the order the IR builder gives them, see
// QmlIR::Object::sortAliasDependencies(): aliases targeting other objects come first and keep
// their document order. Aliases targeting the object itself through its id follow, each after
// the alias it targets. Alias cycles are errors, and keep the document order then.
static QList<QQmlJSMetaProperty> ownAliasesInMetaObjectOrder(const QQmlJSScope::ConstPtr &type)
{
    QList<QQmlJSMetaProperty> aliases;
    const auto &ps = type->ownProperties();
    for (const QQmlJSMetaProperty &p : ps) {
        if (p.isAlias())
            aliases.append(p);
    }
    std::sort(aliases.begin(), aliases.end(),
              [](const auto &a, const auto &b) { return a.index() < b.index(); });

    QList<QQmlJSMetaProperty> ordered;
    QList<QQmlJSMetaProperty> nodes;
    const QString id = type->id();
    for (const QQmlJSMetaProperty &alias : std::as_const(aliases)) {
        if (!id.isEmpty() && alias.aliasExpression().section(u'.', 0, 0) == id)
            nodes.append(alias);
        else
            ordered.append(alias);
    }

    QList<qsizetype> edges(nodes.size(), -1);
    for (qsizetype i = 0, end = nodes.size(); i < end; ++i) {
        const QString targetName = nodes[i].aliasExpression().section(u'.', 1, 1);
        if (targetName.isEmpty())
            continue;
        for (qsizetype j = 0; j < end; ++j) {
            if (j != i && nodes[j].propertyName() == targetName) {
                edges[i] = j;
                break;
            }
        }
    }

    QList<bool> emitted(nodes.size(), false);
    for (qsizetype i = 0, end = nodes.size(); i < end; ++i) {
        if (emitted[i])
            continue;

        QList<qsizetype> chain;
        for (qsizetype j = edges[i]; j != -1 && !emitted[j]; j = edges[j]) {
            if (chain.contains(j))
                return aliases;
            chain.append(j);
        }

        for (qsizetype k = chain.size() - 1; k >= 0; --k) {
            ordered.append(nodes[chain[k]]);
            emitted[chain[k]] = true;
        }
        ordered.append(nodes[i]);
        emitted[i] = true;
    }

    return ordered;
}

// On the MetaObject, regular properties come before aliases
static int ownRegularPropertyCount(const QQmlJSScope::ConstPtr &type)
{
    const auto &ps = type->ownProperties();
    return std::count_if(ps.cbegin(), ps.cend(), [](const auto &p) { return !p.isAlias(); });
}

QQmlJSLookupSignaturesRecorder::AliasIndexes
QQmlJSLookupSignaturesRecorder::ownAliasIndexes(const QQmlJSScope::ConstPtr &type)
{
    // Cache to avoid quadratic resorting of aliases on every alias or signal lookup recording.
    if (const auto it = m_aliasIndexCache->constFind(type); it != m_aliasIndexCache->cend())
        return *it;

    AliasIndexes indexes;
    int index = ownRegularPropertyCount(type);
    const QList<QQmlJSMetaProperty> aliases = ownAliasesInMetaObjectOrder(type);
    for (const QQmlJSMetaProperty &alias : aliases)
        indexes.insert(alias.propertyName(), index++);

    m_aliasIndexCache->insert(type, indexes);
    return indexes;
}

// On the MetaObject, the change signals of regular properties come first, in document order. The
// change signals of aliases follow, in the order of the aliases. The declared signals come last,
// in document order.
static std::pair<int, int>
signalMetaObjectOrderKey(const QQmlJSScope::ConstPtr &type,
                         const QQmlJSLookupSignaturesRecorder::AliasIndexes &aliasIndexes,
                         const QQmlJSMetaMethod &signal)
{
    Q_ASSERT(signal.methodIndex() != QQmlJSMetaMethod::RelativeFunctionIndex::Invalid);
    const int index = int(signal.methodIndex());
    if (!signal.isImplicitQmlPropertyChangeSignal())
        return { 2, index };

    const auto propertyName = QQmlSignalNames::changedSignalNameToPropertyName(signal.methodName());
    Q_ASSERT(propertyName.has_value());
    if (type->ownProperty(*propertyName).isAlias()) {
        Q_ASSERT(aliasIndexes.contains(*propertyName));
        return { 1, aliasIndexes.value(*propertyName) };
    }
    return { 0, index };
}

// Compiler indexes follow document order, regardless of the kind of signal.
static int ownSignalCountBefore(const QQmlJSScope::ConstPtr &type,
                                const QQmlJSLookupSignaturesRecorder::AliasIndexes &aliasIndexes,
                                const QQmlJSMetaMethod &signal)
{
    const auto key = signalMetaObjectOrderKey(type, aliasIndexes, signal);
    const auto &ms = type->ownMethods();
    return std::count_if(ms.cbegin(), ms.cend(), [&](const QQmlJSMetaMethod &m) {
        return m.methodType() == QQmlSA::MethodType::Signal
                && signalMetaObjectOrderKey(type, aliasIndexes, m) < key;
    });
}

// On the MetaObject, signals come before regular functions
static int ownSignalCountAfterIndex(const QQmlJSScope::ConstPtr &type, int index)
{
    const auto &ms = type->ownMethods();
    return std::count_if(ms.cbegin(), ms.cend(), [&](const QQmlJSMetaMethod &m) {
        Q_ASSERT(m.isConstructor() || m.methodIndex() != QQmlJSMetaMethod::RelativeFunctionIndex::Invalid);
        return m.methodType() == QQmlSA::MethodType::Signal && int(m.methodIndex()) > index;
    });
}

// On the MetaObject, regular properties come before aliases
static int ownAliasCountBeforeIndex(const QQmlJSScope::ConstPtr &type, int index)
{
    const auto &ps = type->ownProperties();
    return std::count_if(ps.cbegin(), ps.cend(), [&](const auto &p) {
        return p.isAlias() && p.index() < index;
    });
}

bool QQmlJSLookupSignaturesRecorder::recordPropertyLookup(const QQmlJSScope::ConstPtr &base,
                                                          const QQmlJSMetaProperty &property)
{
    using namespace QQmlPrivate::AOTLookupValidation;

    const QString &name = property.propertyName();
    const auto [owner, extensionSpecifier] = QQmlJSScope::ownerOfProperty(base, name);
    if (base->isScript() || safeBase(base) || cantDesync(owner))
        return true;

    // When performing a lookup on an inner object of unnamed type, one of two things is true:
    //   1) The target property (or method) is declared within the object. Then, because the object
    //      is unnamed, it must be defined in the same file as the lookup and they cannot desync and
    //      we don't have to record it.
    //   2) Or the target property is declared on a base type of the inner object. Then we can
    //      simply record the lookup as a being performed on the base type instead. The addition of
    //      a property on the inner object that would shadow the base type's property can only be
    //      introduced by recompiling the lookup as well.
    if (isUnnamedCompositeType(base) && owner == base)
        return true;

    PropertySignature propertySignature;
    CHECKED_OPT_ASSIGN(propertySignature.type, type(property.type()))

    // Compiler indexes follow document order. On the MO, aliases come after regular properties.
    if (property.isAlias()) {
        const AliasIndexes aliasIndexes = ownAliasIndexes(owner);
        Q_ASSERT(aliasIndexes.contains(name));
        propertySignature.relativeIndex = aliasIndexes.value(name);
    } else {
        propertySignature.relativeIndex =
                property.index() - ownAliasCountBeforeIndex(owner, property.index());
    }

    Lookup lookup;
    CHECKED_OPT_ASSIGN(lookup.base, type(base))
    lookup.member = name;

    m_signatures.insert(lookup, propertySignature);
    return true;
}

bool QQmlJSLookupSignaturesRecorder::recordMethodLookup(const QQmlJSScope::ConstPtr &base,
                                                        const QQmlJSMetaMethod &method)
{
    using namespace QQmlPrivate::AOTLookupValidation;

    const QString &name = method.methodName();
    const auto [owner, extensionSpecifier] = QQmlJSScope::ownerOfMethod(base, name);
    if (base->isScript() || safeBase(base) || cantDesync(owner))
        return true;

    // See recordPropertyLookup
    if (isUnnamedCompositeType(base) && owner == base)
        return true;

    // destroy and toString are special?
    if (name == QStringLiteral("destroy") || name == QStringLiteral("toString"))
        return true;

    MethodSignature methodSignature;

    if (method.methodType() == QQmlSA::MethodType::Signal) {
        methodSignature.isSignal = IsSignal::Yes;
        methodSignature.relativeIndex = ownSignalCountBefore(owner, ownAliasIndexes(owner), method);
    } else {
        methodSignature.isSignal = IsSignal::No;
        int index = int(method.methodIndex());
        methodSignature.relativeIndex = index + ownSignalCountAfterIndex(owner, index);
    }

    methodSignature.types.push_back({});
    CHECKED_OPT_ASSIGN(methodSignature.types.back(), type(method.returnType()))
    const auto &params = method.parameters();
    for (const auto &param : params) {
        methodSignature.paramNames.push_back(param.name());
        methodSignature.types.push_back({});
        CHECKED_OPT_ASSIGN(methodSignature.types.back(), type(param.type()))
    }

    Lookup lookup;
    CHECKED_OPT_ASSIGN(lookup.base, type(base))
    lookup.member = name;

    m_signatures.insert(lookup, methodSignature);
    return true;
}

bool QQmlJSLookupSignaturesRecorder::recordEnumKeyLookup(const QQmlJSScope::ConstPtr &base,
                                                         const QQmlJSMetaEnum &metaEnum,
                                                         const QString &keyName)
{
    using namespace QQmlPrivate::AOTLookupValidation;

    const auto [owner, extensionSpecifier] = QQmlJSScope::ownerOfEnum(base, metaEnum.name());
    if (base->isScript() || safeBase(base) || cantDesync(owner))
        return true;

    EnumKeySignature enumSignature;
    // QTBUG-145053: enums can only hold ints in the Compiler
    enumSignature.value = quint64(metaEnum.value(keyName));
    if (metaEnum.isFlag())
        enumSignature.isFlag = IsFlag::Yes;

    Lookup lookup;
    CHECKED_OPT_ASSIGN(lookup.base, type(base))
    lookup.member = keyName;
    lookup.enumName = metaEnum.name();
    m_signatures.insert(lookup, enumSignature);
    return true;
}

QT_END_NAMESPACE
