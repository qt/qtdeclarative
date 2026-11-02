// Copyright (C) 2016 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant

#include "qv4qmlcontext_p.h"

#include <private/qjsvalue_p.h>
#include <private/qqmlcontext_p.h>
#include <private/qqmlengine_p.h>
#include <private/qqmlglobal_p.h>
#include <private/qqmljavascriptexpression_p.h>
#include <private/qqmllistwrapper_p.h>
#include <private/qqmltypewrapper_p.h>
#include <private/qv4compileddata_p.h>
#include <private/qv4engine_p.h>
#include <private/qv4function_p.h>
#include <private/qv4identifiertable_p.h>
#include <private/qv4lookup_p.h>
#include <private/qv4mm_p.h>
#include <private/qv4module_p.h>
#include <private/qv4objectproto_p.h>
#include <private/qv4qobjectwrapper_p.h>
#include <private/qv4stackframe_p.h>
#include <private/qv4value_p.h>

#include <QtCore/qloggingcategory.h>

QT_BEGIN_NAMESPACE

Q_STATIC_LOGGING_CATEGORY(lcQmlContext, "qt.qml.context");

using namespace QV4;

DEFINE_OBJECT_VTABLE(QQmlContextWrapper);
DEFINE_MANAGED_VTABLE(QmlContext);

void Heap::QQmlContextWrapper::init(QQmlRefPointer<QQmlContextData> context, QObject *scopeObject)
{
    Object::init();
    this->context = context.take();
    this->scopeObject.init(scopeObject);
    scopePropertyCache = nullptr;
    if (scopeObject && !QQmlData::wasDeleted(scopeObject))
        scopePropertyCache = QQmlData::ensurePropertyCache(scopeObject).take();
}

void Heap::QQmlContextWrapper::destroy()
{
    context->release();
    context = nullptr;
    scopeObject.destroy();
    if (scopePropertyCache)
        scopePropertyCache->release();
    Object::destroy();
}

static bool matchesPropertyCache(const QObject *object, const QQmlPropertyCache *propertyCache)
{
    if (!object)
        return !propertyCache;
    const QQmlData *ddata = QQmlData::get(object);
    return propertyCache && ddata && ddata->propertyCache == propertyCache;
}

/*!
    \internal
    Returns whether lookups that skip the immediate \a context can be cached for \a function.

    The immediate context's ids and bound component contexts come before the scope object, the
    context object, and the parent contexts. They are given by the component the context belongs
    to. Matching types of scope object and context object don't imply the same component: The
    root object of an explicit Component that declares nothing has the property cache of its
    base type, and so do all other such component roots.

    A context created by the user can gain properties at any time. Only an internal context has
    a fixed set of names. It is created for a component in a compilation unit, or for a
    JavaScript file. Contexts for JavaScript files have no compilation unit, no ids, and a
    component object index of -1. Since code doesn't run in contexts of other compilation units
    unless a QQmlExpression is asked to, we don't cache lookups in such contexts. Then the
    component object index identifies the component.
*/
static bool canCacheBeyondImmediateContext(const QQmlContextData *context, const Function *function)
{
    if (!context->isInternal())
        return false;

    if (const auto *unit = context->typeCompilationUnit().data();
        unit && unit != function->executableCompilationUnit()) {
        return false;
    }

    const int componentObjectIndex = context->componentObjectIndex();
    return componentObjectIndex >= std::numeric_limits<qint16>::min()
            && componentObjectIndex <= std::numeric_limits<qint16>::max();
}

/*!
    \internal
    Returns whether \a context belongs to the same component as the one \a lookup was populated
    in. See canCacheBeyondImmediateContext().
*/
static bool isSameComponentContext(const Lookup *lookup, const QQmlContextData *context,
                                   const ExecutionEngine *engine)
{
    return canCacheBeyondImmediateContext(context, engine->currentStackFrame->v4Function)
            && context->componentObjectIndex() == lookup->qmlContextComponentObjectIndex;
}

// Finds the objects in front of the lookup's result in the innermost context. They can only be
// remembered if they have a property cache.
static bool objectsInFrontCanBeRemembered(
        ExecutionEngine *engine, const QObject **scopeObject, const QObject **contextObject)
{
    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    Q_ASSERT(qmlContext && qmlContext->qmlContext());

    *scopeObject = qmlContext->qmlScope();
    *contextObject = qmlContext->qmlContext()->contextObject();

    const auto canRemember = [](const QObject *object) {
        if (!object)
            return true;
        const QQmlData *ddata = QQmlData::get(object);
        return ddata && ddata->propertyCache;
    };
    return canRemember(*scopeObject) && canRemember(*contextObject);
}

static const QQmlPropertyCache *rememberType(const QObject *object)
{
    if (!object)
        return nullptr;
    return QQmlPropertyCache::ConstPtr(QQmlData::get(object)->propertyCache).take();
}

static void setupParentContextHierarchyLookup(Lookup *lookup, ExecutionEngine *engine)
{
    const QObject *scopeObject;
    const QObject *contextObject;
    if (!objectsInFrontCanBeRemembered(engine, &scopeObject, &contextObject))
        return;

    lookup->releasePropertyCache();
    lookup->qmlParentContextLookup.scopeObjectPropertyCache = rememberType(scopeObject);
    lookup->qmlParentContextLookup.contextObjectPropertyCache = rememberType(contextObject);
    lookup->call = Lookup::Call::ContextGetterInParentContextHierarchy;
}

template<typename Data>
void assignScopeObjectPropertyCache(Data &data, const QQmlData *ddata)
{
    Q_ASSERT(ddata);
    Q_ASSERT(ddata->propertyCache);
    data.scopeObjectPropertyCache =
            Lookup::tagPropertyCache(QQmlPropertyCache::ConstPtr(ddata->propertyCache).take());
}

