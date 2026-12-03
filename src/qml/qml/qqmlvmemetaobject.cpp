// Copyright (C) 2016 The Qt Company Ltd.
// Copyright (C) 2016 BasysKom GmbH.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant

#include "qqmlvmemetaobject_p.h"

#include <private/qqmlabstractbinding_p.h>
#include <private/qqmlrefcount_p.h>
#include "qqmlpropertyvalueinterceptor_p.h"
#include <qqmlinfo.h>

#include <private/qqmlglobal_p.h>

#include <private/qqmlpropertycachecreator_p.h>
#include <private/qqmlpropertycachemethodarguments_p.h>
#include <private/qqmlvaluetypewrapper_p.h>
#include <private/qv4functionobject_p.h>
#include <private/qv4jscall_p.h>
#include <private/qv4object_p.h>
#include <private/qv4qobjectwrapper_p.h>
#include <private/qv4runtime_p.h>
#include <private/qv4scopedvalue_p.h>
#include <private/qv4sequenceobject_p.h>
#include <private/qv4variantassociationobject_p.h>
#include <private/qv4variantobject_p.h>

#include <QtCore/qmetasequence.h>
#include <QtCore/qvarlengtharray.h>

#include <climits> // for CHAR_BIT

QT_BEGIN_NAMESPACE

QQmlVMEResolvedList::QQmlVMEResolvedList(QQmlListProperty<QObject> *prop)
{
    // see QQmlVMEMetaObject::metaCall for how this was constructed
    auto encodedIndex = quintptr(prop->data);
    constexpr quintptr usableBits = sizeof(quintptr) * CHAR_BIT;
    quintptr inheritanceDepth = encodedIndex >> (usableBits / 2);
    m_id = encodedIndex & ((quintptr(1) << (usableBits / 2)) - 1);

    // walk up to the correct meta object if necessary
    auto mo = static_cast<QQmlVMEMetaObject *>(QObjectPrivate::get(prop->object)->metaObject);
    while (inheritanceDepth--)
        mo = mo->parentVMEMetaObject();
    m_metaObject = mo;
    Q_ASSERT(m_metaObject);
    Q_ASSERT(::strstr(m_metaObject->toDynamicMetaObject(prop->object)
                              ->property(m_metaObject->propOffset() + m_id)
                              .typeName(),
                      "QQmlListProperty"));
    Q_ASSERT(m_metaObject->object.data() == prop->object);

    // readPropertyAsList() with checks transformed into Q_ASSERT
    // and without allocation.
    if (m_metaObject->m_propertyAndMethodStorage.isUndefined()
        && m_metaObject->m_propertyAndMethodStorage.valueRef()) {
        return;
    }

    if (auto *md = static_cast<QV4::MemberData *>(
                m_metaObject->m_propertyAndMethodStorage.asManaged())) {
        const QV4::Value *v = md->data() + m_id;
        Q_ASSERT(v->as<QV4::Object>());
        m_list = static_cast<QV4::Heap::Object *>(v->heapObject());
        Q_ASSERT(m_list);
    }
}

void QQmlVMEResolvedList::append(QObject *o) const
{
    Q_ASSERT(isValid());

    QV4::Scope scope(m_list->internalClass->engine);
    QV4::Heap::ArrayData *arrayData = m_list->arrayData;

    const uint length = arrayData->length();
    if (Q_UNLIKELY(length == std::numeric_limits<uint>::max())) {
        scope.engine->throwRangeError(QLatin1String("Too many elements."));
        return;
    }

    QV4::ScopedObject object(scope, m_list);
    QV4::ArrayData::realloc(object, QV4::Heap::ArrayData::Simple, length + 1, false);
    QV4::ScopedValue wrappedObject(scope, QV4::QObjectWrapper::wrap(scope.engine, o));
    arrayData->vtable()->put(
            object, length, wrappedObject);
}

QObject *QQmlVMEResolvedList::at(qsizetype i) const
{
    Q_ASSERT(isValid());

    QV4::Scope scope(m_list->internalClass->engine);
    QV4::Scoped<QV4::QObjectWrapper> result(scope, m_list->arrayData->get(i));
    return result ? result->object() : nullptr;
}

void QQmlVMEResolvedList::replace(qsizetype i, QObject *o) const
{
    Q_ASSERT(isValid());

    QV4::Scope scope(m_list->internalClass->engine);
    QV4::ScopedObject object(scope, m_list);
    QV4::ScopedValue wrappedObject(scope, QV4::QObjectWrapper::wrap(scope.engine, o));
    m_list->arrayData->vtable()->put(object, i, wrappedObject);
}

QQmlVMEResolvedList::~QQmlVMEResolvedList() = default;

void QQmlVMEResolvedList::activateSignal() const
{
    m_metaObject->activate(m_metaObject->object.data(), int(m_id), nullptr);
}

void QQmlVMEMetaObject::list_append(QQmlListProperty<QObject> *prop, QObject *o)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return;
    resolved.append(o);
    resolved.activateSignal();
}

void QQmlVMEMetaObject::list_append_nosignal(QQmlListProperty<QObject> *prop, QObject *o)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return;
    resolved.append(o);
}

static qsizetype list_count(QQmlListProperty<QObject> *prop)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return 0;
    return resolved.size();
}

static QObject *list_at(QQmlListProperty<QObject> *prop, qsizetype index)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return nullptr;
    return resolved.at(index);
}

void QQmlVMEMetaObject::list_clear(QQmlListProperty<QObject> *prop)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return;
    resolved.clear();
    resolved.activateSignal();
}

void QQmlVMEMetaObject::list_clear_nosignal(QQmlListProperty<QObject> *prop)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return;
    resolved.clear();
}

static void list_replace(QQmlListProperty<QObject> *prop, qsizetype index, QObject *o)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return;
    resolved.replace(index, o);
    resolved.activateSignal();
}

static void list_removeLast(QQmlListProperty<QObject> *prop)
{
    const QQmlVMEResolvedList resolved(prop);
    if (!resolved.isValid())
        return;
    resolved.removeLast();
    resolved.activateSignal();
}

QQmlVMEVariantQObjectPtr::QQmlVMEVariantQObjectPtr()
    : QQmlGuard<QObject>(QQmlVMEVariantQObjectPtr::objectDestroyedImpl, nullptr), m_target(nullptr), m_index(-1)
{
}

void QQmlVMEVariantQObjectPtr::objectDestroyedImpl(QQmlGuardImpl *guard)
{
    auto This = static_cast<QQmlVMEVariantQObjectPtr *>(guard);
    if (!This->m_target || QQmlData::wasDeleted(This->m_target->object.data()))
        return;

    if (This->m_index >= 0) {
        QV4::ExecutionEngine *v4 = This->m_target->m_propertyAndMethodStorage.engine();
        if (v4) {
            QV4::Scope scope(v4);
            QV4::Scoped<QV4::MemberData> sp(scope, This->m_target->m_propertyAndMethodStorage.value());
            if (sp) {
                QV4::PropertyIndex index{ sp->d(), sp->d()->values.values + This->m_index };
                index.set(v4, QV4::Value::nullValue());
            }
        }

        This->m_target->activate(This->m_target->object.data(), This->m_index, nullptr);
    }
}

void QQmlVMEVariantQObjectPtr::setGuardedValue(QObject *obj, QQmlVMEMetaObject *target, int index)
{
    m_target = target;
    m_index = index;
    setObject(obj);
}

class QQmlVMEMetaObjectEndpoint : public QQmlNotifierEndpoint
{
public:
    QQmlVMEMetaObjectEndpoint();
    void tryConnect();

    enum Tag {
        NoTag,
        EndPointIsConnected
    };

    QTaggedPointer<QQmlVMEMetaObject, Tag> metaObject;
};

QQmlVMEMetaObjectEndpoint::QQmlVMEMetaObjectEndpoint()
    : QQmlNotifierEndpoint(QQmlNotifierEndpoint::QQmlVMEMetaObjectEndpoint)
{
}

void QQmlVMEMetaObjectEndpoint_callback(QQmlNotifierEndpoint *e, void **)
{
    QQmlVMEMetaObjectEndpoint *vmee = static_cast<QQmlVMEMetaObjectEndpoint*>(e);
    vmee->tryConnect();
}

