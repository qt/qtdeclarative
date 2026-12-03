// Copyright (C) 2019 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant

#include "qqmlmetatypedata_p.h"

#include <private/qqmltype_p_p.h>
#include <private/qqmltypemodule_p.h>
#include <private/qqmlpropertycache_p.h>
#include <private/qv4resolvedtypereference_p.h>

QT_BEGIN_NAMESPACE

QQmlMetaTypeData::QQmlMetaTypeData()
{
}

QQmlMetaTypeData::~QQmlMetaTypeData()
{
    clearCompositeTypes();
    propertyCaches.clear();
    // Do this before the attached properties disappear.
    types.clear();
    undeletableTypes.clear();
    qDeleteAll(metaTypeToValueType);
    clearCompositeMetaTypes();
}

// This expects a "fresh" QQmlTypePrivate and adopts its reference.
void QQmlMetaTypeData::registerType(QQmlTypePrivate *priv)
{
    for (int i = 0; i < types.size(); ++i) {
        Type &type = types[i];
        if (!type.type.isValid()) {
            type.type = QQmlType(priv);
            priv->index = i;
            priv->release();
            return;
        }
    }
    types.append({QQmlType(priv), {}});
    priv->index = types.size() - 1;
    priv->release();
}

QQmlMetaTypeData::VersionedUri::VersionedUri(const std::unique_ptr<QQmlTypeModule> &module)
    : uri(module->module()), majorVersion(module->majorVersion())
{
}

QQmlTypeModule *QQmlMetaTypeData::findTypeModule(const QString &module, QTypeRevision version)
{
    const auto qqtm = std::lower_bound(
                uriToModule.begin(), uriToModule.end(), VersionedUri(module, version),
                std::less<QQmlMetaTypeData::VersionedUri>());
    if (qqtm == uriToModule.end())
        return nullptr;

    QQmlTypeModule *candidate = qqtm->get();
    return (candidate->module() == module && candidate->majorVersion() == version.majorVersion())
            ? candidate
            : nullptr;
}

QQmlTypeModule *QQmlMetaTypeData::addTypeModule(std::unique_ptr<QQmlTypeModule> module)
{
    QQmlTypeModule *ret = module.get();
    uriToModule.emplace_back(std::move(module));
    std::sort(uriToModule.begin(), uriToModule.end(),
              [](const std::unique_ptr<QQmlTypeModule> &a,
                 const std::unique_ptr<QQmlTypeModule> &b) {
        const int diff = a->module().compare(b->module());
        return diff < 0 || (diff == 0 && a->majorVersion() < b->majorVersion());
    });
    return ret;
}

bool QQmlMetaTypeData::registerModuleTypes(const QString &uri)
{
    auto function = moduleTypeRegistrationFunctions.constFind(uri);
    if (function != moduleTypeRegistrationFunctions.constEnd()) {
        (*function)();
        return true;
    }
    return false;
}

QQmlPropertyCache::ConstPtr QQmlMetaTypeData::propertyCacheForVersion(
        int index, QTypeRevision version) const
{
    return (index < types.size())
            ? types[index].propertyCaches.value(version)
            : QQmlPropertyCache::ConstPtr();
}

void QQmlMetaTypeData::setPropertyCacheForVersion(int index, QTypeRevision version,
                                                  const QQmlPropertyCache::ConstPtr &cache)
{
    if (index >= types.size())
        types.resize(index + 1);
    types[index].propertyCaches[version] = cache;
}

QQmlPropertyCache::ConstPtr QQmlMetaTypeData::propertyCache(
        const QMetaObject *metaObject, QTypeRevision version)
{
    if (QQmlPropertyCache::ConstPtr rv = propertyCaches.value(metaObject))
        return rv;

    QQmlPropertyCache::ConstPtr rv;
    if (const QMetaObject *superMeta = metaObject->superClass())
        rv = propertyCache(superMeta, version)->copyAndAppend(metaObject, version);
    else
        rv = QQmlPropertyCache::createStandalone(metaObject);

    const auto *mop = reinterpret_cast<const QMetaObjectPrivate *>(metaObject->d.data);
    if (!(mop->flags & DynamicMetaObject))
        propertyCaches.insert(metaObject, rv);

    return rv;
}