static void setupContextObjectLookup(
        Lookup *lookup, ExecutionEngine *engine, const QQmlData *contextObjectDdata,
        const QQmlPropertyData *propertyData, const Value &value, const QObject *scopeObject)
{
    if (!scopeObject)
        return;

    const QQmlData *scopeObjectDdata = QQmlData::get(scopeObject);
    if (!scopeObjectDdata || !scopeObjectDdata->propertyCache)
        return;

    lookup->releasePropertyCache();

    if (const QObjectMethod *method = value.as<QObjectMethod>()) {
        auto &data = lookup->qmlContextObjectMethodLookup;
        setupQObjectMethodLookupData(
                data, engine, contextObjectDdata->propertyCache, propertyData, method->d());
        assignScopeObjectPropertyCache(data, scopeObjectDdata);
        lookup->call = Lookup::Call::ContextGetterContextObjectMethod;
    } else {
        auto &data = lookup->qmlContextObjectPropertyLookup;
        setupQObjectLookupData(data, contextObjectDdata, propertyData);
        assignScopeObjectPropertyCache(data, scopeObjectDdata);
        lookup->call = Lookup::Call::ContextGetterContextObjectProperty;
    }
}

static OptionalReturnedValue searchContextProperties(
        QV4::ExecutionEngine *v4, const QQmlRefPointer<QQmlContextData> &context, String *name,
        bool *hasProperty, Value *base, QV4::Lookup *lookup, QV4::Lookup *originalLookup,
        QQmlEnginePrivate *ep)
{
    const int propertyIdx = context->propertyIndex(name->d());

    if (propertyIdx == -1)
        return OptionalReturnedValue();

    if (propertyIdx < context->numIdValues()) {
        if (hasProperty)
            *hasProperty = true;

        // The same code can run in different immediate contexts, for example a script string in
        // a context created by the user. Only cache the index if the context has the id table
        // of the component the code belongs to. Compilation unit and component object index
        // together identify the id table.
        if (lookup && context->typeCompilationUnit().data()
                    == v4->currentStackFrame->v4Function->executableCompilationUnit()) {
            lookup->qmlContextIdObjectLookup.objectId = propertyIdx;
            lookup->qmlContextIdObjectLookup.componentObjectIndex
                    = context->componentObjectIndex();
            lookup->call = Lookup::Call::ContextGetterIdObject;
            return OptionalReturnedValue(lookup->contextGetter(v4, base));
        } else if (originalLookup && !lookup) {
            setupParentContextHierarchyLookup(originalLookup, v4);
        }

        if (ep->propertyCapture)
            ep->propertyCapture->captureProperty(context->idValueBindings(propertyIdx));
        return OptionalReturnedValue(QV4::QObjectWrapper::wrap(v4, context->idValue(propertyIdx)));
    }

    QQmlContextPrivate *cp = context->asQQmlContextPrivate();

    if (ep->propertyCapture)
        ep->propertyCapture->captureProperty(context->asQQmlContext(), -1, propertyIdx + cp->notifyIndex());

    const QVariant &value = cp->propertyValue(propertyIdx);
    if (hasProperty)
        *hasProperty = true;
    if (value.userType() == qMetaTypeId<QList<QObject*> >()) {
        QQmlListProperty<QObject> prop(context->asQQmlContext(), (void*) qintptr(propertyIdx),
                                       QQmlContextPrivate::context_count,
                                       QQmlContextPrivate::context_at);
        return OptionalReturnedValue(QmlListWrapper::create(v4, prop, QMetaType::fromType<QQmlListProperty<QObject> >()));
    }
    return OptionalReturnedValue(v4->fromVariant(cp->propertyValue(propertyIdx)));
}

template<typename Lookup>
bool performLookup(ScopedValue *result, bool *hasProperty, const Lookup &lookup) {
    bool hasProp = false;
    *result = lookup(&hasProp);
    if (hasProp) {
        if (hasProperty)
            *hasProperty = hasProp;
        return true;
    }
    return false;
}

static QV4::QObjectWrapper::Flags getQmlPropertyFlags(const Lookup *l)
{
    return (l && l->forCall)
            ? QV4::QObjectWrapper::CheckRevision
            : (QV4::QObjectWrapper::CheckRevision | QV4::QObjectWrapper::AttachMethods);
}

/*!
    \internal
    Searches the module the context wrapped by \a resource belongs to, if any. This is what code
    running outside of that context can see besides the plain JavaScript properties.
*/
static OptionalReturnedValue searchModule(
        const QQmlContextWrapper *resource, PropertyKey id, const Value *receiver,
        bool *hasProperty)
{
    if (!resource->d()->module)
        return OptionalReturnedValue();

    QV4::Scope scope(resource->engine());
    Scoped<Module> module(scope, resource->d()->module);
    bool hasProp = false;
    ScopedValue value(scope, module->get(id, receiver, &hasProp));
    if (!hasProp)
        return OptionalReturnedValue();

    if (hasProperty)
        *hasProperty = hasProp;
    return OptionalReturnedValue(value->asReturnedValue());
}

/*!
    \internal
    Prepares \a lookup to return the singleton \a type.
*/
static void setupSingletonLookup(QV4::ExecutionEngine *v4, Lookup *lookup, const QQmlType &type)
{
    bool isValueSingleton = false;
    QQmlEnginePrivate *e = QQmlEnginePrivate::get(v4->qmlEngine());
    if (type.isQObjectSingleton() || type.isCompositeSingleton()) {
        e->singletonInstance<QObject*>(type);
        lookup->qmlContextSingletonLookup.singletonObject.set(
                v4, Value::fromReturnedValue(QQmlTypeWrapper::create(v4, nullptr, type))
                            .heapObject());
    } else {
        QJSValue singleton = e->singletonInstance<QJSValue>(type);

        // QString values should already have been put on the engine heap at
        // this point to manage their memory. We later assume this has already
        // happened.
        Q_ASSERT(!QJSValuePrivate::asQString(&singleton));

        if (QV4::Value *val = QJSValuePrivate::takeManagedValue(&singleton)) {
            lookup->qmlContextSingletonLookup.singletonObject.set(v4, val->heapObject());
        } else {
            lookup->qmlContextSingletonLookup.singletonValue
                    = QJSValuePrivate::asReturnedValue(&singleton);
            isValueSingleton = true;
        }
    }
    lookup->call = isValueSingleton
            ? Lookup::Call::ContextGetterValueSingleton
            : Lookup::Call::ContextGetterSingleton;
}