void QQmlVMEMetaObjectEndpoint::tryConnect()
{
    int aliasId = this - metaObject->m_aliasEndpoints;

    if (metaObject.tag() == EndPointIsConnected) {
        // This is actually notify. Aliases are after regular properties in the MetaObject.
        // So add propCount() to get the signal index.
        int sigIdx = aliasId + metaObject->propCount();
        metaObject->activate(metaObject->object.data(), sigIdx, nullptr);
    } else if (metaObject->findCompiledObject()) {
        const QQmlPropertyData *aliasProperty
                = metaObject->cache->property(metaObject->aliasOffset() + aliasId);
        const int targetPropertyIndex = aliasProperty ? aliasProperty->aliasTarget() : -1;

        if (targetPropertyIndex != -1) {
            QQmlRefPointer<QQmlContextData> ctxt = metaObject->m_ctxt;
            QObject *target = ctxt->idValue(aliasProperty->aliasTargetObjectId());
            if (!target)
                return;

            QQmlPropertyIndex encodedIndex = QQmlPropertyIndex::fromEncoded(targetPropertyIndex);
            int coreIndex = encodedIndex.coreIndex();
            int valueTypeIndex = encodedIndex.valueTypeIndex();
            const QQmlPropertyData *pd = QQmlData::ensurePropertyCache(target)->property(coreIndex);
            if (pd && valueTypeIndex != -1 && !QQmlMetaType::valueType(pd->propType())) {
                // deep alias
                const QQmlPropertyCache::ConstPtr newPropertyCache
                        = QQmlMetaType::propertyCacheForType(pd->propType());
                void *argv[1] = { &target };
                QMetaObject::metacall(target, QMetaObject::ReadProperty, coreIndex, argv);
                if (!target)
                    return;
                Q_ASSERT(newPropertyCache);
                pd = newPropertyCache->property(valueTypeIndex);
            }
            if (!pd)
                return;

            if (pd->notifyIndex() != -1 && ctxt->engine())
                QQmlData::connectEndpoint(this, target, pd->notifyIndex(), ctxt->engine());
        }

        metaObject.setTag(EndPointIsConnected);
    }
}


QQmlInterceptorMetaObject::QQmlInterceptorMetaObject(QObject *obj, const QQmlPropertyCache::ConstPtr &cache)
    : object(obj),
      cache(cache)
{
    QObjectPrivate *op = QObjectPrivate::get(obj);

    if (op->metaObject) {
        parent = op->metaObject;
        // Use the extra flag in QBiPointer to know if we can safely cast parent.asT1() to QQmlVMEMetaObject*
        parent.setFlagValue(QQmlData::get(obj)->hasVMEMetaObject);
    } else {
        parent = obj->metaObject();
    }

    op->metaObject = this;
    QQmlData::get(obj)->hasInterceptorMetaObject = true;
}

QQmlInterceptorMetaObject::~QQmlInterceptorMetaObject()
{

}

static bool propertyIndicesConflict(QQmlPropertyIndex a, QQmlPropertyIndex b)
{
    if (a.coreIndex() != b.coreIndex())
        return false;

    if (!a.hasValueTypeIndex() || !b.hasValueTypeIndex())
        return true;

    return a.valueTypeIndex() == b.valueTypeIndex();
}

void QQmlInterceptorMetaObject::registerInterceptor(QQmlPropertyIndex index, QQmlPropertyValueInterceptor *interceptor)
{
    for (QQmlPropertyValueInterceptor *vi = interceptors; vi; vi = vi->m_next) {
        if (Q_UNLIKELY(propertyIndicesConflict(vi->m_propertyIndex, index))) {
            qWarning() << "Attempting to set another interceptor on"
                       << object->metaObject()->className() << "property"
                       << object->metaObject()->property(index.coreIndex()).name()
                       << "- unsupported";
        }
    }

    interceptor->m_propertyIndex = index;
    interceptor->m_next = interceptors;
    interceptors = interceptor;
}

/*!
 * \internal
 *
 * Rewrite (or drop) each interceptor's target coreIndex when the property
 * layout of a VME level changes: \a coreBase is that level's property offset.
 * A coreIndex inside the level's property block
 * [\a{coreBase}, \a{coreBase} + oldToNew.size()) maps through oldToNew (-1
 * drops the interceptor), while anything at or beyond it (the level's aliases
 * and the members of derived levels) shifts by delta.
 *
 * Used by the QML preview's in-place patch.
 */
void QQmlInterceptorMetaObject::remapInterceptorPropertyIndices(int coreBase,
                                                                const QList<int> &oldToNew,
                                                                int delta)
{
    const int oldPropCount = oldToNew.size();
    QQmlPropertyValueInterceptor **link = &interceptors;
    while (QQmlPropertyValueInterceptor *vi = *link) {
        const int local = vi->m_propertyIndex.coreIndex() - coreBase;
        int newCore;
        if (local < 0) {
            newCore = vi->m_propertyIndex.coreIndex(); // below the changed level: unchanged
        } else if (local < oldPropCount) {
            const bool dropInterceptor = (oldToNew[local] == -1);
            newCore = dropInterceptor ? -1 : coreBase + oldToNew[local];
        } else {
            // This level's aliases and the members of derived levels.
            newCore = vi->m_propertyIndex.coreIndex() + delta;
        }

        if (newCore == vi->m_propertyIndex.coreIndex()) {
            link = &vi->m_next;
            continue;
        }
        if (newCore < 0) {
            // The intercepted property was removed: unlink the interceptor.
            *link = vi->m_next;
            continue;
        }
        vi->m_propertyIndex = QQmlPropertyIndex(newCore, vi->m_propertyIndex.valueTypeIndex());
        link = &vi->m_next;
    }
}

int QQmlInterceptorMetaObject::metaCall(QObject *o, QMetaObject::Call c, int id, void **a)
{
    Q_ASSERT(o == object.data());
    Q_UNUSED(o);

    if (intercept(c, id, a))
        return -1;
    return object->qt_metacall(c, id, a);
}

bool QQmlInterceptorMetaObject::doIntercept(QMetaObject::Call c, int id, void **a)
{
    for (QQmlPropertyValueInterceptor *vi = interceptors; vi; vi = vi->m_next) {
        if (vi->m_propertyIndex.coreIndex() != id)
            continue;

        const int valueIndex = vi->m_propertyIndex.valueTypeIndex();
        const QQmlData *data = QQmlData::get(object.data());
        const QMetaType metaType = data->propertyCache->property(id)->propType();

        if (metaType.isValid()) {
            if (valueIndex != -1 && c == QMetaObject::WriteProperty) {

                // If we didn't intend to change the property this interceptor cares about,
                // then don't bother intercepting it. There may be an animation running on
                // the property. We shouldn't disturb it.
                const int changedProperty
                        = (*static_cast<int *>(a[3]) & QQmlPropertyData::HasInternalIndex)
                            ? *static_cast<int *>(a[4])
                            : QV4::ReferenceObject::AllProperties;
                if (changedProperty == QV4::ReferenceObject::AllProperties
                        || changedProperty == valueIndex) {
                    // TODO: handle intercepting bindable properties for value types?
                    QQmlGadgetPtrWrapper *valueType = QQmlGadgetPtrWrapper::instance(
                                data->context->engine(), metaType);
                    Q_ASSERT(valueType);

                    //
                    // Consider the following case:
                    //  color c = { 0.1, 0.2, 0.3 }
                    //  interceptor exists on c.r
                    //  write { 0.2, 0.4, 0.6 }
                    //
                    // The interceptor may choose not to update the r component at this
                    // point (for example, a behavior that creates an animation). But we
                    // need to ensure that the g and b components are updated correctly.
                    //
                    // So we need to perform a full write where the value type is:
                    //    r = old value, g = new value, b = new value
                    //
                    // And then call the interceptor which may or may not write the
                    // new value to the r component.
                    //
                    // This will ensure that the other components don't contain stale data
                    // and any relevant signals are emitted.
                    //
                    // To achieve this:
                    //   (1) Store the new value type as a whole (needed due to
                    //       aliasing between a[0] and static storage in value type).
                    //   (2) Read the entire existing value type from object -> valueType temp.
                    //   (3) Read the previous value of the component being changed
                    //       from the valueType temp.
                    //   (4) Write the entire new value type into the temp.
                    //   (5) Overwrite the component being changed with the old value.
                    //   (6) Perform a full write to the value type (which may emit signals etc).
                    //   (7) Issue the interceptor call with the new component value.
                    //

                    QMetaProperty valueProp = valueType->property(valueIndex);
                    QVariant newValue(metaType, a[0]);

                    valueType->read(object.data(), id);
                    QVariant prevComponentValue = valueType->readOnGadget(valueProp);

                    valueType->setValue(newValue);
                    QVariant newComponentValue = valueType->readOnGadget(valueProp);

                    // If the intercepted value seemingly has not changed, we still need to
                    // invoke the interceptor. There may be a pending animation that will
                    // change the value soon. Such an animation needs to be canceled if the
                    // current value is explicitly set.
                    // So, we cannot return here if prevComponentValue == newComponentValue.
                    valueType->writeOnGadget(valueProp, std::move(prevComponentValue));
                    valueType->write(
                        object.data(), id,
                        QQmlPropertyData::DontRemoveBinding | QQmlPropertyData::BypassInterceptor,
                        QV4::ReferenceObject::AllProperties);

                    vi->write(newComponentValue);
                    return true;
                }
            } else if (c == QMetaObject::WriteProperty) {
                vi->write(QVariant(metaType, a[0]));
                return true;
            } else {
                object->qt_metacall(c, id, a);
                QUntypedBindable target = *reinterpret_cast<QUntypedBindable *>(a[0]);
                return vi->bindable(reinterpret_cast<QUntypedBindable *>(a[0]), target);
            }
        }
    }

    return false;
}