QQmlPropertyCache::ConstPtr QQmlMetaTypeData::propertyCache(
        const QQmlType &type, QTypeRevision version)
{
    Q_ASSERT(type.isValid());

    if (auto pc = propertyCacheForVersion(type.index(), version))
        return pc;

    QList<QQmlType> types;

    quint8 maxMinorVersion = 0;

    const QMetaObject *metaObject = type.metaObject();
    Q_ASSERT(metaObject);

    const QTypeRevision combinedVersion = version.hasMajorVersion()
            ? version
            : (version.hasMinorVersion()
               ? QTypeRevision::fromVersion(type.version().majorVersion(),
                                            version.minorVersion())
               : QTypeRevision::fromMajorVersion(type.version().majorVersion()));

    while (metaObject) {
        QQmlType t = QQmlMetaType::qmlType(metaObject, type.module(), combinedVersion);
        if (t.isValid()) {
            maxMinorVersion = qMax(maxMinorVersion, t.version().minorVersion());
            types << t;
        } else {
            types << QQmlType();
        }

        metaObject = metaObject->superClass();
    }

    const QTypeRevision maxVersion = QTypeRevision::fromVersion(combinedVersion.majorVersion(),
                                                                maxMinorVersion);
    if (auto pc = propertyCacheForVersion(type.index(), maxVersion)) {
        setPropertyCacheForVersion(type.index(), maxVersion, pc);
        return pc;
    }

    QQmlPropertyCache::ConstPtr raw = propertyCache(type.metaObject(), combinedVersion);
    QQmlPropertyCache::Ptr copied;

    for (int ii = 0; ii < types.size(); ++ii) {
        const QQmlType &currentType = types.at(ii);
        if (!currentType.isValid())
            continue;

        QTypeRevision rev = currentType.metaObjectRevision();
        int moIndex = types.size() - 1 - ii;

        if (raw->allowedRevision(moIndex) != rev) {
            if (copied.isNull()) {
                copied = raw->copy();
                raw = copied;
            }
            copied->setAllowedRevision(moIndex, rev);
        }
    }

    // Test revision compatibility - the basic rule is:
    //    * Anything that is excluded, cannot overload something that is not excluded *

    // Signals override:
    //    * other signals and methods of the same name.
    //    * properties named on<Signal Name>
    //    * automatic <property name>Changed notify signals

    // Methods override:
    //    * other methods of the same name

    // Properties override:
    //    * other elements of the same name

#if 0
    bool overloadError = false;
    QString overloadName;

    for (QQmlPropertyCache::StringCache::ConstIterator iter = raw->stringCache.begin();
         !overloadError && iter != raw->stringCache.end();
         ++iter) {

        const QQmlPropertyData *d = *iter;
        if (raw->isAllowedInRevision(d))
            continue; // Not excluded - no problems

        // check that a regular "name" overload isn't happening
        const QQmlPropertyData *current = d;
        while (!overloadError && current) {
            current = d->overrideData(current);
            if (current && raw->isAllowedInRevision(current))
                overloadError = true;
        }
    }

    if (overloadError) {
        if (hasCopied) raw->release();

        error.setDescription(QLatin1String("Type ") + type.qmlTypeName() + QLatin1Char(' ') + QString::number(type.majorVersion()) + QLatin1Char('.') + QString::number(minorVersion) + QLatin1String(" contains an illegal property \"") + overloadName + QLatin1String("\".  This is an error in the type's implementation."));
        return 0;
    }
#endif

    setPropertyCacheForVersion(type.index(), version, raw);

    if (version != maxVersion)
        setPropertyCacheForVersion(type.index(), maxVersion, raw);

    return raw;
}