/*!
    \internal
    Searches the attached properties, enums, imported scripts, types and namespaces visible in
    \a context for \a name.
*/
static OptionalReturnedValue searchImports(
        QV4::ExecutionEngine *v4, const QQmlRefPointer<QQmlContextData> &context,
        QObject *scopeObject, String *name, bool *hasProperty, Value *base, Lookup *lookup)
{
    if (!context->imports() || !(name->startsWithUpper() || context->valueTypesAreAddressable()))
        return OptionalReturnedValue();

    const QQmlTypeNameCache::Result r = context->imports()->query<QQmlImport::AllowRecursion>(
            name, v4->typeLoader());
    if (!r.isValid())
        return OptionalReturnedValue();

    if (hasProperty)
        *hasProperty = true;

    QV4::Scope scope(v4);
    ScopedValue result(scope);

    if (r.scriptIndex != -1) {
        if (lookup) {
            lookup->qmlContextScriptLookup.scriptIndex = r.scriptIndex;
            lookup->call = Lookup::Call::ContextGetterScript;
            return OptionalReturnedValue(lookup->contextGetter(v4, base));
        }
        QV4::ScopedObject scripts(scope, context->importedScripts());
        if (scripts)
            return OptionalReturnedValue(scripts->get(r.scriptIndex));
        return OptionalReturnedValue(QV4::Encode::null());
    } else if (r.type.isValid()) {
        if (lookup && r.type.isSingleton()) {
            setupSingletonLookup(v4, lookup, r.type);
            return OptionalReturnedValue(lookup->contextGetter(v4, base));
        }
        result = QQmlTypeWrapper::create(v4, scopeObject, r.type);
    } else if (r.importNamespace) {
        result = QQmlTypeWrapper::create(v4, scopeObject, context->imports(), r.importNamespace);
    }

    if (lookup) {
        lookup->qmlTypeLookup.qmlTypeWrapper.set(v4, result->heapObject());
        lookup->call = Lookup::Call::ContextGetterType;
    }
    return OptionalReturnedValue(result->asReturnedValue());
}

/*!
    \internal
    Searches the contexts enclosing \a outer that belong to the same compilation unit as \a
    context, advancing \a outer to the first context beyond them. Only applies if the components
    of the compilation unit are bound.
*/
static OptionalReturnedValue searchBoundComponentContexts(
        QV4::ExecutionEngine *v4, const QQmlRefPointer<QQmlContextData> &context,
        QQmlRefPointer<QQmlContextData> &outer, String *name, bool *hasProperty, Value *base,
        Lookup *originalLookup, QQmlEnginePrivate *ep)
{
    const auto cu = context->typeCompilationUnit();
    if (!cu || !cu->componentsAreBound())
        return OptionalReturnedValue();

    // If components are bound in this CU, we can search the whole context hierarchy
    // of the file. Bound components' contexts override their local properties.
    // You also can't instantiate bound components outside of their creation
    // context. Therefore this is safe.
    for (; outer && outer->typeCompilationUnit() == cu; outer = outer->parent()) {
        if (auto property = searchContextProperties(
                    v4, outer, name, hasProperty, base, nullptr, originalLookup, ep)) {
            return property;
        }
    }
    return OptionalReturnedValue();
}

/*!
    \internal
    Searches the properties and methods of \a scopeObject for \a name, and prepares \a lookup if
    it can accelerate the next access.
*/
static OptionalReturnedValue searchScopeObject(
        QV4::ExecutionEngine *v4, const QQmlRefPointer<QQmlContextData> &context,
        QObject *scopeObject, String *name, bool *hasProperty, Value *base, Lookup *lookup)
{
    QV4::Scope scope(v4);
    bool hasProp = false;
    const QQmlPropertyData *propertyData = nullptr;

    QV4::ScopedObject wrapper(scope, QV4::QObjectWrapper::wrap(v4, scopeObject));
    QV4::ScopedValue result(scope, QV4::QObjectWrapper::getQmlProperty(
                                    v4, context, wrapper->d(), scopeObject, name,
                                    getQmlPropertyFlags(lookup), &hasProp, &propertyData));
    if (!hasProp)
        return OptionalReturnedValue();

    if (hasProperty)
        *hasProperty = true;
    if (base)
        *base = wrapper;

    if (lookup) {
        QQmlData *ddata = QQmlData::get(scopeObject, false);
        if (ddata && ddata->propertyCache) {
            ScopedValue val(scope, base ? *base : Value::fromReturnedValue(
                                           QV4::QObjectWrapper::wrap(v4, scopeObject)));
            if (QObjectMethod *method = result->as<QObjectMethod>()) {
                QV4::setupQObjectMethodLookup(
                        lookup, ddata->propertyCache, propertyData, val->objectValue(),
                        method->d());
                lookup->call = Lookup::Call::ContextGetterScopeObjectMethod;
            } else {
                QV4::setupQObjectLookup(lookup, ddata, propertyData, val->objectValue());
                lookup->call = Lookup::Call::ContextGetterScopeObjectProperty;
            }
        }
    }

    return OptionalReturnedValue(result->asReturnedValue());
}