static const QMetaObject *stringCastMetaObject(QObject *o, const QMetaObject *top)
{
    for (const QMetaObject *mo = top; mo; mo = mo->superClass()) {
        if (o->qt_metacast(mo->className()) != nullptr)
            return mo;
    }
    return nullptr;
}

#if QT_VERSION >= QT_VERSION_CHECK(7, 0, 0)
const QMetaObject *QQmlInterceptorMetaObject::toDynamicMetaObject(QObject *o) const
#else
QMetaObject *QQmlInterceptorMetaObject::toDynamicMetaObject(QObject *o)
#endif
{
    // QQmlVMEMetaObject resolves the meta objects of composite types before calling this.
    if (!metaObject) {
        metaObject = cache->metaObject();
        Q_ASSERT(metaObject);
    }

    const QMetaObject *mo = nullptr;
    if (Q_UNLIKELY(metaObject.tag() == MetaObjectInvalid))
        mo = stringCastMetaObject(o, metaObject->superClass());
    if (!mo)
        mo = metaObject.data();

#if QT_VERSION >= QT_VERSION_CHECK(7, 0, 0)
    return mo;
#else
    return const_cast<QMetaObject *>(mo);
#endif
}

const QMetaObject *QQmlVMEMetaObject::ensureMetaObject()
{
    if (metaObject)
        return metaObject.data();

    if (const QMetaObject *mo = cache->metaObject()) {
        metaObject = mo;
    } else {
        Q_ASSERT(m_compilationUnit);
        Q_ASSERT(m_compilationUnit->propertyCachesPtr()->at(m_qmlObjectId) == cache);
        metaObject = QQmlMetaType::metaObjectForCompositeType(
                m_compilationUnit->baseCompilationUnit(), m_qmlObjectId);
    }
    return metaObject.data();
}

#if QT_VERSION >= QT_VERSION_CHECK(7, 0, 0)
const QMetaObject *QQmlVMEMetaObject::toDynamicMetaObject(QObject *o) const
#else
QMetaObject *QQmlVMEMetaObject::toDynamicMetaObject(QObject *o)
#endif
{
    ensureMetaObject();
    return QQmlInterceptorMetaObject::toDynamicMetaObject(o);
}

QQmlVMEMetaObject::QQmlVMEMetaObject(
        QV4::ExecutionEngine *engine, QObject *obj, const QQmlPropertyCache::ConstPtr &cache,
        const QQmlRefPointer<QV4::ExecutableCompilationUnit> &qmlCompilationUnit,
        int qmlObjectId)
    : QQmlInterceptorMetaObject(obj, cache)
    , m_engine(engine)
    , m_ctxt(QQmlData::get(obj, true)->outerContext)
    , m_aliasEndpoints(nullptr)
    , m_compilationUnit(qmlCompilationUnit)
    , m_qmlObjectId(qmlObjectId)
{
    Q_ASSERT(engine);
    QQmlData::get(obj)->hasVMEMetaObject = true;

    if (const QV4::CompiledData::Object *compiledObject = findCompiledObject()) {
        m_numAliases = compiledObject->nAliases;
        if (const uint size = compiledObject->nProperties + compiledObject->nFunctions) {
            QV4::Heap::MemberData *data = QV4::MemberData::allocate(engine, size);
            // we only have a weak reference below; if the VMEMetaObject is already marked
            // (triggered by the allocate call above)
            // we therefore might never mark the member data; consequently, mark it now
            QV4::WriteBarrier::markCustom(engine, [data](QV4::MarkStack *ms) {
                data->mark(ms);
            });
            m_propertyAndMethodStorage.set(engine, data);
            std::fill(data->values.values, data->values.values + data->values.size, QV4::Encode::undefined());

            // Need JS wrapper to ensure properties/methods are marked.
            ensureQObjectWrapper();
        }

        // Counts retrieved from the property cache should reflect the CompiledObject
        Q_ASSERT(propCount() == compiledObject->propertyCount());
        Q_ASSERT(aliasCount() == compiledObject->aliasCount());
        Q_ASSERT(signalCount() == compiledObject->signalCount()
                         + compiledObject->propertyCount()
                         + compiledObject->aliasCount());
        Q_ASSERT(methodCount() == compiledObject->functionCount());
    }

    // We rely on ordering of properties, alias, signals, and methods.
    Q_ASSERT(aliasOffset() == propOffset() + propCount());
    Q_ASSERT(methodOffset() == signalOffset() + signalCount());
}

QQmlVMEMetaObject::~QQmlVMEMetaObject()
{
    if (parent.isT1()) parent.asT1()->objectDestroyed(object.data());
    delete [] m_aliasEndpoints;

    qDeleteAll(m_varObjectGuards);
}

QV4::MemberData *QQmlVMEMetaObject::propertyAndMethodStorageAsMemberData() const
{
    if (m_propertyAndMethodStorage.isUndefined()) {
        if (m_propertyAndMethodStorage.valueRef())
            // in some situations, the QObject wrapper (and associated data,
            // such as the varProperties array) will have been cleaned up, but the
            // QObject ptr will not yet have been deleted (eg, waiting on deleteLater).
            // In this situation, return 0.
            return nullptr;
    }

    return static_cast<QV4::MemberData*>(m_propertyAndMethodStorage.asManaged());
}

void QQmlVMEMetaObject::writeProperty(int id, int v)
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md)
        md->set(m_engine, id, QV4::Value::fromInt32(v));
}

void QQmlVMEMetaObject::writeProperty(int id, bool v)
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md)
        md->set(m_engine, id, QV4::Value::fromBoolean(v));
}

void QQmlVMEMetaObject::writeProperty(int id, double v)
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md)
        md->set(m_engine, id, QV4::Value::fromDouble(v));
}

void QQmlVMEMetaObject::writeProperty(int id, const QString& v)
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md) {
        QV4::Scope scope(m_engine);
        QV4::Scoped<QV4::MemberData>(scope, md)->set(m_engine, id, m_engine->newString(v));
    }
}

void QQmlVMEMetaObject::writeProperty(int id, QObject* v)
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md) {
        QV4::Scope scope(m_engine);
        QV4::Scoped<QV4::MemberData>(scope, md)->set(m_engine, id, QV4::Value::fromReturnedValue(
                                                         QV4::QObjectWrapper::wrap(m_engine, v)));
    }

    QQmlVMEVariantQObjectPtr *guard = getQObjectGuardForProperty(id);
    if (v && !guard) {
        guard = new QQmlVMEVariantQObjectPtr();
        m_varObjectGuards.append(guard);
    }
    if (guard)
        guard->setGuardedValue(v, this, id);
}

int QQmlVMEMetaObject::readPropertyAsInt(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return 0;

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    if (!sv->isInt32())
        return 0;
    return sv->integerValue();
}

bool QQmlVMEMetaObject::readPropertyAsBool(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return false;

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    if (!sv->isBoolean())
        return false;
    return sv->booleanValue();
}

double QQmlVMEMetaObject::readPropertyAsDouble(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return 0.0;

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    if (!sv->isDouble())
        return 0.0;
    return sv->doubleValue();
}

QString QQmlVMEMetaObject::readPropertyAsString(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QString();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    if (QV4::String *s = sv->stringValue())
        return s->toQString();
    return QString();
}

QUrl QQmlVMEMetaObject::readPropertyAsUrl(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QUrl();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QUrl)
        return QUrl();
    return v->d()->data().value<QUrl>();
}

QDate QQmlVMEMetaObject::readPropertyAsDate(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QDate();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QDate)
        return QDate();
    return v->d()->data().value<QDate>();
}

QTime QQmlVMEMetaObject::readPropertyAsTime(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QTime();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QTime)
        return QTime();
    return v->d()->data().value<QTime>();
}

QDateTime QQmlVMEMetaObject::readPropertyAsDateTime(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QDateTime();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QDateTime)
        return QDateTime();
    return v->d()->data().value<QDateTime>();
}