QQmlPropertyCache::ConstPtr QQmlMetaTypeData::propertyCacheForPotentialInlineComponentType(
        QMetaType t, const QQmlMetaTypeData::CompositeTypes::const_iterator &iter) {
    if (t != (*iter)->metaType()) {
        // this is an inline component, and what we have in the iterator is currently the parent compilation unit
        for (const auto &icDatum : std::as_const((*iter)->inlineComponentData)) {
            if (icDatum.qmlType.typeId() == t)
                return (*iter)->propertyCaches.at(icDatum.objectIndex);
        }
    }
    return (*iter)->rootPropertyCache();
}

QQmlPropertyCache::ConstPtr QQmlMetaTypeData::findPropertyCacheInCompositeTypes(QMetaType t) const
{
    // Last inserted
    auto iter = compositeTypes.constFind(t.iface());
    return (iter == compositeTypes.constEnd())
            ? QQmlPropertyCache::ConstPtr()
            : propertyCacheForPotentialInlineComponentType(t, iter);
}

QVarLengthArray<QQmlPropertyCache::ConstPtr, 4>
QQmlMetaTypeData::findPropertyCachesInCompositeTypes(QMetaType t) const
{
    QVarLengthArray<QQmlPropertyCache::ConstPtr, 4> result;
    const auto [begin, end] = compositeTypes.equal_range(t.iface());
    for (auto iter = begin; iter != end; ++iter) {
        if (auto cache = propertyCacheForPotentialInlineComponentType(t, iter))
            result.append(std::move(cache));
    }
    return result;
}

struct CacheLocation
{
    QQmlRefPointer<QV4::CompiledData::CompilationUnit> compilationUnit;
    int objectIndex = -1;
};

static int
objectIndexForCompositeType(const QQmlRefPointer<QV4::CompiledData::CompilationUnit> &unit,
                            QMetaType t)
{
    if (t != unit->metaType()) {
        for (const auto &icDatum : std::as_const(unit->inlineComponentData)) {
            if (icDatum.qmlType.typeId() == t)
                return icDatum.objectIndex;
        }
    }
    return 0;
}

static QQmlType typeForObject(const QQmlRefPointer<QV4::CompiledData::CompilationUnit> &unit,
                              int objectIndex)
{
    if (objectIndex == 0)
        return unit->qmlType;
    for (const auto &icDatum : std::as_const(unit->inlineComponentData)) {
        if (icDatum.objectIndex == objectIndex)
            return icDatum.qmlType;
    }

    return QQmlType();
}

static CacheLocation locateBaseTypeCache(const CacheLocation &location)
{
    const QQmlRefPointer<QV4::CompiledData::CompilationUnit> &unit = location.compilationUnit;

    const QV4::ResolvedTypeReference *typeRef =
            unit->resolvedType(unit->objectAt(location.objectIndex)->inheritedTypeNameIndex);
    if (!typeRef)
        return CacheLocation();

    const QQmlType baseType = typeRef->type();
    const QQmlRefPointer<QV4::CompiledData::CompilationUnit> baseUnit =
            typeRef->isSelfReference() ? unit : typeRef->compilationUnit();

    if (!baseUnit)
        return CacheLocation();

    return { baseUnit,
             baseType.isInlineComponent()
                     ? baseUnit->inlineComponentData.value(baseType.elementName()).objectIndex
                     : 0 };
}

const QMetaObject *QQmlMetaTypeData::metaObjectForCompositeType(QMetaType t)
{
    const auto iter = compositeTypes.constFind(t.iface());
    return iter == compositeTypes.constEnd() ? nullptr : metaObjectForCompositeType(t, iter);
}