/*!
    \internal
    Searches the properties and methods of the context object of \a context for \a name, and
    prepares \a lookup if it can accelerate the next access. \a contextGetterCall is the getter
    to use for properties. It is the scope object getter if scope and context object are the same.
*/
static OptionalReturnedValue searchContextObject(QV4::ExecutionEngine *v4,
                                                 const QQmlRefPointer<QQmlContextData> &context,
                                                 const QQmlContextWrapper *resource, String *name,
                                                 bool *hasProperty, Value *base, Lookup *lookup,
                                                 Lookup *originalLookup,
                                                 Lookup::Call contextGetterCall)
{
    QObject *contextObject = context->contextObject();
    if (!contextObject)
        return OptionalReturnedValue();

    QV4::Scope scope(v4);
    bool hasProp = false;
    const QQmlPropertyData *propertyData = nullptr;
    QV4::ScopedObject wrapper(scope, QV4::QObjectWrapper::wrap(v4, contextObject));
    QV4::ScopedValue result(scope, QV4::QObjectWrapper::getQmlProperty(
                                    v4, context, wrapper->d(), contextObject, name,
                                    getQmlPropertyFlags(lookup), &hasProp, &propertyData));
    if (!hasProp)
        return OptionalReturnedValue();

    if (hasProperty)
        *hasProperty = true;
    if (base)
        *base = wrapper;

    if (lookup) {
        QQmlData *ddata = QQmlData::get(contextObject, false);
        if (ddata && ddata->propertyCache && lookup->call != contextGetterCall) {
            if (contextGetterCall == Lookup::Call::ContextGetterContextObjectProperty) {
                setupContextObjectLookup(lookup, v4, ddata, propertyData, result,
                                         resource->getScopeObject());
            } else {
                ScopedValue val(scope,
                                base ? *base
                                     : Value::fromReturnedValue(
                                               QV4::QObjectWrapper::wrap(v4, contextObject)));
                if (QObjectMethod *method = result->as<QObjectMethod>()) {
                    setupQObjectMethodLookup(lookup, ddata->propertyCache, propertyData,
                                             val->objectValue(), method->d());
                    lookup->call = Lookup::Call::ContextGetterScopeObjectMethod;
                } else {
                    setupQObjectLookup(lookup, ddata, propertyData, val->objectValue());
                    lookup->call = contextGetterCall;
                }
            }
        }
    } else if (originalLookup) {
        setupParentContextHierarchyLookup(originalLookup, v4);
    }

    return OptionalReturnedValue(result->asReturnedValue());
}

/*!
    \internal
    Resolves the global object getter on \a lookup and turns it into a lookup that caches a
    hit in the global object. The global object cannot change, and everything searched before it
    is either stable or not covered by the lookup anyway. Returns false and leaves the generic
    global getter in place if the name is not found. If the name is found but cannot be cached,
    the lookup becomes a generic context getter and the function still returns true.
*/
static bool cacheGlobalLookup(QV4::ExecutionEngine *v4, Lookup *lookup, ScopedValue *result)
{
    const QObject *scopeObjectInFront;
    const QObject *contextObjectInFront;
    const bool canRemember = objectsInFrontCanBeRemembered(
            v4, &scopeObjectInFront, &contextObjectInFront);
    *result = lookup->resolveGlobalGetter(v4);
    if (lookup->call == Lookup::Call::GlobalGetterGeneric)
        return false;
    if (!canRemember) {
        lookup->call = Lookup::Call::ContextGetterGeneric;
        return true;
    }
    const Lookup::Call trampoline = lookup->call;
    lookup->qmlContextGlobalLookup.scopeObjectPropertyCache
            = Lookup::tagPropertyCache(rememberType(scopeObjectInFront));
    lookup->qmlContextGlobalLookup.contextObjectPropertyCache = rememberType(contextObjectInFront);
    lookup->setGlobalGetterTrampoline(trampoline);
    lookup->call = Lookup::Call::ContextGetterInGlobalObject;
    return true;
}

static bool lostScopeCacheResolves(
        const QQmlPropertyCache *cache, QV4::ExecutionEngine *v4, String *name)
{
    // QObjectWrapper provides those for any QObject.
    if (name->equals(v4->id_destroy()) || name->equals(v4->id_toString()))
        return true;

    return cache->property(name->toQString(), nullptr, nullptr) != nullptr;
}