#if QT_CONFIG(regularexpression)
QRegularExpression QQmlVMEMetaObject::readPropertyAsRegularExpression(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QRegularExpression();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QRegularExpression)
        return QRegularExpression();
    return v->d()->data().value<QRegularExpression>();
}
#endif

QSizeF QQmlVMEMetaObject::readPropertyAsSizeF(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QSizeF();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QSizeF)
        return QSizeF();
    return v->d()->data().value<QSizeF>();
}

QPointF QQmlVMEMetaObject::readPropertyAsPointF(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QPointF();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QPointF)
        return QPointF();
    return v->d()->data().value<QPointF>();
}

QObject* QQmlVMEMetaObject::readPropertyAsQObject(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return nullptr;

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::QObjectWrapper *wrapper = sv->as<QV4::QObjectWrapper>();
    if (!wrapper)
        return nullptr;
    return wrapper->object();
}

void QQmlVMEMetaObject::initPropertyAsList(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return;

    QV4::Scope scope(m_engine);
    QV4::ScopedObject v(scope, *(md->data() + id));
    if (!v) {
        v = m_engine->newObject();
        v->arrayCreate();
        md->set(m_engine, id, v);
    }
}

QRectF QQmlVMEMetaObject::readPropertyAsRectF(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QRectF();

    QV4::Scope scope(m_engine);
    QV4::ScopedValue sv(scope, *(md->data() + id));
    const QV4::VariantObject *v = sv->as<QV4::VariantObject>();
    if (!v || v->d()->data().userType() != QMetaType::QRectF)
        return QRectF();
    return v->d()->data().value<QRectF>();
}