const QMetaObject *QQmlMetaTypeData::metaObjectForCompositeType(
        QMetaType t, const CompositeTypes::const_iterator &iter)
{
    const QQmlRefPointer<QV4::CompiledData::CompilationUnit> &unit = *iter;

    // A compilation unit that failed to produce property caches has no meta objects.
    if (unit->propertyCaches.isEmpty())
        return nullptr;

    const int objectIndex = objectIndexForCompositeType(unit, t);
    return metaObjectForCompositeType(unit, objectIndex);
}

const QMetaObject *QQmlMetaTypeData::metaObjectForCompositeType(
        const QQmlRefPointer<QV4::CompiledData::CompilationUnit> &compilationUnit, int objectIndex)
{
    Q_ASSERT(compilationUnit);

    QQmlPropertyCache::ConstPtr cache = compilationUnit->propertyCaches.at(objectIndex);
    Q_ASSERT(cache);

    if (const QMetaObject *metaObject = cache->metaObject())
        return metaObject;

    CacheLocation location =  {compilationUnit, objectIndex};
    while (location.compilationUnit
           && !location.compilationUnit->propertyCaches.needsVMEMetaObject(location.objectIndex)) {
        location = locateBaseTypeCache(location);
    }

    // If the property cache needs no VME metaobject at all, we should have seen the metaobject
    // already above.
    Q_ASSERT(location.compilationUnit);

    const QQmlPropertyCache::ConstPtr &parent = cache->parent();
    Q_ASSERT(parent);
    if (!parent->metaObject()) {
        const CacheLocation parentLocation = locateBaseTypeCache(location);
        metaObjectForCompositeType(parentLocation.compilationUnit, parentLocation.objectIndex);
    }

    const QMetaObject *metaObject = cache->createMetaObject();

    // Only the root object and inline component roots have a type. Other objects with dynamic
    // properties get a meta object, but there is no type to map it back to.
    if (const QQmlType type = typeForObject(location.compilationUnit, location.objectIndex);
            type.isValid()) {
        metaObjectToType.insert(metaObject, type.priv());
    }

    return metaObject;
}

void QQmlMetaTypeData::clearCompositeType(
        const QQmlRefPointer<QV4::CompiledData::CompilationUnit> &cu)
{
    if (cu->isESModule())
        cu->dependentScripts.clear();

    if (cu->propertyCaches.isEmpty())
        return;

    const auto forget = [&](int objectIndex, const QQmlType &type) {
        if (!type.isValid() || !cu->propertyCaches.needsVMEMetaObject(objectIndex))
            return;
        if (const QMetaObject *metaObject = cu->propertyCaches.at(objectIndex)->metaObject())
            metaObjectToType.remove(metaObject, type.priv());
    };

    forget(0, cu->qmlType);
    for (const auto &icDatum : std::as_const(cu->inlineComponentData))
        forget(icDatum.objectIndex, icDatum.qmlType);
}

void QQmlMetaTypeData::clearCompositeTypes()
{
    // Unregister all remaining composite types.
    // Avoid deletion recursion (via QQmlTypePrivate dtor) by moving them out of the way first.
    CompositeTypes emptyComposites;
    emptyComposites.swap(compositeTypes);

    // ECMAScript modules can form cycles. Clear the edges first, so that we don't leak memory.
    for (const auto &cu : std::as_const(emptyComposites))
        clearCompositeType(cu);
}

void QQmlMetaTypeData::clearCompositeMetaTypes()
{
    for (const auto &compositeMetaType : std::as_const(compositeMetaTypes)) {
        Q_ASSERT(compositeMetaType.type);
        QMetaType::unregisterMetaType(QMetaType(compositeMetaType.type));
        delete compositeMetaType.type;

        Q_ASSERT(compositeMetaType.listType);
        QMetaType::unregisterMetaType(QMetaType(compositeMetaType.listType));
        delete compositeMetaType.listType;
    }
    compositeMetaTypes.clear();
}

QT_END_NAMESPACE