ReturnedValue QQmlContextWrapper::getPropertyAndBase(const QQmlContextWrapper *resource, PropertyKey id, const Value *receiver, bool *hasProperty, Value *base, Lookup *lookup)
{
    if (!id.isString())
        return Object::virtualGet(resource, id, receiver, hasProperty);

    QV4::ExecutionEngine *v4 = resource->engine();

    if (v4->callingQmlContext().data() != resource->d()->context) {
        if (auto property = searchModule(resource, id, receiver, hasProperty))
            return *property;
        return Object::virtualGet(resource, id, receiver, hasProperty);
    }

    QV4::Scope scope(v4);
    ScopedValue result(scope);

    // It's possible we could delay the calculation of the "actual" context (in the case
    // of sub contexts) until it is definitely needed.
    QQmlRefPointer<QQmlContextData> context = resource->getContext();
    QQmlRefPointer<QQmlContextData> expressionContext = context;

    if (!context) {
        if (hasProperty)
            *hasProperty = true;
        return result->asReturnedValue();
    }

    // Search type (attached property/enum/imported scripts) names
    // while (context) {
    //     Search context properties
    //     Search scope object
    //     Search context object
    //     context = context->parent
    // }

    QObject *scopeObject = resource->getScopeObject();

    ScopedString name(scope, id.asStringOrSymbol());

    const auto globalLookup = [v4, &name](bool *hasProp) {
        return v4->globalObject->get(name, hasProp);
    };

    const auto jsLookup = [resource, &id, receiver](bool *hasProp) {
        return Object::virtualGet(resource, id, receiver, hasProp);
    };

    // The scope object would have resolved the name, but it is gone. The search doesn't resume
    // past it. Its type is still known.
    const bool scopeObjectLost = !scopeObject || QQmlData::wasDeleted(scopeObject);
    const QQmlPropertyCache *lostScopeCache = scopeObjectLost ? resource->d()->scopePropertyCache
                                                              : nullptr;

    const bool isJSContext = context->isJSContext();

    // Do the generic JS lookup early in case of a JavaScript context.
    if (isJSContext && performLookup(&result, hasProperty, jsLookup))
        return result->asReturnedValue();

    // If the scope object is a QAbstractDynamicMetaObject, then QMetaObject::indexOfProperty
    // will call createProperty() on the QADMO and implicitly create the property. While that
    // is questionable behavior, there are two use-cases that we support in the light of this:
    //
    //    (1) The implicit creation of properties is necessary because it will also result in
    //        a recorded capture, which will allow a re-evaluation of bindings when the value
    //        is populated later. See QTBUG-35233 and the test-case in tst_qqmlpropertymap.
    //
    //    (1) Looking up "console" in order to place a console.log() call for example must
    //        find the console instead of creating a new property. Therefore we prioritize the
    //        lookup in the global object here.
    //
    // Note: The scope object is only a QADMO for example when somebody registers a QQmlPropertyMap
    // sub-class as QML type and then instantiates it in .qml.
    const QMetaObjectPrivate *metaObjectPrivate = scopeObject
            ? reinterpret_cast<const QMetaObjectPrivate *>(scopeObject->metaObject()->d.data)
            : nullptr;
    const bool scopeObjectIsDynamic = metaObjectPrivate
            && (metaObjectPrivate->flags & DynamicMetaObject);
    if (scopeObjectIsDynamic) {
        if (performLookup(&result, hasProperty, globalLookup))
            return result->asReturnedValue();
    }

    QQmlEnginePrivate *ep = QQmlEnginePrivate::get(v4->qmlEngine());

    if (auto imported = searchImports(v4, context, scopeObject, name, hasProperty, base, lookup))
        return *imported;

    // The types cannot change, so they can be cached. Everything else is not predictable if the
    // scope object is dynamic, so don't try to optimize any lookups. The same goes for a context
    // whose names we can't recognize again. See canCacheBeyondImmediateContext().
    if (lookup) {
        if (scopeObjectIsDynamic
            || !canCacheBeyondImmediateContext(expressionContext.data(),
                                               v4->currentStackFrame->v4Function)) {
            lookup = nullptr;
        } else {
            lookup->qmlContextComponentObjectIndex = expressionContext->componentObjectIndex();
        }
    }

    Lookup * const originalLookup = lookup;

    Lookup::Call contextGetterCall = Lookup::Call::ContextGetterContextObjectProperty;

    // minor optimization so we don't potentially try two property lookups on the same object
    if (scopeObject == context->contextObject()) {
        scopeObject = nullptr;
        contextGetterCall = Lookup::Call::ContextGetterScopeObjectProperty;
    }

    // The global object comes after the immediate context, the scope object, the context object,
    // and the lexically enclosing contexts of a bound component, but before any other context.
    bool globalSearched = false;
    bool immediateContextDone = false;

    QQmlRefPointer<QQmlContextData> outer = context;
    while (context) {
        if (immediateContextDone && outer == context && !globalSearched
            && !ep->preferContextPropertiesOverJavaScriptGlobals) {
            globalSearched = true;
            if (!isJSContext && performLookup(&result, hasProperty, jsLookup))
                return result->asReturnedValue();
            if (originalLookup) {
                // Don't throw if the global object doesn't have the name.
                if (v4->globalObject->hasProperty(id)) {
                    if (hasProperty)
                        *hasProperty = true;
                    if (!cacheGlobalLookup(v4, originalLookup, &result))
                        originalLookup->call = Lookup::Call::ContextGetterGeneric;
                    return result->asReturnedValue();
                }
            } else if (performLookup(&result, hasProperty, globalLookup)) {
                return result->asReturnedValue();
            }
        }

        if (outer == context) {
            if (auto property = searchContextProperties(
                        v4, context, name, hasProperty, base, lookup, originalLookup, ep)) {
                return *property;
            }

            outer = outer->parent();

            if (auto property = searchBoundComponentContexts(
                        v4, context, outer, name, hasProperty, base, originalLookup, ep)) {
                return *property;
            }
        }

        if (lostScopeCache) {
            if (lostScopeCacheResolves(lostScopeCache, v4, name)) {
                if (hasProperty)
                    *hasProperty = true;
                return v4->throwReferenceError(name->toQString());
            }
            lostScopeCache = nullptr;
        }

        if (scopeObject && !scopeObjectLost) {
            if (auto property = searchScopeObject(
                        v4, context, scopeObject, name, hasProperty, base, lookup)) {
                return *property;
            }
        }
        scopeObject = nullptr;

        // The context object would have resolved the name, but it is gone. The search doesn't
        // resume past it. Its type is still known.
        if (!immediateContextDone && !context->contextObject()) {
            if (const QQmlPropertyCache *lostCache = context->lostContextObjectCache();
                lostCache && lostScopeCacheResolves(lostCache, v4, name)) {
                if (hasProperty)
                    *hasProperty = true;
                return v4->throwReferenceError(name->toQString());
            }
        }

        if (auto property = searchContextObject(
                    v4, context, resource, name, hasProperty, base, lookup, originalLookup,
                    contextGetterCall)) {
            return *property;
        }

        immediateContextDone = true;
        context = context->parent();

        // As the hierarchy of contexts is not stable, we can't do accelerated lookups beyond
        // the immediate QML context (of the .qml file).
        lookup = nullptr;
    }

    if (!globalSearched) {
        // Do the generic JS lookup late in case of a non-JavaScript context.
        // The scope, context, types etc should be able to override it.
        if (!isJSContext && performLookup(&result, hasProperty, jsLookup))
            return result->asReturnedValue();

        // Do a lookup in the global object here to avoid expressionContext->unresolvedNames
        // becoming true if we access properties of the global object.
        if (originalLookup) {
            if (cacheGlobalLookup(v4, originalLookup, &result)) {
                if (hasProperty)
                    *hasProperty = true;
                return result->asReturnedValue();
            }
            originalLookup->call = Lookup::Call::ContextGetterGeneric;
        } else if (performLookup(&result, hasProperty, globalLookup)) {
            return result->asReturnedValue();
        }
    } else if (originalLookup) {
        // Not found anywhere. Resolving the global getter throws the ReferenceError.
        originalLookup->resolveGlobalGetter(v4);
        originalLookup->call = Lookup::Call::ContextGetterGeneric;
    }

    expressionContext->setUnresolvedNames(true);

    return Encode::undefined();
}

ReturnedValue QQmlContextWrapper::virtualGet(const Managed *m, PropertyKey id, const Value *receiver, bool *hasProperty)
{
    Q_ASSERT(m->as<QQmlContextWrapper>());
    const QQmlContextWrapper *This = static_cast<const QQmlContextWrapper *>(m);
    return getPropertyAndBase(This, id, receiver, hasProperty, /*base*/nullptr);
}