int QQmlVMEMetaObject::metaCall(QObject *o, QMetaObject::Call c, int _id, void **a)
{
    Q_ASSERT(o == object.data());
    Q_UNUSED(o);

    int id = _id;

    if (intercept(c, _id, a))
        return -1;

    if (c == QMetaObject::ReadProperty || c == QMetaObject::WriteProperty || c == QMetaObject::ResetProperty || c == QMetaObject::BindableProperty) {
        if (id >= propOffset()) {
            id -= propOffset();

            const QQmlPropertyData *propertyData = cache->property(_id);
            if (!propertyData->isAlias()) {

                // the context can be null if accessing var properties from cpp after re-parenting an item.
                QQmlEnginePrivate *ep = (m_ctxt.isNull() || m_ctxt->engine() == nullptr)
                        ? nullptr
                        : QQmlEnginePrivate::get(m_ctxt->engine());

                if (c == QMetaObject::ReadProperty) {
                    if (propertyData->isQList()) {
                        // _id because this is an absolute property ID.
                        const QQmlPropertyData *propertyData = cache->property(_id);
                        const QMetaType propType = propertyData->propType();

                        if (propType.flags().testFlag(QMetaType::IsQmlList)) {
                            if (!getListProperty(
                                        id, static_cast<QQmlListProperty<QObject> *>(a[0]))) {
                                return -1;
                            }
                        } else if (QV4::MemberData *md = propertyAndMethodStorageAsMemberData()) {
                            // Value type list
                            QV4::Scope scope(m_engine);
                            QV4::Scoped<QV4::Sequence> sequence(scope, *(md->data() + id));
                            switch (QV4::SequencePrototype::getRawContainer(
                                    sequence, a[0], propType)) {
                            case QV4::SequencePrototype::Copied:
                            case QV4::SequencePrototype::WasEqual:
                                break;
                            case QV4::SequencePrototype::TypeMismatch:
                                // sequence can be undefined, in which case this is an empty list
                                // by definition.
                                propType.destruct(a[0]);
                                propType.construct(a[0]);
                                break;
                            }
                        } else {
                            qmlWarning(object.data()) << "Cannot find member data";
                        }
                    } else {
                        const QV4::CompiledData::CommonType t
                                = QQmlPropertyCacheCreatorBase::propertyTypeForMetaType(
                                    propertyData->propType());
                        switch (t) {
                        case QV4::CompiledData::CommonType::Void:
                            break;
                        case QV4::CompiledData::CommonType::Int:
                            *reinterpret_cast<int *>(a[0]) = readPropertyAsInt(id);
                            break;
                        case QV4::CompiledData::CommonType::Bool:
                            *reinterpret_cast<bool *>(a[0]) = readPropertyAsBool(id);
                            break;
                        case QV4::CompiledData::CommonType::Real:
                            *reinterpret_cast<double *>(a[0]) = readPropertyAsDouble(id);
                            break;
                        case QV4::CompiledData::CommonType::String:
                            *reinterpret_cast<QString *>(a[0]) = readPropertyAsString(id);
                            break;
                        case QV4::CompiledData::CommonType::Url:
                            *reinterpret_cast<QUrl *>(a[0]) = readPropertyAsUrl(id);
                            break;
                        case QV4::CompiledData::CommonType::Date:
                            *reinterpret_cast<QDate *>(a[0]) = readPropertyAsDate(id);
                            break;
                        case QV4::CompiledData::CommonType::DateTime:
                            *reinterpret_cast<QDateTime *>(a[0]) = readPropertyAsDateTime(id);
                            break;
                        case QV4::CompiledData::CommonType::RegExp:
#if QT_CONFIG(regularexpression)
                            *reinterpret_cast<QRegularExpression *>(a[0])
                                = readPropertyAsRegularExpression(id);
#endif
                            break;
                        case QV4::CompiledData::CommonType::Rect:
                            *reinterpret_cast<QRectF *>(a[0]) = readPropertyAsRectF(id);
                            break;
                        case QV4::CompiledData::CommonType::Size:
                            *reinterpret_cast<QSizeF *>(a[0]) = readPropertyAsSizeF(id);
                            break;
                        case QV4::CompiledData::CommonType::Point:
                            *reinterpret_cast<QPointF *>(a[0]) = readPropertyAsPointF(id);
                            break;
                        case QV4::CompiledData::CommonType::Time:
                            *reinterpret_cast<QTime *>(a[0]) = readPropertyAsTime(id);
                            break;
                        case QV4::CompiledData::CommonType::Var:
                            if (ep) {
                                *reinterpret_cast<QVariant *>(a[0]) = readPropertyAsVariant(id);
                            } else {
                                // if the context was disposed,
                                // we just return an invalid variant from read.
                                *reinterpret_cast<QVariant *>(a[0]) = QVariant();
                            }
                            break;
                        case QV4::CompiledData::CommonType::Invalid:
                            if (QV4::MemberData *md = propertyAndMethodStorageAsMemberData()) {
                                QV4::Scope scope(m_engine);
                                QV4::ScopedValue sv(scope, *(md->data() + id));

                                // _id because this is an absolute property ID.
                                const QQmlPropertyData *propertyData = cache->property(_id);

                                if (propertyData->isQObject()) {
                                    if (const auto *wrap = sv->as<QV4::QObjectWrapper>())
                                        *reinterpret_cast<QObject **>(a[0]) = wrap->object();
                                    else
                                        *reinterpret_cast<QObject **>(a[0]) = nullptr;
                                } else {
                                    const QMetaType propType = propertyData->propType();
                                    const void *data = nullptr;
                                    if (const auto *v = sv->as<QV4::VariantObject>()) {
                                        const QVariant &variant = v->d()->data();
                                        if (variant.metaType() == propType)
                                            data = variant.constData();
                                    }
                                    propType.destruct(a[0]);
                                    propType.construct(a[0], data);
                                }
                            } else {
                                qmlWarning(object.data()) << "Cannot find member data";
                            }
                        }
                    }
                } else if (c == QMetaObject::WriteProperty) {
                    bool needActivate = false;

                    if (propertyData->isQList()) {
                        const QMetaType propType = propertyData->propType();

                        if (propType.flags().testFlag(QMetaType::IsQmlList)) {
                            // Object list
                            QQmlListProperty<QObject> listProp;
                            if (!getListProperty(id, &listProp))
                                return -1;

                            QQmlListProperty<QObject> *input
                                    = static_cast<QQmlListProperty<QObject> *>(a[0]);

                            // First check if we need to do anything at all. If the lists are
                            // the same we don't.
                            if (listProp.count(&listProp) != input->count(input)) {
                                needActivate = true;
                            } else {
                                for (qsizetype i = 0, end = input->count(input); i < end; ++i) {
                                    if (listProp.at(&listProp, i) == input->at(input, i))
                                        continue;
                                    needActivate = true;
                                    break;
                                }
                            }

                            // Then clear the property and re-fill it using the input list,
                            // without sending separate signals for each element. We're sending a
                            // summary signal below.
                            if (needActivate) {
                                QQmlVMEMetaObject::list_clear_nosignal(&listProp);
                                for (qsizetype i = 0, end = input->count(input); i < end; ++i) {
                                    QQmlVMEMetaObject::list_append_nosignal(
                                            &listProp, input->at(input, i));
                                }
                            }
                        } else if (QV4::MemberData *md = propertyAndMethodStorageAsMemberData()) {
                            // Value type list
                            QV4::Scope scope(m_engine);
                            QV4::Scoped<QV4::Sequence> sequence(scope, *(md->data() + id));
                            switch (QV4::SequencePrototype::setRawContainer(
                                    sequence, a[0], propType)) {
                            case QV4::SequencePrototype::Copied:
                                needActivate = true;
                                break;
                            case QV4::SequencePrototype::WasEqual:
                                break;
                            case QV4::SequencePrototype::TypeMismatch: {
                                if (const QQmlType type = QQmlMetaType::qmlListType(propType);
                                        type.isSequentialContainer()) {
                                    sequence = QV4::SequencePrototype::fromData(
                                        m_engine, propType, type.listMetaSequence(), a[0]);
                                } else if (QMetaSequence::Iterable iterable;
                                        QMetaType::convert(
                                               propType, a[0],
                                               QMetaType::fromType<QMetaSequence::Iterable>(),
                                               &iterable)) {
                                    sequence = QV4::SequencePrototype::fromData(
                                        m_engine, propType, iterable.metaContainer(), a[0]);
                                } else {
                                    sequence = QV4::Encode::undefined();
                                }
                                md->set(m_engine, id, sequence);
                                if (sequence->isUndefined()) {
                                    qmlWarning(object.data())
                                            << "Could not create a QML sequence object for "
                                            << propType.name();
                                }
                                needActivate = true;
                            }
                            break;
                            }
                        } else {
                            qmlWarning(object.data()) << "Cannot find member data";
                        }
                    } else {
                        const QV4::CompiledData::CommonType t
                                = QQmlPropertyCacheCreatorBase::propertyTypeForMetaType(
                                        propertyData->propType());
                        switch (t) {
                        case QV4::CompiledData::CommonType::Void:
                            break;
                        case QV4::CompiledData::CommonType::Int:
                            needActivate = *reinterpret_cast<int *>(a[0]) != readPropertyAsInt(id);
                            writeProperty(id, *reinterpret_cast<int *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Bool:
                            needActivate = *reinterpret_cast<bool *>(a[0]) != readPropertyAsBool(id);
                            writeProperty(id, *reinterpret_cast<bool *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Real:
                            needActivate = *reinterpret_cast<double *>(a[0]) != readPropertyAsDouble(id);
                            writeProperty(id, *reinterpret_cast<double *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::String:
                            needActivate = *reinterpret_cast<QString *>(a[0]) != readPropertyAsString(id);
                            writeProperty(id, *reinterpret_cast<QString *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Url:
                            needActivate = *reinterpret_cast<QUrl *>(a[0]) != readPropertyAsUrl(id);
                            writeProperty(id, *reinterpret_cast<QUrl *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Date:
                            needActivate = *reinterpret_cast<QDate *>(a[0]) != readPropertyAsDate(id);
                            writeProperty(id, *reinterpret_cast<QDate *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::DateTime:
                            needActivate = *reinterpret_cast<QDateTime *>(a[0]) != readPropertyAsDateTime(id);
                            writeProperty(id, *reinterpret_cast<QDateTime *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::RegExp:
#if QT_CONFIG(regularexpression)
                            needActivate = *reinterpret_cast<QRegularExpression *>(a[0])
                                           != readPropertyAsRegularExpression(id);
                            writeProperty(id, *reinterpret_cast<QRegularExpression *>(a[0]));
#endif
                            break;
                        case QV4::CompiledData::CommonType::Rect:
                            needActivate = *reinterpret_cast<QRectF *>(a[0]) != readPropertyAsRectF(id);
                            writeProperty(id, *reinterpret_cast<QRectF *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Size:
                            needActivate = *reinterpret_cast<QSizeF *>(a[0]) != readPropertyAsSizeF(id);
                            writeProperty(id, *reinterpret_cast<QSizeF *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Point:
                            needActivate = *reinterpret_cast<QPointF *>(a[0]) != readPropertyAsPointF(id);
                            writeProperty(id, *reinterpret_cast<QPointF *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Time:
                            needActivate = *reinterpret_cast<QTime *>(a[0]) != readPropertyAsTime(id);
                            writeProperty(id, *reinterpret_cast<QTime *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Var:
                            if (ep)
                                writeKnownVarProperty(id, *reinterpret_cast<QVariant *>(a[0]));
                            break;
                        case QV4::CompiledData::CommonType::Invalid:
                            if (QV4::MemberData *md = propertyAndMethodStorageAsMemberData()) {
                                QV4::Scope scope(m_engine);
                                QV4::ScopedValue sv(scope, *(md->data() + id));

                                // _id because this is an absolute property ID.
                                const QQmlPropertyData *propertyData = cache->property(_id);

                                if (propertyData->isQObject()) {
                                    QObject *arg = *reinterpret_cast<QObject **>(a[0]);
                                    if (const auto *wrap = sv->as<QV4::QObjectWrapper>())
                                        needActivate = wrap->object() != arg;
                                    else if (arg != nullptr || !sv->isNull())
                                        needActivate = true;
                                    if (needActivate)
                                        writeProperty(id, arg);
                                } else {
                                    const QMetaType propType = propertyData->propType();
                                    if (const auto *v = sv->as<QV4::VariantObject>()) {
                                        QVariant &variant = v->d()->data();
                                        if (variant.metaType() != propType) {
                                            needActivate = true;
                                            variant = QVariant(propType, a[0]);
                                        } else if (!propType.equals(variant.constData(), a[0])) {
                                            needActivate = true;
                                            propType.destruct(variant.data());
                                            propType.construct(variant.data(), a[0]);
                                        }
                                    } else {
                                        needActivate = true;
                                        md->set(m_engine, id, m_engine->newVariantObject(
                                                    propType, a[0]));
                                    }
                                }
                            } else {
                                qmlWarning(object.data()) << "Cannot find member data";
                            }
                        }
                    }

                    if (needActivate)
                        activate(object.data(), id, nullptr);
                }

                return -1;
            }

            id -= propCount();

            if (id < aliasCount()) {
                const QV4::CompiledData::Object *compiledObject = findCompiledObject();
                if (!compiledObject)
                    return -1;

                const QQmlPropertyData *aliasProperty = cache->property(aliasOffset() + id);
                if (c == QMetaObject::ReadProperty && aliasProperty && aliasProperty->isQObject())
                    *reinterpret_cast<void **>(a[0]) = nullptr;

                if (m_ctxt.isNull())
                    return -1;

                QObject *target = m_ctxt->idValue(
                        aliasProperty ? aliasProperty->aliasTargetObjectId() : -1);
                if (!target)
                    return -1;

                connectAlias(compiledObject, id);

                const int targetPropertyIndex = aliasProperty ? aliasProperty->aliasTarget() : -1;

                if (targetPropertyIndex == -1) {
                    *reinterpret_cast<QObject **>(a[0]) = target;
                    return -1;
                }

                QQmlData *targetDData = QQmlData::get(target, /*create*/false);
                if (!targetDData)
                    return -1;

                QQmlPropertyIndex encodedIndex
                        = QQmlPropertyIndex::fromEncoded(targetPropertyIndex);
                int coreIndex = encodedIndex.coreIndex();
                const int valueTypePropertyIndex = encodedIndex.valueTypeIndex();

                const auto removePendingBinding
                        = [c, a](QObject *target, int coreIndex, QQmlPropertyIndex encodedIndex) {
                    // Remove binding (if any) on write
                    if (c == QMetaObject::WriteProperty) {
                        int flags = *reinterpret_cast<int*>(a[3]);
                        if (flags & QQmlPropertyData::RemoveBindingOnAliasWrite) {
                            QQmlData *targetData = QQmlData::get(target);
                            if (targetData && targetData->hasBindingBit(coreIndex))
                                QQmlPropertyPrivate::removeBinding(target, encodedIndex);
                        }
                    }
                };

                if (valueTypePropertyIndex != -1) {
                    if (!targetDData->propertyCache)
                        return -1;
                    const QQmlPropertyData *pd = targetDData->propertyCache->property(coreIndex);
                    // Value type property or deep alias
                    QQmlGadgetPtrWrapper *valueType = QQmlGadgetPtrWrapper::instance(
                                m_ctxt->engine(), pd->propType());
                    if (valueType) {

                        // For value type aliases, the core property provides the bindable.
                        if (c == QMetaObject::BindableProperty)
                            return QMetaObject::metacall(target, c, coreIndex, a);

                        removePendingBinding(target, coreIndex, encodedIndex);
                        valueType->read(target, coreIndex);
                        int rv = QMetaObject::metacall(valueType, c, valueTypePropertyIndex, a);

                        if (c == QMetaObject::WriteProperty)
                            valueType->write(target, coreIndex, QQmlPropertyData::HasInternalIndex,
                                             valueTypePropertyIndex);

                        return rv;
                    } else {
                        // deep alias
                        void *argv[1] = { &target };
                        QMetaObject::metacall(target, QMetaObject::ReadProperty, coreIndex, argv);
                        removePendingBinding(
                                target, valueTypePropertyIndex,
                                QQmlPropertyIndex(valueTypePropertyIndex));
                        return QMetaObject::metacall(target, c, valueTypePropertyIndex, a);
                    }

                } else {
                    removePendingBinding(target, coreIndex, encodedIndex);
                    return QMetaObject::metacall(target, c, coreIndex, a);
                }

            }
            return -1;

        }

    } else if(c == QMetaObject::InvokeMetaMethod) {

        if (id >= signalOffset()) {

            id -= signalOffset();
            if (id < signalCount()) {
                activate(object.data(), id, a);
                return -1;
            }

            id -= signalCount();
            if (id < methodCount()) {
                QQmlEngine *engine = m_ctxt->engine();
                if (!engine)
                    return -1; // We can't run the method

                QQmlEnginePrivate *ep = QQmlEnginePrivate::get(engine);
                QV4::ExecutionEngine *v4 = engine->handle();
                ep->referenceScarceResources(); // "hold" scarce resources in memory during evaluation.
                QV4::Scope scope(v4);


                QV4::Scoped<QV4::JavaScriptFunctionObject> function(scope, method(id));
                if (!function) {
                    // The function was not compiled.  There are some exceptional cases which the
                    // expression rewriter does not rewrite properly (e.g., \r-terminated lines
                    // are not rewritten correctly but this bug is deemed out-of-scope to fix for
                    // performance reasons; see QTBUG-24064) and thus compilation will have failed.
                    QQmlError e;
                    e.setDescription(
                                QStringLiteral(
                                    "Exception occurred during compilation of function: ")
                                + QString::fromUtf8(metaObject->method(_id).methodSignature()));
                    ep->warning(e);
                    return -1; // The dynamic method with that id is not available.
                }

                auto methodData = cache->method(_id);
                auto arguments = methodData->hasArguments() ? methodData->arguments() : nullptr;

                if (arguments && arguments->names) {
                    const quint32 parameterCount = arguments->names->size();
                    Q_ASSERT(parameterCount == function->formalParameterCount());
                    function->call(object.data(), a, arguments->types, parameterCount);
                } else {
                    Q_ASSERT(function->formalParameterCount() == 0);
                    const QMetaType returnType = methodData->propType();
                    function->call(object.data(), a, &returnType, 0);
                }

                if (scope.hasException()) {
                    QQmlError error = scope.engine->catchExceptionAsQmlError();
                    if (error.isValid())
                        ep->warning(error);
                }

                ep->dereferenceScarceResources(); // "release" scarce resources if top-level expression evaluation is complete.
                return -1;
            }
            return -1;
        }
    }

    if (parent.isT1())
        return parent.asT1()->metaCall(object.data(), c, _id, a);
    else
        return object->qt_metacall(c, _id, a);
}

bool QQmlVMEMetaObject::getListProperty(int id, QQmlListProperty<QObject> *target)
{
    // when accessing the list, we need to find the correct MetaObject,
    // namely this. However, obejct->metaObject might point to any
    // MetaObject down the inheritance hierarchy, so we need to store how
    // far we have to go down
    // To do this, we encode the hierarchy depth together with the id of the
    // property in a single quintptr, with the first half storing the depth
    // and the second half storing the property id

    auto mo = static_cast<QQmlVMEMetaObject *>(
            QObjectPrivate::get(object.data())->metaObject);
    quintptr inheritanceDepth = 0u;
    while (mo && mo != this) {
        mo = mo->parentVMEMetaObject();
        ++inheritanceDepth;
    }
    constexpr quintptr idBits = sizeof(quintptr) * CHAR_BIT / 2u;
    if (Q_UNLIKELY(inheritanceDepth >= (quintptr(1) << idBits))) {
        qmlWarning(object.data()) << "Too many objects in inheritance hierarchy "
                                     "for list property";
        return false;
    }
    if (Q_UNLIKELY(quintptr(id) >= (quintptr(1) << idBits))) {
        qmlWarning(object.data()) << "Too many properties in object "
                                      "for list property";
        return false;
    }
    quintptr encodedIndex = (inheritanceDepth << idBits) + id;

    initPropertyAsList(id);
    *target = QQmlListProperty<QObject>(
                    object.data(), reinterpret_cast<void *>(quintptr(encodedIndex)),
                    list_append, list_count, list_at,
                    list_clear, list_replace, list_removeLast);
    return true;
}

QV4::ReturnedValue QQmlVMEMetaObject::method(int localMethodIndex) const
{
    if (m_ctxt.isNull() || !m_ctxt->isValid())
        return QV4::Encode::undefined();

    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return QV4::Encode::undefined();

    return (md->data() + localMethodIndex + propCount())->asReturnedValue();
}

QV4::ReturnedValue QQmlVMEMetaObject::readVarProperty(int id) const
{
    Q_ASSERT(!findCompiledObject() || findCompiledObject()->propertyTable()[id].commonType() == QV4::CompiledData::CommonType::Var);

    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md)
        return (md->data() + id)->asReturnedValue();
    return QV4::Value::undefinedValue().asReturnedValue();
}

QVariant QQmlVMEMetaObject::readPropertyAsVariant(int id) const
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (md) {
        const QV4::QObjectWrapper *wrapper = (md->data() + id)->as<QV4::QObjectWrapper>();
        if (wrapper)
            return QVariant::fromValue(wrapper->object());
        const QV4::VariantObject *v = (md->data() + id)->as<QV4::VariantObject>();
        if (v)
            return v->d()->data();
        return QV4::ExecutionEngine::toVariant(*(md->data() + id), QMetaType {});
    }
    return QVariant();
}

void QQmlVMEMetaObject::writeVarProperty(int id, const QV4::Value &value)
{
    Q_ASSERT(!findCompiledObject() || findCompiledObject()->propertyTable()[id].commonType() == QV4::CompiledData::CommonType::Var);

    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return;

    const QV4::Value &oldValue = (*md)[id];
    if (QV4::RuntimeHelpers::strictEqual(oldValue, value))
        return;

    // Importantly, if the current value is a scarce resource, we need to ensure that it
    // gets automatically released by the engine if no other references to it exist.
    const QV4::VariantObject *oldVariant = oldValue.as<QV4::VariantObject>();
    if (oldVariant)
        oldVariant->removeVmePropertyReference();

    QObject *valueObject = nullptr;
    QQmlVMEVariantQObjectPtr *guard = getQObjectGuardForProperty(id);

    // And, if the new value is a scarce resource, we need to ensure that it does not get
    // automatically released by the engine until no other references to it exist.
    if (QV4::VariantObject *v = const_cast<QV4::VariantObject*>(value.as<QV4::VariantObject>())) {
        v->addVmePropertyReference();
        md->set(m_engine, id, value);
    } else if (QV4::QObjectWrapper *wrapper = const_cast<QV4::QObjectWrapper*>(value.as<QV4::QObjectWrapper>())) {
        // We need to track this QObject to signal its deletion
        valueObject = wrapper->object();

        // Do we already have a QObject guard for this property?
        if (valueObject && !guard) {
            guard = new QQmlVMEVariantQObjectPtr();
            m_varObjectGuards.append(guard);
        }
        md->set(m_engine, id, value);
    } else if (const QV4::Sequence *sequence = value.as<QV4::Sequence>()) {
        md->set(m_engine, id, QV4::ReferenceObject::detached(sequence->d()));
    } else if (const QV4::QQmlValueTypeWrapper *wrapper = value.as<QV4::QQmlValueTypeWrapper>()) {
        md->set(m_engine, id, QV4::ReferenceObject::detached(wrapper->d()));
    } else if (const QV4::DateObject *date = value.as<QV4::DateObject>()) {
        md->set(m_engine, id, QV4::ReferenceObject::detached(date->d()));
    } else if (const QV4::VariantAssociationObject *association = value.as<QV4::VariantAssociationObject>()) {
        md->set(m_engine, id, QV4::ReferenceObject::detached(association->d()));
    } else {
        // TODO: We should have a virtualDetach to reduce the
        // boilerplate and avoid having to add new cases when a new
        // reference object is added.
        Q_ASSERT(!value.as<QV4::ReferenceObject>());
        md->set(m_engine, id, value);
    }

    if (guard)
        guard->setGuardedValue(valueObject, this, id);

    // Emit change signal as appropriate.
    activate(object.data(), id, nullptr);
}

void QQmlVMEMetaObject::writeKnownVarProperty(int id, const QVariant &value)
{
    // This can only be called from QQmlVMEMetaObject::metaCall() if we've already determined
    // that the property type is "var". No need to double-check it here.
    Q_ASSERT(findCompiledObject() && findCompiledObject()->propertyTable()[id].commonType() == QV4::CompiledData::CommonType::Var);

    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return;

    // Importantly, if the current value is a scarce resource, we need to ensure that it
    // gets automatically released by the engine if no other references to it exist.
    const QV4::VariantObject *oldv = (md->data() + id)->as<QV4::VariantObject>();
    if (oldv)
        oldv->removeVmePropertyReference();

    // And, if the new value is a scarce resource, we need to ensure that it does not get
    // automatically released by the m_engine until no other references to it exist.
    QV4::Scope scope(m_engine);
    QV4::ScopedValue newv(scope, m_engine->fromVariant(value));
    QV4::Scoped<QV4::VariantObject> v(scope, newv);
    if (!!v)
        v->addVmePropertyReference();

    // Write the value and emit change signal as appropriate.
    QVariant currentValue = readPropertyAsVariant(id);
    md->set(m_engine, id, newv);
    if ((currentValue.userType() != value.userType() || currentValue != value))
        activate(object.data(), id, nullptr);
}

QV4::ReturnedValue QQmlVMEMetaObject::vmeMethod(int index) const
{
    if (index < signalOffset()) {
        Q_ASSERT(parentVMEMetaObject());
        return parentVMEMetaObject()->vmeMethod(index);
    }

    Q_ASSERT(index >= methodOffset());
    return method(index - methodOffset());
}

// Used by debugger
void QQmlVMEMetaObject::setVmeMethod(int index, const QV4::Value &function)
{
    if (index < signalOffset()) {
        Q_ASSERT(parentVMEMetaObject());
        return parentVMEMetaObject()->setVmeMethod(index, function);
    }

    Q_ASSERT(index >= methodOffset());

    const int localMethodIndex = index - methodOffset();
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return;
    md->set(m_engine, localMethodIndex + propCount(), function);
}

QV4::ReturnedValue QQmlVMEMetaObject::vmeProperty(int index) const
{
    if (index < propOffset()) {
        Q_ASSERT(parentVMEMetaObject());
        return parentVMEMetaObject()->vmeProperty(index);
    }
    return readVarProperty(index - propOffset());
}

void QQmlVMEMetaObject::setVMEProperty(int index, const QV4::Value &v)
{
    if (index < propOffset()) {
        Q_ASSERT(parentVMEMetaObject());
        parentVMEMetaObject()->setVMEProperty(index, v);
        return;
    }
    return writeVarProperty(index - propOffset(), v);
}

/*!
    \internal

    Describes how the property block of one VME level changes. A property add/remove/reorder
    changes the level's own property block and, on a count change, shifts everything the *derived*
    levels above it own (plus this level's own aliases and signals) by delta. mapCore/mapSignal
    express that mapping across the whole instance: below this level's own range -> unchanged;
    inside the property block -> the permutation (or -1 if removed); at or beyond it -> shifted by
    delta.
*/
struct PropertyRemap
{
    const QList<int> &oldToNew;
    int coreBase;
    int ownSignalBase;
    int delta;

    int oldPropertyCount() const { return oldToNew.size(); }

    int mapCore(int coreIndex) const
    {
        const int local = coreIndex - coreBase;
        if (local < 0)
            return coreIndex;
        if (local < oldPropertyCount())
            return oldToNew[local] < 0 ? -1 : coreBase + oldToNew[local];
        return coreIndex + delta;
    }

    int mapSignal(int signalIndex) const
    {
        const int k = signalIndex - ownSignalBase;
        if (k < 0)
            return signalIndex;
        if (k < oldPropertyCount())
            return oldToNew[k] < 0 ? -1 : ownSignalBase + oldToNew[k];
        return signalIndex + delta;
    }
};

/*!
    \internal

    Property-change notify endpoints (bindings that captured us, onXChanged handlers, alias
    endpoints, explicit-signal handlers) are keyed by signal index. Remap every own signal of the
    instance from this level up.
*/
static void remapNotifyEndpoints(QQmlData *ddata, QObject *object, QV4::ExecutionEngine *v4,
                                 const PropertyRemap &remap, int totalSignals)
{
    // Gather first, because reconnecting rewrites the notify lists.
    struct EndpointMove
    {
        QQmlNotifierEndpoint *endpoint;
        int newSignalIndex; // -1: the signal is gone, disconnect the endpoint.
    };
    QVarLengthArray<EndpointMove, 8> moves;
    for (int oldSignal = remap.ownSignalBase; oldSignal < totalSignals; ++oldSignal) {
        const int newSignal = remap.mapSignal(oldSignal);
        if (newSignal == oldSignal)
            continue;
        for (QQmlNotifierEndpoint *ep = ddata->notify(oldSignal); ep; ep = ep->nextEndpoint())
            moves.append({ ep, newSignal });
    }

    if (moves.isEmpty())
        return;

    QQmlEngine *engine = v4->qmlEngine();
    for (const EndpointMove &move : moves) {
        if (move.newSignalIndex < 0)
            move.endpoint->disconnect();
        else
            QQmlData::connectEndpoint(move.endpoint, object, move.newSignalIndex, engine);
    }
}

/*!
    \internal

    Bindings store the coreIndex of the property (or alias) they write. Re-target those whose
    destination moved. A binding on a *removed* property does not occur in a trivial diff (its
    BindingRemoved hunk forces a rebuild), so mapCore never returns -1 for a live binding here.
*/
static void remapBindingTargets(QQmlData *ddata, QObject *object, const PropertyRemap &remap)
{
    for (QQmlAbstractBinding *binding = ddata->bindings; binding;
         binding = binding->nextBinding()) {
        if (binding->targetObject() != object)
            continue;
        const QQmlPropertyIndex targetIndex = binding->targetPropertyIndex();
        const int newCore = remap.mapCore(targetIndex.coreIndex());
        if (newCore < 0 || newCore == targetIndex.coreIndex())
            continue;
        binding->remapTargetPropertyIndex(QQmlPropertyIndex(newCore, targetIndex.valueTypeIndex()));
    }
}

/*!
    \internal

    Binding bits (and their pending counterparts) are keyed by coreIndex. Snapshot the whole own
    range, clear it, then set each survivor's bits at its new position.
*/
static void remapBindingBits(QQmlData *ddata, QObject *object, const PropertyRemap &remap,
                             int totalProperties)
{
    const int coreBase = remap.coreBase;
    const int managed = totalProperties - coreBase;
    QVarLengthArray<quint8, 16> bits(managed);
    for (int i = 0; i < managed; ++i) {
        bits[i] = (ddata->hasBindingBit(coreBase + i) ? 0x1 : 0)
                | (ddata->hasPendingBindingBit(coreBase + i) ? 0x2 : 0);
    }
    for (int i = 0; i < managed; ++i) {
        ddata->clearBindingBit(coreBase + i);
        ddata->clearPendingBindingBit(coreBase + i);
    }
    for (int i = 0; i < managed; ++i) {
        const int newCore = remap.mapCore(coreBase + i);
        if (newCore < 0)
            continue;
        if (bits[i] & 0x1)
            ddata->setBindingBit(object, newCore);
        if (bits[i] & 0x2)
            ddata->setPendingBindingBit(object, newCore);
    }
}

/*!
    \internal

    Stored values. Layout is [properties | methods]; a count change slides the method block by
    delta. Gather both, grow the storage if the new layout no longer fits, then scatter: survivor
    property values to their new slots (added slots stay undefined), method function objects by
    delta (refreshVmeMethods re-derives them afterwards regardless).
*/
void QQmlVMEMetaObject::remapStoredValues(int newPropertyCount, const QList<int> &oldToNew)
{
    QV4::MemberData *md = propertyAndMethodStorageAsMemberData();
    if (!md)
        return;

    const int oldPropCount = oldToNew.size();
    const int nFunctions = methodCount();

    QVarLengthArray<QV4::Value, 8> propValues(oldPropCount);
    QVarLengthArray<QV4::Value, 8> methodValues(nFunctions);
    const QV4::Value *data = md->data();
    for (int i = 0; i < oldPropCount; ++i)
        propValues[i] = data[i];
    for (int j = 0; j < nFunctions; ++j)
        methodValues[j] = data[oldPropCount + j];

    const int newTotal = newPropertyCount + nFunctions;
    if (uint(newTotal) > md->size()) {
        QV4::Heap::MemberData *grown = QV4::MemberData::allocate(m_engine, newTotal);
        QV4::WriteBarrier::markCustom(m_engine, [grown](QV4::MarkStack *ms) { grown->mark(ms); });
        m_propertyAndMethodStorage.set(m_engine, grown);
        md = propertyAndMethodStorageAsMemberData();
    }

    for (uint i = 0, end = md->size(); i < end; ++i)
        md->set(m_engine, i, QV4::Value::undefinedValue());
    for (int i = 0; i < oldPropCount; ++i) {
        if (oldToNew[i] >= 0)
            md->set(m_engine, oldToNew[i], propValues[i]);
    }
    for (int j = 0; j < nFunctions; ++j)
        md->set(m_engine, newPropertyCount + j, methodValues[j]);
}

/*!
    \internal

    QObject guards for var/QObject properties track their storage slot. Drop guards whose property
    was removed; otherwise follow the property to its new slot.
*/
void QQmlVMEMetaObject::remapObjectGuards(const QList<int> &oldToNew)
{
    const int oldPropCount = oldToNew.size();
    for (auto it = m_varObjectGuards.begin(); it != m_varObjectGuards.end();) {
        QQmlVMEVariantQObjectPtr *guard = *it;
        if (guard->m_index >= 0 && guard->m_index < oldPropCount) {
            const int mapped = oldToNew[guard->m_index];
            if (mapped < 0) {
                delete guard;
                it = m_varObjectGuards.erase(it);
                continue;
            }
            guard->m_index = mapped;
        }
        ++it;
    }
}

/*!
 * \internal
 *
 * Relocate this object's per-instance property state to a new property layout.
 * \a oldToNew has one entry per *current* local property: oldToNew[i] is that
 * property's new local index, or -1 if it was removed. \a newPropertyCount is
 * the property count afterwards, so a growing count adds slots (added
 * properties occupy the new indices not named by oldToNew) and a shrinking
 * count drops them. Relocates the stored values, QObject guards, interceptors,
 * property-change notify endpoints, bindings and binding bits — and shifts the
 * aliases and explicit signals declared after the property block by the net
 * count change - so a live instance keeps working after the QML preview
 * re-points it at the reshaped cache.
 */
void QQmlVMEMetaObject::remapProperties(int newPropertyCount, const QList<int> &oldToNew)
{
    const int oldPropCount = oldToNew.size();
    Q_ASSERT(oldPropCount == propCount());
    const int delta = newPropertyCount - oldPropCount;

    // A same-count identity permutation is a no-op.
    if (delta == 0) {
        bool moved = false;
        for (int i = 0; i < oldPropCount; ++i) {
            if (oldToNew[i] != i) {
                moved = true;
                break;
            }
        }
        if (!moved)
            return;
    }

    QQmlData *ddata = QQmlData::get(object.data());
    Q_ASSERT(ddata);

    const PropertyRemap remap{ oldToNew, propOffset(), cache->signalOffset(), delta };

    // Use absolute property and signal counts from the main property cache, so the index-keyed
    // passes reach the members of any derived levels above this one, not just this level's own.
    const QQmlPropertyCache::ConstPtr mainCache =
            ddata->propertyCache ? ddata->propertyCache : cache;

    // The stored values and QObject guards are this level's own and stay level-local; the rest is
    // keyed by absolute coreIndex/signal index.
    remapStoredValues(newPropertyCount, oldToNew);
    remapObjectGuards(oldToNew);
    remapInterceptorPropertyIndices(remap.coreBase, oldToNew, delta);
    remapNotifyEndpoints(ddata, object.data(), m_engine, remap, mainCache->signalCount());
    remapBindingTargets(ddata, object.data(), remap);
    remapBindingBits(ddata, object.data(), remap, mainCache->propertyCount());
}

void QQmlVMEMetaObject::ensureQObjectWrapper()
{
    Q_ASSERT(cache);
    QV4::QObjectWrapper::ensureWrapper(m_engine, object.data());
}

void QQmlVMEMetaObject::mark(QV4::MarkStack *markStack)
{
    if (m_engine != markStack->engine())
        return;

    m_propertyAndMethodStorage.markOnce(markStack);

    if (QQmlVMEMetaObject *parent = parentVMEMetaObject())
        parent->mark(markStack);
}

bool QQmlVMEMetaObject::aliasTarget(int index, QObject **target, int *coreIndex, int *valueTypeIndex) const
{
    *target = nullptr;
    *coreIndex = -1;
    *valueTypeIndex = -1;

    if (m_ctxt.isNull())
        return false;

    const QV4::CompiledData::Object *compiledObject = findCompiledObject();
    if (!compiledObject)
        return false;

    const int aliasId = index - propOffset() - compiledObject->nProperties;
    Q_ASSERT(index >= propOffset() + int(compiledObject->nProperties));

    const QQmlPropertyData *aliasProperty = cache->property(aliasOffset() + aliasId);
    *target = m_ctxt->idValue(aliasProperty ? aliasProperty->aliasTargetObjectId() : -1);
    if (!*target)
        return false;

    const int targetPropertyIndex = aliasProperty ? aliasProperty->aliasTarget() : -1;

    if (targetPropertyIndex != -1) {
        QQmlPropertyIndex encodedIndex = QQmlPropertyIndex::fromEncoded(targetPropertyIndex);
        *coreIndex = encodedIndex.coreIndex();
        *valueTypeIndex = encodedIndex.valueTypeIndex();
    }
    return true;
}

void QQmlVMEMetaObject::connectAlias(const QV4::CompiledData::Object *compiledObject, int aliasId)
{
    Q_ASSERT(compiledObject);
    if (!m_aliasEndpoints)
        m_aliasEndpoints = new QQmlVMEMetaObjectEndpoint[compiledObject->nAliases];

    QQmlVMEMetaObjectEndpoint *endpoint = m_aliasEndpoints + aliasId;
    if (endpoint->metaObject.data()) {
        // already connected
        Q_ASSERT(endpoint->metaObject.data() == this);
        return;
    }

    const QQmlPropertyData *aliasProperty = cache->property(aliasOffset() + aliasId);
    endpoint->metaObject = this;
    m_ctxt->idValueBindings(
            aliasProperty ? aliasProperty->aliasTargetObjectId() : -1)->connect(endpoint);
    endpoint->tryConnect();
}

void QQmlVMEMetaObject::connectAlias(QObject *o, int coreIndex, bool indexInSignalRange)
{
    const auto offset = [indexInSignalRange](QQmlVMEMetaObject *vme) {
        return indexInSignalRange ? vme->cache->signalOffset() : vme->cache->methodOffset();
    };

    QQmlVMEMetaObject *vme = QQmlVMEMetaObject::get(o);
    while (vme && offset(vme) > coreIndex)
        vme = vme->parentVMEMetaObject();

    Q_ASSERT(vme);
    if (const QV4::CompiledData::Object *compiledObject = vme->findCompiledObject()) {
        const int aliasId = coreIndex - offset(vme) - compiledObject->nProperties;
        if (aliasId >= 0 && aliasId < int(compiledObject->nAliases))
            vme->connectAlias(compiledObject, aliasId);
    }
}

/*! \internal
    \a index is in the local signal index.
*/
void QQmlVMEMetaObject::activate(QObject *object, int index, void **args)
{
    QMetaObject::activate(object, cache->signalOffset(), index, args);
}

bool QQmlVMEMetaObject::aliasTarget(QObject *o, int coreIndex, QObject **aObject, int *aCoreIndex,
                                    int *aValueTypeIndex)
{
    QQmlVMEMetaObject *vme = QQmlVMEMetaObject::get(o);
    while (vme && vme->cache->propertyOffset() > coreIndex)
        vme = vme->parentVMEMetaObject();

    return vme && vme->aliasTarget(coreIndex, aObject, aCoreIndex, aValueTypeIndex);
}

QQmlVMEVariantQObjectPtr *QQmlVMEMetaObject::getQObjectGuardForProperty(int index) const
{
    QList<QQmlVMEVariantQObjectPtr *>::ConstIterator it = m_varObjectGuards.constBegin(), end = m_varObjectGuards.constEnd();
    for ( ; it != end; ++it) {
        if ((*it)->m_index == index) {
            return *it;
        }
    }

    return nullptr;
}

QT_END_NAMESPACE