bool QQmlContextWrapper::virtualPut(Managed *m, PropertyKey id, const Value &value, Value *receiver)
{
    Q_ASSERT(m->as<QQmlContextWrapper>());

    if (id.isSymbol() || id.isArrayIndex())
        return Object::virtualPut(m, id, value, receiver);

    QQmlContextWrapper *resource = static_cast<QQmlContextWrapper *>(m);
    ExecutionEngine *v4 = resource->engine();
    QV4::Scope scope(v4);
    if (scope.hasException())
        return false;
    QV4::Scoped<QQmlContextWrapper> wrapper(scope, resource);

    auto member = wrapper->internalClass()->findValueOrSetter(id);
    if (member.index < UINT_MAX)
        return wrapper->putValue(member.index, member.attrs, value);

    // It's possible we could delay the calculation of the "actual" context (in the case
    // of sub contexts) until it is definitely needed.
    QQmlRefPointer<QQmlContextData> context = wrapper->getContext();
    QQmlRefPointer<QQmlContextData> expressionContext = context;

    if (!context)
        return false;

    // See QQmlContextWrapper::Getter for resolution order

    QObject *scopeObject = wrapper->getScopeObject();
    ScopedString name(scope, id.asStringOrSymbol());

    while (context) {
        // Search context properties
        if (const int propertyIndex = context->propertyIndex(name->d()); propertyIndex != -1) {
            if (propertyIndex < context->numIdValues()) {
                v4->throwError(QLatin1String("left-hand side of assignment operator is not an lvalue"));
                return false;
            }
            return false;
        }

        // Search scope object
        if (scopeObject &&
            QV4::QObjectWrapper::setQmlProperty(v4, context, scopeObject, name, QV4::QObjectWrapper::CheckRevision, value))
            return true;
        scopeObject = nullptr;

        // Search context object
        if (context->contextObject() &&
            QV4::QObjectWrapper::setQmlProperty(v4, context, context->contextObject(), name,
                                                QV4::QObjectWrapper::CheckRevision, value))
            return true;

        context = context->parent();
    }

    expressionContext->setUnresolvedNames(true);

    QString error = QLatin1String("Invalid write to global property \"") + name->toQString() +
            QLatin1Char('"');
    v4->throwError(error);
    return false;
}

ReturnedValue QQmlContextWrapper::resolveQmlContextPropertyLookupGetter(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Scope scope(engine);
    auto *func = engine->currentStackFrame->v4Function;
    ScopedPropertyKey name(scope, engine->identifierTable->asPropertyKey(
                            func->compilationUnit->runtimeStrings[l->nameIndex]));

    // Special hack for bounded signal expressions, where the parameters of signals are injected
    // into the handler expression through the locals of the call context. So for onClicked: { ... }
    // the parameters of the clicked signal are injected and we must allow for them to be found here
    // before any other property from the QML context.
    for (Heap::ExecutionContext *ctx = engine->currentContext()->d(); ctx; ctx = ctx->outer) {
        if (ctx->type == Heap::ExecutionContext::Type_CallContext) {
            const uint index = ctx->internalClass->indexOfValueOrGetter(name);
            if (index < std::numeric_limits<uint>::max()) {
                if (!func->detectedInjectedParameters) {
                    const auto location = func->sourceLocation();
                    qCWarning(lcQmlContext).nospace().noquote()
                            << location.sourceFile << ":" << location.line << ":" << location.column
                            << " Parameter \"" << name->toQString() << "\" is not declared."
                            << " Injection of parameters into signal handlers is deprecated."
                            << " Use JavaScript functions with formal parameters instead.";

                    // Don't warn over and over for the same function
                    func->detectedInjectedParameters = true;
                }

                return static_cast<Heap::CallContext *>(ctx)->locals[index].asReturnedValue();
            }
        }

        // Skip only block and call contexts.
        // Other contexts need a regular QML property lookup. See below.
        if (ctx->type != Heap::ExecutionContext::Type_BlockContext && ctx->type != Heap::ExecutionContext::Type_CallContext)
            break;
    }

    bool hasProperty = false;
    ScopedValue result(scope);

    Scoped<QmlContext> callingQmlContext(scope, engine->qmlContext());
    if (callingQmlContext) {
        Scoped<QQmlContextWrapper> qmlContextWrapper(scope, callingQmlContext->d()->qml());
        result = QQmlContextWrapper::getPropertyAndBase(
                    qmlContextWrapper, name, /*receiver*/nullptr, &hasProperty, base, l);
    } else {
        // Code path typical to worker scripts, compiled with lookups but no qml context.
        result = l->resolveGlobalGetter(engine);
        if (l->call != Lookup::Call::GlobalGetterGeneric) {
            hasProperty = true;
            const Lookup::Call trampoline = l->call;
            l->qmlContextGlobalLookup.scopeObjectPropertyCache = Lookup::tagPropertyCache(nullptr);
            l->qmlContextGlobalLookup.contextObjectPropertyCache = nullptr;
            l->setGlobalGetterTrampoline(trampoline);
            l->call = Lookup::Call::ContextGetterInGlobalObject;
        } else {
            // Not found. This is still a context lookup, not a global one.
            l->call = Lookup::Call::ContextGetterGeneric;
        }
    }
    if (!hasProperty)
        return engine->throwReferenceError(name->toQString());
    return result->asReturnedValue();
}

ReturnedValue QQmlContextWrapper::lookupScript(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Q_UNUSED(base);
    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    if (!qmlContext)
        return QV4::Encode::null();

    QQmlRefPointer<QQmlContextData> context = qmlContext->qmlContext();
    if (!context)
        return QV4::Encode::null();

    QV4::ScopedObject scripts(scope, context->importedScripts());
    if (!scripts)
        return QV4::Encode::null();
    return scripts->get(l->qmlContextScriptLookup.scriptIndex);
}

ReturnedValue QQmlContextWrapper::lookupSingleton(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Q_UNUSED(engine);
    Q_UNUSED(base);

    return l->qmlContextSingletonLookup.singletonObject->asReturnedValue();
}

ReturnedValue QQmlContextWrapper::lookupValueSingleton(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Q_UNUSED(engine);
    Q_UNUSED(base);

    Q_ASSERT(l->qmlContextSingletonLookup.singletonObject == nullptr);
    return l->qmlContextSingletonLookup.singletonValue;
}

ReturnedValue QQmlContextWrapper::lookupIdObject(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Q_UNUSED(base);
    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    if (!qmlContext)
        return QV4::Encode::null();

    QQmlRefPointer<QQmlContextData> context = qmlContext->qmlContext();
    if (!context)
        return QV4::Encode::null();

    // The lookup was populated for the id table of one component. The same code can also run
    // in a different context, for example a script string in a context created by the user.
    // In that case, we have to invalidate.
    if (context->typeCompilationUnit().data()
                    != engine->currentStackFrame->v4Function->executableCompilationUnit()
            || context->componentObjectIndex() != l->qmlContextIdObjectLookup.componentObjectIndex) {
        l->call = Lookup::Call::ContextGetterGeneric;
        return QQmlContextWrapper::resolveQmlContextPropertyLookupGetter(l, engine, base);
    }

    const int objectId = l->qmlContextIdObjectLookup.objectId;
    QQmlEnginePrivate *qmlEngine = QQmlEnginePrivate::get(engine->qmlEngine());

    if (qmlEngine->propertyCapture)
        qmlEngine->propertyCapture->captureProperty(context->idValueBindings(objectId));

    return QV4::QObjectWrapper::wrap(engine, context->idValue(objectId));
}

ReturnedValue QQmlContextWrapper::lookupIdObjectInParentContext(
        Lookup *l, ExecutionEngine *engine, Value *base)
{
    return QQmlContextWrapper::resolveQmlContextPropertyLookupGetter(l, engine, base);
}

static ReturnedValue revertToGenericLookup(Lookup *l, ExecutionEngine *engine, Value *base)
{
    l->releasePropertyCache();
    l->call = Lookup::Call::ContextGetterGeneric;
    return QQmlContextWrapper::resolveQmlContextPropertyLookupGetter(l, engine, base);
}

// The object may be gone once it is being destroyed. Its name is not defined then, just like
// when resolving the name anew.
static ReturnedValue throwLostObjectReferenceError(Lookup *l, ExecutionEngine *engine)
{
    return engine->throwReferenceError(
            engine->currentStackFrame->v4Function->compilationUnit->runtimeStrings[l->nameIndex]
                    ->toQString());
}

template<typename Call>
ReturnedValue callWithScopeObject(Lookup *l, ExecutionEngine *engine, Value *base, Call c)
{
    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    if (!qmlContext)
        return QV4::Encode::undefined();

    const QQmlRefPointer<QQmlContextData> context = qmlContext->qmlContext();
    if (!context)
        return QV4::Encode::undefined();

    if (!isSameComponentContext(l, context.data(), engine))
        return revertToGenericLookup(l, engine, base);

    QObject *scopeObject = qmlContext->qmlScope();
    if (!scopeObject || QQmlData::wasDeleted(scopeObject))
        return throwLostObjectReferenceError(l, engine);

    ScopedValue obj(scope, QV4::QObjectWrapper::wrap(engine, scopeObject));

    if (base)
        *base = obj;

    return c(obj, l->forCall ? QObjectWrapper::NoFlag : QObjectWrapper::AttachMethods);
}

ReturnedValue QQmlContextWrapper::lookupScopeObjectProperty(Lookup *l, ExecutionEngine *engine,
                                                            Value *base)
{
    return callWithScopeObject(
            l, engine, base, [l, engine, base](const Value &obj, QObjectWrapper::Flags flags) {
                return QObjectWrapper::lookupPropertyGetterImpl(
                        l, engine, obj, flags,
                        [l, engine, base]() { return revertToGenericLookup(l, engine, base); });
            });
}

ReturnedValue QQmlContextWrapper::lookupScopeObjectMethod(Lookup *l, ExecutionEngine *engine,
                                                          Value *base)
{
    return callWithScopeObject(
            l, engine, base, [l, engine, base](const Value &obj, QObjectWrapper::Flags flags) {
                return QObjectWrapper::lookupMethodGetterImpl(
                        l, engine, obj, flags,
                        [l, engine, base]() { return revertToGenericLookup(l, engine, base); });
            });
}

template <typename Data, typename Call>
ReturnedValue callWithContextObject(Lookup *l, Data &data, ExecutionEngine *engine, Value *base,
                                    Call c)
{
    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    if (!qmlContext)
        return QV4::Encode::undefined();

    QQmlRefPointer<QQmlContextData> context = qmlContext->qmlContext();
    if (!context)
        return QV4::Encode::undefined();

    if (!isSameComponentContext(l, context.data(), engine))
        return revertToGenericLookup(l, engine, base);

    QObject *contextObject = context->contextObject();
    if (!contextObject || QQmlData::wasDeleted(contextObject))
        return throwLostObjectReferenceError(l, engine);

    if (!matchesPropertyCache(qmlContext->qmlScope(),
                              Lookup::untagPropertyCache(data.scopeObjectPropertyCache))) {
        return revertToGenericLookup(l, engine, base);
    }

    Scoped<QObjectWrapper> obj(scope, QV4::QObjectWrapper::wrap(engine, contextObject));
    Q_ASSERT(obj);

    if (base)
        *base = obj;

    return c(obj->d(), l->forCall ? QObjectWrapper::NoFlag : QObjectWrapper::AttachMethods);
}

ReturnedValue QQmlContextWrapper::lookupContextObjectProperty(
        Lookup *l, ExecutionEngine *engine, Value *base)
{
    auto &data = l->qmlContextObjectPropertyLookup;
    return callWithContextObject(
            l, data, engine, base,
            [l, &data, engine, base](Heap::QObjectWrapper *obj, QObjectWrapper::Flags flags) {
        return QObjectWrapper::lookupPropertyGetterImpl(
                data, engine, obj, flags, [l, engine, base]() {
            return revertToGenericLookup(l, engine, base);
        });
    });
}

ReturnedValue QQmlContextWrapper::lookupContextObjectMethod(
        Lookup *l, ExecutionEngine *engine, Value *base)
{
    auto &data = l->qmlContextObjectMethodLookup;
    return callWithContextObject(
            l, data, engine, base,
            [l, &data, engine, base](Heap::QObjectWrapper *obj, QObjectWrapper::Flags flags) {
        return QObjectWrapper::lookupMethodGetterImpl(
                data, engine, obj, flags, [l, engine, base]() {
            return revertToGenericLookup(l, engine, base);
        });
    });
}

ReturnedValue QQmlContextWrapper::lookupScopeFallbackProperty(Lookup *l, ExecutionEngine *engine, Value *base)
{
    return resolveQmlContextPropertyLookupGetter(l, engine, base);
}

ReturnedValue QQmlContextWrapper::lookupInGlobalObject(Lookup *l, ExecutionEngine *engine, Value *base)
{
    if (Heap::QmlContext *heapContext = engine->qmlContext()) {
        const auto &data = l->qmlContextGlobalLookup;
        const Heap::QQmlContextWrapper *wrapper = heapContext->qml();
        const QQmlContextData *context = wrapper->context;
        if (!context || !isSameComponentContext(l, context, engine)
                || !matchesPropertyCache(
                        wrapper->scopeObject,
                        Lookup::untagPropertyCache(data.scopeObjectPropertyCache))
                || !matchesPropertyCache(context->contextObject(), data.contextObjectPropertyCache)) {
            return revertToGenericLookup(l, engine, base);
        }
    }

    ReturnedValue result = Lookup::doCallGlobal(l->globalGetterTrampoline(), l, engine);
    // In the unlikely event of mutation of the global object, update the trampoline.
    if (l->call != Lookup::Call::ContextGetterInGlobalObject) {
        if (l->call == Lookup::Call::GlobalGetterGeneric) {
            const Lookup::Call generic = l->call;
            l->call = Lookup::Call::ContextGetterInGlobalObject;
            l->releasePropertyCache();
            l->call = generic;
        } else {
            l->setGlobalGetterTrampoline(l->call);
            l->call = Lookup::Call::ContextGetterInGlobalObject;
        }
    }
    return result;
}

ReturnedValue QQmlContextWrapper::lookupInParentContextHierarchy(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    if (!qmlContext)
        return QV4::Encode::undefined();

    QQmlRefPointer<QQmlContextData> context = qmlContext->qmlContext();
    if (!context)
        return QV4::Encode::undefined();

    const auto &data = l->qmlParentContextLookup;
    // The immediate context's names come first. See canCacheBeyondImmediateContext().
    if (!isSameComponentContext(l, context.data(), engine)
            || !matchesPropertyCache(qmlContext->qmlScope(), data.scopeObjectPropertyCache)
            || !matchesPropertyCache(context->contextObject(), data.contextObjectPropertyCache)) {
        return revertToGenericLookup(l, engine, base);
    }

    QQmlRefPointer<QQmlContextData> expressionContext = context;

    QQmlEnginePrivate *ep = QQmlEnginePrivate::get(engine->qmlEngine());

    PropertyKey id =engine->identifierTable->asPropertyKey(engine->currentStackFrame->v4Function->compilationUnit->
                                                           runtimeStrings[l->nameIndex]);
    ScopedString name(scope, id.asStringOrSymbol());

    ScopedValue result(scope);

    for (context = context->parent(); context; context = context->parent()) {
        if (auto property = searchContextProperties(engine, context, name, nullptr, base, nullptr, nullptr, ep))
            return *property;

        // Search context object
        if (QObject *contextObject = context->contextObject()) {
            bool hasProp = false;
            QV4::ScopedObject wrapper(scope, QV4::QObjectWrapper::wrap(engine, contextObject));
            result = QV4::QObjectWrapper::getQmlProperty(
                        engine, context, wrapper->d(), contextObject, name, getQmlPropertyFlags(l),
                        &hasProp);
            if (hasProp) {
                if (base)
                    *base = wrapper;

                return result->asReturnedValue();
            }
        }
    }

    bool hasProp = false;
    result = engine->globalObject->get(name, &hasProp);
    if (hasProp)
        return result->asReturnedValue();

    expressionContext->setUnresolvedNames(true);

    return Encode::undefined();
}

ReturnedValue QQmlContextWrapper::lookupType(Lookup *l, ExecutionEngine *engine, Value *base)
{
    Q_UNUSED(base)

    Scope scope(engine);
    Scoped<QmlContext> qmlContext(scope, engine->qmlContext());
    if (!qmlContext)
        return QV4::Encode::undefined();

    QObject *currentScopeObject = qmlContext->qmlScope();
    if (currentScopeObject && QQmlData::wasDeleted(currentScopeObject))
        return QV4::Encode::undefined();

    Heap::Base *heapObject = l->qmlTypeLookup.qmlTypeWrapper;
    Heap::QQmlTypeWrapper *typeWrapper = static_cast<Heap::QQmlTypeWrapper *>(heapObject);
    QObject *lookupScopeObject = typeWrapper->object;
    if (lookupScopeObject == currentScopeObject)
        return Value::fromHeapObject(heapObject).asReturnedValue();

    // The type wrapper is still valid. We can simply rebase it onto the new scope.
    // The type cannot have changed. The only thing that may have changed is the
    // base object of any attachment.
    Scoped<QQmlTypeWrapper> newWrapper(scope);
    switch (typeWrapper->kind()) {
    case Heap::QQmlTypeWrapper::Type:
        newWrapper = QQmlTypeWrapper::create(engine, currentScopeObject, typeWrapper->type(),
                                             typeWrapper->typeNameMode());
        break;
    case Heap::QQmlTypeWrapper::Namespace:
        newWrapper = QQmlTypeWrapper::create(
                engine, currentScopeObject, typeWrapper->n.typeNamespace,
                typeWrapper->n.importNamespace, typeWrapper->typeNameMode());
        break;
    }
    l->qmlTypeLookup.qmlTypeWrapper.set(engine, newWrapper->d());
    return newWrapper.asReturnedValue();
}

void Heap::QmlContext::init(QV4::ExecutionContext *outerContext, QV4::QQmlContextWrapper *qml)
{
    Heap::ExecutionContext::init(Heap::ExecutionContext::Type_QmlContext);
    outer.set(internalClass->engine, outerContext->d());

    this->activation.set(internalClass->engine, qml->d());
}

Heap::QmlContext *QmlContext::create(
        ExecutionContext *parent, QQmlRefPointer<QQmlContextData> context,
        QObject *scopeObject)
{
    Scope scope(parent);

    Scoped<QQmlContextWrapper> qml(
                scope, scope.engine->memoryManager->allocate<QQmlContextWrapper>(
                    std::move(context), scopeObject));
    Heap::QmlContext *c = scope.engine->memoryManager->alloc<QmlContext>(parent, qml);
    Q_ASSERT(c->vtable() == staticVTable());
    return c;
}

QT_END_NAMESPACE
