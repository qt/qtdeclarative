// Copyright (C) 2016 basysKom GmbH.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <qtest.h>
#include <QSignalSpy>
#include <QQmlEngine>
#include <QLoggingCategory>
#include <QQmlComponent>
#include <QQmlProperty>
#include <QRandomGenerator>
#include <QVariantList>

#include <private/qv4mm_p.h>
#include <private/qv4qobjectwrapper_p.h>
#include <private/qjsvalue_p.h>
#include <private/qqmlengine_p.h>
#include <private/qv4identifiertable_p.h>
#include <private/qv4arraydata_p.h>
#include <private/qqmlcomponentattached_p.h>
#include <private/qv4mapobject_p.h>
#include <private/qv4setobject_p.h>
#include <private/qv4estable_p.h>
#include <private/qv4variantassociationobject_p.h>
#if QT_CONFIG(qml_jit)
#include <private/qv4baselinejit_p.h>
#endif

#include <QtQuickTestUtils/private/qmlutils_p.h>

#include <functional>
#include <memory>

#include <private/qqmlobjectcreator_p.h>
#include <private/qqmldata_p.h>
#include <private/qqmlcomponent_p.h>
#include <private/qv4executablecompilationunit_p.h>

using namespace Qt::StringLiterals;

class IntListBackend : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE QVariantList ids() const { return {1, 2, 3}; }
};

class GroupedObject : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int value MEMBER m_value NOTIFY valueChanged)
public:
    using QObject::QObject;
signals:
    void valueChanged();
private:
    int m_value = 0;
};

class GroupedHolder : public QObject
{
    Q_OBJECT
    Q_PROPERTY(GroupedObject *child READ child CONSTANT)
public:
    GroupedObject *child() { return &m_child; }
private:
    GroupedObject m_child{this};
};

class tst_qv4mm : public QQmlDataTest
{
    Q_OBJECT

public:
    tst_qv4mm();

private slots:
    void gcStats();
    void arrayDataWriteBarrierInteraction();
    void persistentValueMarking_data();
    void persistentValueMarking();
    void multiWrappedQObjects();
    void foreignValueInVarProperty_data();
    void foreignValueInVarProperty();
    void ownedValueInForeignEngine_data();
    void ownedValueInForeignEngine();
    void accessParentOnDestruction();
    void cleanInternalClasses();
    void createObjectsOnDestruction();
    void sharedInternalClassDataMarking();
    void gcTriggeredInOnDestroyed();
    void populateDuringTeardownWithOngoingIncrementalGc();
    void weakValuesAssignedAfterThePhaseThatShouldHandleWeakValues();
    void mapAndSetKeepValuesAlive();
    void jittedStoreLocalMarksValue();
    void forInOnProxyMarksTarget();
    void allocWithMemberDataMidwayDrain();
    void constObjectWrapperOnlyConstInSingleEngine();
    void markObjectWrappersAfterMarkWeakValues();
    void destroyObjectThroughCopyClearsJsWrapper();
    void keepObjectTakenOverByCppDuringMarking_data();
    void keepObjectTakenOverByCppDuringMarking();
    void keepObjectMovedUnderMarkedRoot_data();
    void keepObjectMovedUnderMarkedRoot();
    void takeOverAfterDestroyDecision();
    void copyPersistentValueDuringMarking();
    void variantAssociationObjectMarksMember();
    void jittedSetLookupDoesNotLeaveGarbageOnJSStack();

#ifdef QT_BUILD_INTERNAL
    void validateIncrementalMarkPhase_data();
    void validateIncrementalMarkPhase();
#endif

    void trackObjectDoesNotAccessGarbageOnTheStackOnAllocation();
    void spreadArgumentDoesNotAccessGarbageOnTheStackOnAllocation();
    void scopedConvertToStringFromReturnedValueDoesNotAccessGarbageOnTheStackOnAllocation();
    void scopedConvertToObjectFromReturnedValueDoesNotAccessGarbageOnTheStackOnAllocation();
    void scopedConvertToStringFromValueDoesNotAccessGarbageOnTheStackOnAllocation();
    void scopedConvertToObjectFromValueDoesNotAccessGarbageOnTheStackOnAllocation();

    void dontCrashOnScopedStackFrame();
    void sweepTriggeringChunkAllocation_data();
    void sweepTriggeringChunkAllocation();
    void allocationDuringSweepKeepsAllItsSlots();

    void partitionGrowingContainer();
    void findObjectsForCompilationUnit_data();
    void findObjectsForCompilationUnit();
    void transitionWithExpiredDeadline();
    void redrainDuringSweepWhenRunningToCompletion();
    void destroyOnEngineShutdown_data();
    void destroyOnEngineShutdown();
    void generatorFrameMarking_data();
    void generatorFrameMarking();
    void defaultDerivedConstructorDuringGc_data();
    void defaultDerivedConstructorDuringGc();
    void weakCollectionsDropDeadKeys_data();
    void weakCollectionsDropDeadKeys();
    void weakCollectionCreatedAfterPruning_data();
    void weakCollectionCreatedAfterPruning();
    void mapValueSetAfterMarking_data();
    void mapValueSetAfterMarking();
};

tst_qv4mm::tst_qv4mm()
    : QQmlDataTest(QT_QMLTEST_DATADIR)
{
    QV4::ExecutionEngine engine;
    QV4::Scope scope(engine.rootContext());

    qmlRegisterType<GroupedHolder>("Test", 1, 0, "GroupedHolder");
    qmlRegisterUncreatableType<GroupedObject>("Test", 1, 0, "GroupedObject", u"grouped"_s);
}

void tst_qv4mm::gcStats()
{
    QLoggingCategory::setFilterRules("qt.qml.gc.*=true");
    QQmlEngine engine;
    gc(engine);
    QLoggingCategory::setFilterRules(QString());
}

void tst_qv4mm::arrayDataWriteBarrierInteraction()
{
    QV4::ExecutionEngine engine;
    QCOMPARE(engine.memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);
    engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
    QV4::Heap::Object *unprotectedObject = engine.newObject();
    QV4::Scope scope(&engine);
    QV4::ScopedArrayObject array(scope, engine.newArrayObject());
    constexpr int initialCapacity = 8; // compare qv4arraydata.cpp
    for (int i = 0; i < initialCapacity; ++i) {
        // fromReturnedValue would generally be unsafe, but the gc is blocked here anyway
        array->push_back(QV4::Value::fromReturnedValue(unprotectedObject->asReturnedValue()));
    }
    QVERIFY(!unprotectedObject->isMarked());
    engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;

    // initialize gc
    auto sm = engine.memoryManager->gcStateMachine.get();
    sm->reset();
    while (sm->state != QV4::GCState::MarkGlobalObject) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }

    array->push_back(QV4::Value::fromUInt32(42));
    QVERIFY(!unprotectedObject->isMarked());
    // we should have pushed the new arraydata on the mark stack
    // so if we call drain...
    engine.memoryManager->markStack()->drain();
    // the unprotectedObject should have been marked
    QVERIFY(unprotectedObject->isMarked());
}

enum PVSetOption {
    CopyCtor,
    ValueCtor,
    ObjectCtor,
    ReturnedValueCtor,
    WeakValueAssign,
    ObjectAssign,
};

void tst_qv4mm::persistentValueMarking_data()
{
    QTest::addColumn<PVSetOption>("setOption");

    QTest::addRow("copy") << CopyCtor;
    QTest::addRow("valueCtor") << ValueCtor;
    QTest::addRow("ObjectCtor") << ObjectCtor;
    QTest::addRow("ReturnedValueCtor") << ReturnedValueCtor;
    QTest::addRow("WeakValueAssign") << WeakValueAssign;
    QTest::addRow("ObjectAssign") << ObjectAssign;
}

void tst_qv4mm::persistentValueMarking()
{
    QFETCH(PVSetOption, setOption);
    QV4::ExecutionEngine engine;
    QV4::PersistentValue persistentOrigin; // used for copy ctor
    QV4::Heap::Object *unprotectedObject = engine.newObject();
    {
        QV4::Scope scope(engine.rootContext());
        QV4::ScopedObject object {scope, unprotectedObject};
        persistentOrigin.set(&engine, object);
        QVERIFY(!unprotectedObject->isMarked());
    }
    auto sm = engine.memoryManager->gcStateMachine.get();
    sm->reset();
    while (sm->state != QV4::GCState::MarkGlobalObject) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QVERIFY(engine.isGCOngoing);
    QVERIFY(!unprotectedObject->isMarked());
    switch (setOption) {
    case CopyCtor: {
        QV4::PersistentValue persistentCopy(persistentOrigin);
        QVERIFY(unprotectedObject->isMarked());
        break;
    }
    case ValueCtor: {
        QV4::Value val = QV4::Value::fromHeapObject(unprotectedObject);
        QV4::PersistentValue persistent(&engine, val);
        QVERIFY(unprotectedObject->isMarked());
        break;
    }
    case ObjectCtor: {
        QV4::Scope scope(&engine);
        QV4::ScopedObject o(scope, unprotectedObject);
        // scoped object without scan shouldn't result in marking
        QVERIFY(!unprotectedObject->isMarked());
        QV4::PersistentValue persistent(&engine, o.getPointer());
        QVERIFY(unprotectedObject->isMarked());
        break;
    }
    case ReturnedValueCtor: {
        QV4::PersistentValue persistent(&engine, unprotectedObject->asReturnedValue());
        QVERIFY(unprotectedObject->isMarked());
        break;
    }
    case WeakValueAssign: {
        QV4::WeakValue wv;
        wv.set(&engine, unprotectedObject);
        QVERIFY(!unprotectedObject->isMarked());
        QV4::PersistentValue persistent;
        persistent = wv;
        break;
    }
    case ObjectAssign: {
        QV4::Scope scope(&engine);
        QV4::ScopedObject o(scope, unprotectedObject);
        // scoped object without scan shouldn't result in marking
        QVERIFY(!unprotectedObject->isMarked());
        QV4::PersistentValue persistent;
        persistent = o;
        QVERIFY(unprotectedObject->isMarked());
        break;
    }
    }
}

void tst_qv4mm::multiWrappedQObjects()
{
    QV4::ExecutionEngine engine1;
    QV4::ExecutionEngine engine2;
    {
        QObject object;
        for (int i = 0; i < 10; ++i)
            QV4::QObjectWrapper::ensureWrapper(i % 2 ? &engine1 : &engine2, &object);

        QCOMPARE(engine1.memoryManager->m_pendingFreedObjectWrapperValue.size(), 0);
        QCOMPARE(engine2.memoryManager->m_pendingFreedObjectWrapperValue.size(), 0);
        {
            QV4::WeakValue value;
            value.set(&engine1, QV4::QObjectWrapper::wrap(&engine1, &object));
        }

        QCOMPARE(engine1.memoryManager->m_pendingFreedObjectWrapperValue.size(), 1);
        QCOMPARE(engine2.memoryManager->m_pendingFreedObjectWrapperValue.size(), 0);

        // The additional WeakValue from m_multiplyWrappedQObjects hasn't been moved
        // to m_pendingFreedObjectWrapperValue yet. It's still alive after all.
        gc(engine1);
        QCOMPARE(engine1.memoryManager->m_pendingFreedObjectWrapperValue.size(), 1);

        // engine2 doesn't own the object as engine1 was the first to wrap it above.
        // Therefore, no effect here.
        gc(engine2);
        QCOMPARE(engine2.memoryManager->m_pendingFreedObjectWrapperValue.size(), 0);
    }

    // Clears m_pendingFreedObjectWrapperValue. Now it's really dead.
    gc(engine1);
    QCOMPARE(engine1.memoryManager->m_pendingFreedObjectWrapperValue.size(), 0);

    gc(engine2);
    QCOMPARE(engine2.memoryManager->m_pendingFreedObjectWrapperValue.size(), 0);
}

void tst_qv4mm::foreignValueInVarProperty_data()
{
    QTest::addColumn<QString>("storeStatement");
    QTest::addColumn<bool>("refused");

    // Assigning converts the value via QVariant, which refuses to move a JavaScript object to
    // another engine. Passing it to a QML method converts it to the argument type, which copies.
    QTest::newRow("assigned") << QStringLiteral("shared.stored = crossed") << true;
    QTest::newRow("passed to method") << QStringLiteral("shared.store(crossed)") << false;
}

// A "var" property of an object owned by one engine comes to hold a value that lives in the
// heap of another engine. See QTBUG-60984.
void tst_qv4mm::foreignValueInVarProperty()
{
    QFETCH(QString, storeStatement);
    QFETCH(bool, refused);

    QQmlEngine owner;
    QJSEngine other;

    QQmlComponent component(&owner, testFileUrl("sharedWithOtherEngine.qml"));
    std::unique_ptr<QObject> shared(component.create());
    QVERIFY2(shared.get(), qPrintable(component.errorString()));
    other.globalObject().setProperty(QStringLiteral("shared"), other.newQObject(shared.get()));

    if (refused)
        QTest::ignoreMessage(QtWarningMsg, "JSValue can't be reassigned to another engine.");
    const QJSValue crossed = other.evaluate(
            QStringLiteral("var crossed = { tag: 'from the other engine' }; %1; true")
                    .arg(storeStatement));
    QVERIFY2(!crossed.isError(), qPrintable(crossed.toString()));

    // Mark bits live in the chunk of the object being marked, but they are only cleared at the
    // end of the owning memory manager's sweep. So whatever the owning engine blackens in the
    // other engine's chunks here stays black until that engine has swept once.
    gc(owner);

    // Everything the other engine allocates from now on hangs off objects that are already
    // black for it.
    const QJSValue allocated = other.evaluate(
            QStringLiteral("crossed.late = { marker: 'allocated late' }; true"));
    QVERIFY2(!allocated.isError(), qPrintable(allocated.toString()));

    // Its mark phase skips those, never sees the new children, and frees them although they are
    // still referenced.
    gc(*other.handle());

    QCOMPARE(other.evaluate(QStringLiteral("String(crossed.late.marker)")).toString(),
             QStringLiteral("allocated late"));
}

void tst_qv4mm::ownedValueInForeignEngine_data()
{
    QTest::addColumn<QString>("accessExpression");
    QTest::addColumn<bool>("refused");

    // The "var" property holds a JavaScript object, which cannot leave its engine. The QML
    // method is handed out as a plain method wrapper instead of its function object.
    QTest::newRow("var property") << QStringLiteral("shared.payload") << true;
    QTest::newRow("QML method") << QStringLiteral("shared.store") << false;
}

// The mirror image: a value living in the owning engine's heap becomes a GC root of another
// engine, which then marks into chunks it does not own.
void tst_qv4mm::ownedValueInForeignEngine()
{
    QFETCH(QString, accessExpression);
    QFETCH(bool, refused);

    QQmlEngine owner;
    QJSEngine other;

    QQmlComponent component(&owner, testFileUrl("sharedWithOtherEngine.qml"));
    std::unique_ptr<QObject> shared(component.create());
    QVERIFY2(shared.get(), qPrintable(component.errorString()));
    owner.globalObject().setProperty(QStringLiteral("shared"), owner.newQObject(shared.get()));
    other.globalObject().setProperty(QStringLiteral("shared"), other.newQObject(shared.get()));

    if (refused)
        QTest::ignoreMessage(QtWarningMsg, "JSValue can't be reassigned to another engine.");
    const QJSValue escaped = other.evaluate(
            QStringLiteral("var escaped = %1; true").arg(accessExpression));
    QVERIFY2(!escaped.isError(), qPrintable(escaped.toString()));

    gc(*other.handle());

    const QJSValue allocated = owner.evaluate(
            QStringLiteral("%1.late = { marker: 'allocated late' }; true").arg(accessExpression));
    QVERIFY2(!allocated.isError(), qPrintable(allocated.toString()));

    gc(owner);

    QCOMPARE(owner.evaluate(QStringLiteral("String(%1.late.marker)").arg(accessExpression))
                     .toString(),
             QStringLiteral("allocated late"));
}

void tst_qv4mm::accessParentOnDestruction()
{
    QQmlEngine engine;

    QQmlComponent component(&engine, testFileUrl("createdestroy.qml"));
    std::unique_ptr<QObject> obj(component.create());
    QVERIFY(obj);
    QPointer<QObject> timer = qvariant_cast<QObject *>(obj->property("timer"));
    QVERIFY(timer);
    QTRY_VERIFY_WITH_TIMEOUT(!timer->property("running").toBool(), 2s);
    QCOMPARE(obj->property("iterations").toInt(), 100);
    QCOMPARE(obj->property("creations").toInt(), 100);
    gc(engine); // ensure incremental gc has finished, and collected all objects
    // TODO: investigaet whether we really need two gc rounds for incremental gc
    gc(engine); // ensure incremental gc has finished, and collected all objects
    QCOMPARE(obj->property("destructions").toInt(), 100);
}

void tst_qv4mm::cleanInternalClasses()
{
    QV4::ExecutionEngine engine;
    QV4::Scope scope(engine.rootContext());
    QV4::ScopedObject object(scope, engine.newObject());
    QV4::ScopedObject prototype(scope, engine.newObject());

    // Set a prototype so that we get a unique IC.
    object->setPrototypeOf(prototype);

    QV4::Scoped<QV4::InternalClass> prevIC(scope, object->internalClass());
    QVERIFY(prevIC->d()->transitions.empty());

    uint prevIcChainLength = 0;
    for (QV4::Heap::InternalClass *ic = object->internalClass(); ic; ic = ic->parent)
        ++prevIcChainLength;

    const auto checkICCHainLength = [&]() {
        uint icChainLength = 0;
        for (QV4::Heap::InternalClass *ic = object->internalClass(); ic; ic = ic->parent)
            ++icChainLength;

        const uint redundant = object->internalClass()->numRedundantTransitions;
        QVERIFY(redundant <= QV4::Heap::InternalClass::MaxRedundantTransitions);

        // A removal makes two transitions redundant.
        QVERIFY(icChainLength <= prevIcChainLength + 2 * redundant);
    };

    const uint numTransitions = 16 * 1024;

    // Keep identifiers in a separate array so that we don't have to allocate them in the loop that
    // should test the GC on InternalClass allocations.
    QV4::ScopedArrayObject identifiers(scope, engine.newArrayObject());
    for (uint i = 0; i < numTransitions; ++i) {
        QV4::Scope scope(&engine);
        QV4::ScopedString s(scope);
        s = engine.newIdentifier(QString::fromLatin1("key%1").arg(i));
        identifiers->push_back(s);

        QV4::ScopedValue v(scope);
        v->setDouble(i);
        object->insertMember(s, v);
    }

    // There is a chain of ICs originating from the original class.
    QCOMPARE(prevIC->d()->transitions.size(), 1u);
    QVERIFY(prevIC->d()->transitions.front().lookup != nullptr);

    // When allocating the InternalClass objects required for deleting properties, eventually
    // the IC chain gets truncated, dropping all the removed properties.
    for (uint i = 0; i < numTransitions; ++i) {
        QV4::Scope scope(&engine);
        QV4::ScopedString s(scope, identifiers->get(i));
        QV4::Scoped<QV4::InternalClass> ic(scope, object->internalClass());
        QVERIFY(ic->d()->parent != nullptr);
        QV4::ScopedValue val(scope, object->get(s->toPropertyKey()));
        QCOMPARE(val->toNumber(), double(i));
        QVERIFY(object->deleteProperty(s->toPropertyKey()));
        QVERIFY(!object->hasProperty(s->toPropertyKey()));
        QVERIFY(object->internalClass() != ic->d());
    }

    // None of the properties we've added are left
    for (uint i = 0; i < numTransitions; ++i) {
        QV4::ScopedString s(scope, identifiers->get(i));
        QVERIFY(!object->hasProperty(s->toPropertyKey()));
    }

    // Also no other properties have appeared
    QScopedPointer<QV4::OwnPropertyKeyIterator> iterator(object->ownPropertyKeys(object));
    QVERIFY(!iterator->next(object).isValid());

    checkICCHainLength();

    // Add and remove properties until it clears all remaining redundant ones
    uint i = 0;
    while (object->internalClass()->numRedundantTransitions > 0) {
        i = (i + 1) % numTransitions;
        QV4::ScopedString s(scope, identifiers->get(i));
        QV4::ScopedValue v(scope);
        v->setDouble(i);
        object->insertMember(s, v);
        QVERIFY(object->deleteProperty(s->toPropertyKey()));
    }

    // Make sure that all dangling ICs are actually gone.
    gc(engine);
    // NOTE: If we allocate new ICs during gc (potentially triggered on alloc),
    // then they will survive the previous gc call
    // run gc again to ensure that a full gc cycle happens
    gc(engine);

    // Now the GC has removed the ICs we originally added by adding properties.
    QVERIFY(prevIC->d()->transitions.empty() || prevIC->d()->transitions.front().lookup == nullptr);

    // Same thing with redundant prototypes
    for (uint i = 0; i < numTransitions; ++i) {
        QV4::ScopedObject prototype(scope, engine.newObject());
        object->setPrototypeOf(prototype); // Makes previous prototype redundant
    }

    checkICCHainLength();
}

void tst_qv4mm::createObjectsOnDestruction()
{
    QQmlEngine engine;

    QQmlComponent component(&engine, testFileUrl("createobjects.qml"));
    std::unique_ptr<QObject> obj(component.create());
    QVERIFY(obj);
    QCOMPARE(obj->property("numChecked").toInt(), 1000);
    QCOMPARE(obj->property("ok").toBool(), true);
}

void tst_qv4mm::sharedInternalClassDataMarking()
{
    QV4::ExecutionEngine engine;
    QV4::Scope scope(engine.rootContext());
    QV4::ScopedObject object(scope, engine.newObject());
    QVERIFY(!engine.memoryManager->gcBlocked);
    // no scoped classes, as that would defeat the point of the test
    // we block the gc instead so that the allocation can't trigger the gc
    engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
    QV4::Heap::String *s = engine.newString(QString::fromLatin1("test"));
    QV4::PropertyKey id = engine.identifierTable->asPropertyKeyImpl(s);
    engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
    QVERIFY(!id.asStringOrSymbol()->isMarked());

    auto sm = engine.memoryManager->gcStateMachine.get();
    sm->reset();
    while (sm->state != QV4::GCState::MarkGlobalObject) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }

    // simulate partial marking caused by drain due mark stack running out of space
    // and running out of time during drain phase for complete marking
    // the last part is necessary for us to find not-already marked name/value pair to put into
    // the object

    QVERIFY(engine.memoryManager->markStack()->isEmpty());
    QVERIFY(!id.asStringOrSymbol()->isMarked());
    {

        // for simplcity's sake we create a new PropertyKey - if gc were actually ongoing that would
        // already mark it. In practice we would need to retrieve an existing one from an unmarked
        // object, and then make that object unreachable afterwards.
        object->put(id, QV4::Value::fromUInt32(42));
        engine.memoryManager->markStack()->drain();
        QVERIFY(id.asStringOrSymbol()->isMarked());
    }
    gc(engine);
    // sanity check that we still can lookup the value
    QV4::ScopedString s2(scope, engine.newString(QString::fromLatin1("test")));
    auto val = QV4::Value::fromReturnedValue(object->get(s2->toPropertyKey()));
    QCOMPARE(val.toUInt32(), 42u);
}

void tst_qv4mm::gcTriggeredInOnDestroyed()
{
    QQmlEngine engine;
    QV4::ExecutionEngine &v4 = *engine.handle();

    QPointer<QObject> testObject = new QObject; // unparented, will be deleted
    auto cleanup = qScopeGuard([&]() {
        if (testObject)
            testObject->deleteLater();
    });

    QQmlComponent component(&engine, testFileUrl("simpleObject.qml"));
    auto toBeCollected = component.create();
    QVERIFY(toBeCollected);
    QJSEngine::setObjectOwnership(toBeCollected, QJSEngine::JavaScriptOwnership);
    QV4::QObjectWrapper::ensureWrapper(&v4, toBeCollected);
    QVERIFY(qmlEngine(toBeCollected));
    QQmlComponentAttached *attached = QQmlComponent::qmlAttachedProperties(toBeCollected);
    QVERIFY(attached);


    QV4::Scope scope(v4.rootContext());
    QCOMPARE(v4.memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);



    // let the gc run up to CallDestroyObjects
    auto sm = v4.memoryManager->gcStateMachine.get();
    sm->reset();
    v4.memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;
    while (sm->state != QV4::GCState::CallDestroyObjects && sm->state != QV4::GCState::Invalid) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QCOMPARE(sm->state, QV4::GCState::CallDestroyObjects);

    QV4::ScopedValue val(scope);
    bool calledOnDestroyed = false;
    auto con = connect(attached, &QQmlComponentAttached::destruction, this, [&]() {
        calledOnDestroyed = true;
        // we trigger uncommon code paths:
        // create ObjectWrapper in destroyed hadnler
        auto ddata = QQmlData::get(testObject.get(), false);
        QVERIFY(!ddata); // we don't have ddata yet (otherwise we'd already have an object wrapper)
        val = QV4::QObjectWrapper::wrap(&v4, testObject.get());
        QJSEngine::setObjectOwnership(testObject, QJSEngine::JavaScriptOwnership);

        // and also try to trigger a force gc completion
        bool gcComplete = v4.memoryManager->tryForceGCCompletion();
        QVERIFY(!gcComplete);
    });
    while (!calledOnDestroyed && sm->state != QV4::GCState::Invalid) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QVERIFY(!QTest::currentTestFailed());
    QObject::disconnect(con);
    QVERIFY(calledOnDestroyed);

    bool gcComplete = v4.memoryManager->tryForceGCCompletion();
    QVERIFY(gcComplete);
    val = QV4::Value::undefinedValue(); // no longer keep a reference on the stack
    QCOMPARE(sm->state, QV4::GCState::Invalid);
    QVERIFY(testObject); // must not have be deleted, referenced by val

    gc(v4); // run another gc cycle
    QVERIFY(!testObject); // now collcted by gc
}

// QTBUG-138621 / QTBUG-134687: If an incremental GC is still in progress when the
// engine is torn down, ~MemoryManager aborts the run (dropping the mark stack) but
// leaves gcBlocked == NormalBlocked. The final lastSweep then destroys objects and
// runs their C++ destruction handlers in that stale state. If such a handler
// instantiates a QML object whose compilation unit has not been populated yet,
// ExecutableCompilationUnit::populate()'s GCCriticalSection destructor observes the
// stale NormalBlocked state (m_oldState != Unblocked) and marks the unit through the
// already-freed (null) mark stack, crashing in MarkStack::push().
void tst_qv4mm::populateDuringTeardownWithOngoingIncrementalGc()
{
    auto engine = std::make_unique<QQmlEngine>();
    QV4::ExecutionEngine &v4 = *engine->handle();

    // Load a component now, so its compilation unit exists, but never create an
    // instance, so the executable compilation unit stays un-populated. Keep our own
    // reference to the unit: populate() only needs the loaded unit, not the type
    // loader (which is torn down before the memory manager during engine destruction).
    QQmlRefPointer<QV4::ExecutableCompilationUnit> pending;
    {
        QQmlComponent component(engine.get(), testFileUrl("populateDuringSweep.qml"));
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        pending = QQmlComponentPrivate::get(&component)->compilationUnit();
        QVERIFY(pending);
    }

    // A JavaScript-owned object with no other references. It is destroyed during the
    // memory manager's final sweep; its destroyed() handler runs in the buggy window.
    QQmlComponent trigger(engine.get(), testFileUrl("simpleObject.qml"));
    QVERIFY2(!trigger.isError(), qPrintable(trigger.errorString()));
    QObject *obj = trigger.create();
    QVERIFY(obj);
    QJSEngine::setObjectOwnership(obj, QJSEngine::JavaScriptOwnership);
    QV4::QObjectWrapper::ensureWrapper(&v4, obj);

    QSignalSpy destroyed(obj, &QObject::destroyed);
    connect(obj, &QObject::destroyed, this, [pending = std::move(pending)]() {
        // When run from ~MemoryManager::sweep() during teardown, gcBlocked == NormalBlocked
        // while the mark stack has already been freed.
        if (pending->engine)
            pending->populate();
    });

    // Start a real incremental garbage collection and let it pause after its first
    // slice, exactly as an ordinary incremental run pauses between event-loop
    // iterations. A minimal time limit makes runGC() execute just the initial step
    // (which creates the mark stack) before the deadline stops it, leaving the GC in
    // progress so that ~MemoryManager takes its abort branch during teardown.
    auto *mm = v4.memoryManager;
    mm->gcStateMachine->timeLimit = std::chrono::microseconds(1);
    mm->runGC();
    QVERIFY(v4.isGCOngoing);
    QVERIFY(mm->markStack());
    QCOMPARE(mm->gcBlocked, QV4::MemoryManager::NormalBlocked);

    // Push the unmanaged heap over its limit. Otherwise the GCCriticalSection opened by
    // populate() bails out at the isAboveUnmanagedHeapLimit() check in its destructor and
    // never reaches the re-entrant GC that the inShutdown guard is meant to suppress.
    mm->unmanagedHeapSizeGCLimit = 0;
    mm->changeUnmanagedHeapSizeUsage(1);

    // Destroying the engine aborts the incremental GC and runs the final sweep, which
    // destroys obj and invokes the handler above. With the bug present this crashes;
    // once ~MemoryManager also resets gcBlocked the teardown completes cleanly.
    engine.reset();

    // The object may only be scheduled for deferred deletion during teardown rather than
    // deleted by the final sweep. Wait here for the signal so that any crash in the lambda
    // is correctly attributed to this test.
    QVERIFY(!destroyed.isEmpty() || destroyed.wait());
}

void tst_qv4mm::weakValuesAssignedAfterThePhaseThatShouldHandleWeakValues()
{
    QObject testObject;
    QV4::ExecutionEngine v4;

    QCOMPARE(v4.memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);



    // let the gc run up to CallDestroyObjects
    auto sm = v4.memoryManager->gcStateMachine.get();
    sm->reset();
    v4.memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;


    // run just before the sweeping face
    while (sm->state != QV4::GCState::DoSweep && sm->state != QV4::GCState::Invalid) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QCOMPARE(sm->state, QV4::GCState::DoSweep);

    {
        // simulate code accessing the object wrapper for an object
        QV4::Scope scope(v4.rootContext());
        QV4::ScopedValue value(scope);
        value = QV4::QObjectWrapper::wrap(&v4, &testObject);
        // let it go out of scope before any stack re-scanning could happen
    }

    bool gcComplete = v4.memoryManager->tryForceGCCompletion();
    QVERIFY(gcComplete);

    auto ddata = QQmlData::get(&testObject);
    QVERIFY(ddata);
    if (ddata->jsWrapper.isUndefined()) {
        // it's in principle valid for the wrapper to be reset, though the current
        // implementation doesn't do it, and it requires some care
        qWarning("Double-check the handling of weak values and object wrappers in the gc");
        return;
    }
    QVERIFY(ddata->jsWrapper.valueRef()->heapObject()->inUse());
}

void tst_qv4mm::mapAndSetKeepValuesAlive()
{
    {
        QJSEngine jsEngine;
        QV4::ExecutionEngine &engine = *jsEngine.handle();

        QV4::Scope scope(&engine);
        auto map = jsEngine.evaluate("new Map()");
        QV4::ScopedFunctionObject afunction(scope, engine.memoryManager->alloc<QV4::FunctionObject>()); // hack, we just need about any function object
        QV4::Value thisObject = QV4::Value::fromReturnedValue(QJSValuePrivate::asReturnedValue(&map));

        QVERIFY(!engine.memoryManager->gcBlocked);
        // no scoped classes, as that would defeat the point of the test
        // we block the gc instead so that the allocation can't trigger the gc
        engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
        QV4::Heap::String *key = engine.newString(QString::fromLatin1("key"));
        QV4::Heap::String *value = engine.newString(QString::fromLatin1("value"));
        QV4::Value values[2] = { QV4::Value::fromHeapObject(key), QV4::Value::fromHeapObject(value) };
        engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
        QVERIFY(!key->isMarked());
        QVERIFY(!value->isMarked());

        auto sm = engine.memoryManager->gcStateMachine.get();
        sm->reset();
        while (sm->state != QV4::GCState::HandleQObjectWrappers) {
            QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
            sm->state = stateInfo.execute(sm, sm->stateData);
        }
        QV4::MapPrototype::method_set(afunction.getPointer(), &thisObject, values, 2);

        // check that we can still insert primitve values - they don't get marked
        // but they also should not casue any corrpution - note that a weak map
        // only accepts object keys
        values[0] = QV4::Value::fromInt32(12);
        values[1] = QV4::Value::fromInt32(13);
        QV4::MapPrototype::method_set(afunction.getPointer(), &thisObject, values, 2);

        QVERIFY(key->isMarked());
        QVERIFY(value->isMarked());
        bool gcComplete = engine.memoryManager->tryForceGCCompletion();
        QVERIFY(gcComplete);
        QVERIFY(key->inUse());
        QVERIFY(value->inUse());
        gc(engine);
        QCOMPARE(map.property("size").toInt(), 2);
    }
    {
        QJSEngine jsEngine;
        QV4::ExecutionEngine &engine = *jsEngine.handle();

        QV4::Scope scope(&engine);
        auto map = jsEngine.evaluate("new WeakMap()");
        QV4::ScopedFunctionObject afunction(scope, engine.memoryManager->alloc<QV4::FunctionObject>()); // hack, we just need about any function object
        QV4::Value thisObject = QV4::Value::fromReturnedValue(QJSValuePrivate::asReturnedValue(&map));

        QVERIFY(!engine.memoryManager->gcBlocked);
        // no scoped classes, as that would defeat the point of the test
        // we block the gc instead so that the allocation can't trigger the gc
        engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
        QV4::Heap::Object *key = engine.newObject();
        QV4::Heap::String *value = engine.newString(QString::fromLatin1("value"));
        QV4::Value values[2] = { QV4::Value::fromHeapObject(key), QV4::Value::fromHeapObject(value) };
        engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
        QVERIFY(!key->isMarked());
        QVERIFY(!value->isMarked());

        auto sm = engine.memoryManager->gcStateMachine.get();
        sm->reset();
        while (sm->state != QV4::GCState::HandleQObjectWrappers) {
            QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
            sm->state = stateInfo.execute(sm, sm->stateData);
        }
        QV4::WeakMapPrototype::method_set(afunction.getPointer(), &thisObject, values, 2);
        QVERIFY(!engine.hasException);
        QVERIFY(key->isMarked());
        QVERIFY(value->isMarked());
        bool gcComplete = engine.memoryManager->tryForceGCCompletion();
        QVERIFY(gcComplete);
        QVERIFY(key->inUse());
        QVERIFY(value->inUse());
        gc(engine);
        QCOMPARE(map.property("size").toInt(), 0);
    }
    {
        QJSEngine jsEngine;
        QV4::ExecutionEngine &engine = *jsEngine.handle();

        QV4::Scope scope(&engine);
        auto map = jsEngine.evaluate("new Set()");
        QV4::ScopedFunctionObject afunction(scope, engine.memoryManager->alloc<QV4::FunctionObject>()); // hack, we just need about any function object
        QV4::Value thisObject = QV4::Value::fromReturnedValue(QJSValuePrivate::asReturnedValue(&map));

        QVERIFY(!engine.memoryManager->gcBlocked);
        // no scoped classes, as that would defeat the point of the test
        // we block the gc instead so that the allocation can't trigger the gc
        engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
        QV4::Heap::Object *key = engine.newObject();
        QV4::Value values[1] = { QV4::Value::fromHeapObject(key) };
        engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
        QVERIFY(!key->isMarked());

        auto sm = engine.memoryManager->gcStateMachine.get();
        sm->reset();
        while (sm->state != QV4::GCState::HandleQObjectWrappers) {
            QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
            sm->state = stateInfo.execute(sm, sm->stateData);
        }
        QV4::SetPrototype::method_add(afunction.getPointer(), &thisObject, values, 1);
        values[0] = QV4::Value::fromInt32(13);
        QV4::SetPrototype::method_add(afunction.getPointer(), &thisObject, values, 1);
        QVERIFY(!engine.hasException);
        QVERIFY(key->isMarked());
        bool gcComplete = engine.memoryManager->tryForceGCCompletion();
        QVERIFY(gcComplete);
        QVERIFY(key->inUse());
        gc(engine);
        QCOMPARE(map.property("size").toInt(), 2);
    }
    {
        QJSEngine jsEngine;
        QV4::ExecutionEngine &engine = *jsEngine.handle();

        QV4::Scope scope(&engine);
        auto map = jsEngine.evaluate("new WeakSet()");
        QV4::ScopedFunctionObject afunction(scope, engine.memoryManager->alloc<QV4::FunctionObject>()); // hack, we just need about any function object
        QV4::Value thisObject = QV4::Value::fromReturnedValue(QJSValuePrivate::asReturnedValue(&map));

        QVERIFY(!engine.memoryManager->gcBlocked);
        // no scoped classes, as that would defeat the point of the test
        // we block the gc instead so that the allocation can't trigger the gc
        engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
        QV4::Heap::Object *key = engine.newObject();
        QV4::Value values[1] = { QV4::Value::fromHeapObject(key) };
        engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
        QVERIFY(!key->isMarked());

        auto sm = engine.memoryManager->gcStateMachine.get();
        sm->reset();
        while (sm->state != QV4::GCState::HandleQObjectWrappers) {
            QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
            sm->state = stateInfo.execute(sm, sm->stateData);
        }
        QV4::WeakSetPrototype::method_add(afunction.getPointer(), &thisObject, values, 1);
        QVERIFY(!engine.hasException);
        QVERIFY(key->isMarked());
        bool gcComplete = engine.memoryManager->tryForceGCCompletion();
        QVERIFY(gcComplete);
        QVERIFY(key->inUse());
        gc(engine);
        QCOMPARE(map.property("size").toInt(), 0);
    }
}

QV4::ReturnedValue method_force_jit(const QV4::FunctionObject *b, const QV4::Value *, const QV4::Value *argv, int argc)
{
#if QT_CONFIG(qml_jit)
    auto *v4 =b->engine();

    Q_ASSERT(argc == 1);
    QV4::Scope scope(v4);
    QV4::Scoped<QV4::JavaScriptFunctionObject> functionObject(scope, argv[0]);
    auto *func = static_cast<QV4::Heap::JavaScriptFunctionObject *>(functionObject->heapObject())->function;
    Q_ASSERT(func);
    func->interpreterCallCount = std::numeric_limits<int>::max();
    if (!v4->canJIT(func))
        return QV4::StaticValue::fromBoolean(false).asReturnedValue();
    QV4::JIT::BaselineJIT(func).generate();
    return QV4::StaticValue::fromBoolean(true).asReturnedValue();
#else
    Q_UNUSED(b);
    Q_UNUSED(argv);
    Q_UNUSED(argc);
    return QV4::StaticValue::fromBoolean(false).asReturnedValue();
#endif
}

QV4::ReturnedValue method_setup_gc_for_test(const QV4::FunctionObject *b, const QV4::Value *, const QV4::Value *, int)
{
    auto *v4 =b->engine();
    auto *mm = v4->memoryManager;
    mm->runFullGC();

    auto sm = v4->memoryManager->gcStateMachine.get();
    sm->reset();
    while (sm->state != QV4::GCState::MarkGlobalObject) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }

    return QV4::Encode::undefined();
}

QV4::ReturnedValue method_is_marked(const QV4::FunctionObject *, const QV4::Value *, const QV4::Value *argv, int argc)
{
    Q_ASSERT(argc == 1);

    auto h = argv[0].heapObject();
    Q_ASSERT(h);
    return QV4::Encode(h->isMarked());
}

void tst_qv4mm::jittedStoreLocalMarksValue()
{
    QQmlEngine engine;

    auto *v4 = engine.handle();
    auto globalObject = v4->globalObject;
    globalObject->defineDefaultProperty(QStringLiteral("__setupGC"), method_setup_gc_for_test);
    globalObject->defineDefaultProperty(QStringLiteral("__forceJit"), method_force_jit);
    globalObject->defineDefaultProperty(QStringLiteral("__isMarked"), method_is_marked);

    QQmlComponent comp(&engine, testFileUrl("storeLocal.qml"));
    QVERIFY(comp.isReady());
    std::unique_ptr<QObject> root {comp.create()};

    QVERIFY(root);
    bool ok = false;
    int result = root->property("result").toInt(&ok);
    QVERIFY(ok);
    if (result == -1)
        QSKIP("Could not run JIT");
    QCOMPARE(result, 0);
}

QV4::ReturnedValue method_in_use(const QV4::FunctionObject *, const QV4::Value *, const QV4::Value *argv, int argc) {
    static QV4::Value::HeapBasePtr target = nullptr;

    if (argc == 1) {
        target = argv[0].heapObject();
    }

    Q_ASSERT(target);
    return QV4::Encode(target->inUse());
}

void tst_qv4mm::forInOnProxyMarksTarget() {
    QQmlEngine engine;
    auto *v4 = engine.handle();
    auto globalObject = v4->globalObject;
    globalObject->defineDefaultProperty(QStringLiteral("__inUse"), method_in_use);

    QQmlComponent comp(&engine, testFileUrl("forInOnProxyMarksTarget.qml"));
    QVERIFY(comp.isReady());
    std::unique_ptr<QObject> root {comp.create()};

    QVERIFY(root);
    QVERIFY(root->property("wasInUseBeforeRevoke").toBool());
    QVERIFY(root->property("wasInUseAfterRevoke").toBool());
}


struct DebugMemoryManager : QV4::MemoryManager
{
public:
     QV4::Heap::Object *allocObjectWithMemberData(const QV4::VTable *vtable, uint nMembers)
    {
        return  QV4::MemoryManager::allocObjectWithMemberData(vtable, nMembers);
    }
};

void tst_qv4mm::allocWithMemberDataMidwayDrain()
{
    QV4::ExecutionEngine v4 {};


    QCOMPARE(v4.memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);

    auto sm = v4.memoryManager->gcStateMachine.get();
    sm->reset();
    v4.memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;
    while (sm->state != QV4::GCState::InitCallDestroyObjects) {
        QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QCOMPARE(sm->state, QV4::GCState::InitCallDestroyObjects);

    v4.memoryManager->markStack()->setSoftLimit(0);
    // UB cast, but works in practice
    auto *debugMM =  static_cast<DebugMemoryManager *>(v4.memoryManager);
    // should not trigger an assertion!
    auto *o = debugMM->allocObjectWithMemberData(QV4::Object::staticVTable(), 1024);
    // need to set the IC of the object itself, otherwise it will cause issues during
    // engine shutdown
    o->internalClass.set(&v4, QV4::Object::defaultInternalClass(&v4));
    QVERIFY(o); // dummy check
}

void tst_qv4mm::constObjectWrapperOnlyConstInSingleEngine()
{
    auto myObject = new QObject(this);
    QV4::ExecutionEngine e1 {};
    // prevent the gc from running too early
    e1.memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;
    // create a non-const wrapper in the first engine
    QV4::QObjectWrapper::ensureWrapper(&e1, myObject);
    {
        QV4::ExecutionEngine e2 {};
        QV4::Scope scope(&e2);
        // create a const wrapper in the second engine
        QV4::ScopedValue val(scope, QV4::QObjectWrapper::wrapConst(&e2, myObject));
    }
    QVERIFY(!e1.m_multiplyWrappedQObjects);
    auto ddata = QQmlData::get(myObject, false);
    QVERIFY(ddata);
    QVERIFY(ddata->hasConstWrapper);
    e1.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
    gc(e1); // should not trigger an assert
    // hasConstWrapper only tells us that at some point, some engine created one;
    // the const wrappers are not actually shared, but we can't know when the last
    // one is gone
    QVERIFY(ddata->hasConstWrapper);
}

void tst_qv4mm::markObjectWrappersAfterMarkWeakValues()
{
    // Advance gc to just after MarkWeakValues
    const auto setupGC = [](QV4::ExecutionEngine *v4) {
        QCOMPARE(v4->memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);
        auto sm = v4->memoryManager->gcStateMachine.get();
        sm->reset();
        v4->memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;
        const QV4::GCState targetState = QV4::GCState(QV4::GCState::MarkWeakValues + 1);
        while (sm->state != targetState) {
            QV4::GCStateInfo& stateInfo = sm->stateInfoMap[int(sm->state)];
            sm->state = stateInfo.execute(sm, sm->stateData);
        }
        QCOMPARE(sm->state,  targetState);
    };

    QQmlEngine engine;
    QV4::ExecutionEngine *v4 = engine.handle();
    setupGC(v4);

    QObject *object = new QObject;
    object->setObjectName("yep");
    QJSEngine::setObjectOwnership(object, QJSEngine::JavaScriptOwnership);
    engine.rootContext()->setContextProperty("prop", object);
    (void) QV4::QObjectWrapper::wrap(v4, object);
    QVERIFY(v4->memoryManager->tryForceGCCompletion());

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    const QVariant retrieved = engine.rootContext()->contextProperty("prop");
    QVERIFY(qvariant_cast<QObject *>(retrieved));
    QCOMPARE(qvariant_cast<QObject *>(retrieved)->objectName(), "yep");
}

void tst_qv4mm::destroyObjectThroughCopyClearsJsWrapper()
{
    QQmlEngine engine;
    QV4::ExecutionEngine *v4 = engine.handle();
    QV4::Scope scope(v4);

    QObject parent;
    QObject *child = new QObject(&parent);
    QV4::Scoped<QV4::QObjectWrapper> copy(scope, QV4::QObjectWrapper::wrap(v4, child));
    QVERIFY(copy);

    QQmlData *ddata = QQmlData::get(child);
    QVERIFY(ddata);
    QV4::QObjectWrapper *jsWrapper = ddata->jsWrapper.as<QV4::QObjectWrapper>();
    QVERIFY(jsWrapper);
    QCOMPARE(jsWrapper->d(), copy->d());

    // Not the Value in ddata->jsWrapper, but it holds the same wrapper.
    copy->destroyObject(/*lastCall=*/false);
    QVERIFY(ddata->jsWrapper.isNullOrUndefined());
}

static void startGcAndRunUntil(QV4::ExecutionEngine *v4, QV4::GCState targetState)
{
    QCOMPARE(v4->memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);
    QV4::GCStateMachine *sm = v4->memoryManager->gcStateMachine.get();
    sm->reset();
    v4->memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;
    while (sm->state != targetState) {
        QV4::GCStateInfo &stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
}

static void verifyMembers(QQmlEngine &engine, QObject *leaf)
{
    QCOMPARE(QQmlProperty::read(leaf, "value").toInt(), 42);
    const QJSValue wrapper = engine.newQObject(leaf);
    QVERIFY(wrapper.property("ping").isCallable());
    QCOMPARE(wrapper.property("ping").callWithInstance(wrapper).toInt(), 42);
}

enum class CppOwnershipChangeVia { ExplicitCppOwnership, SetParent };
void tst_qv4mm::keepObjectTakenOverByCppDuringMarking_data()
{
    QTest::addColumn<CppOwnershipChangeVia>("cppOwnershipVia");
    QTest::addRow("setParent") << CppOwnershipChangeVia::SetParent;
    QTest::addRow("setObjectOwnership") << CppOwnershipChangeVia::ExplicitCppOwnership;
}

void tst_qv4mm::keepObjectTakenOverByCppDuringMarking()
{
    QFETCH(CppOwnershipChangeVia, cppOwnershipVia);

    QQmlEngine engine;
    QV4::ExecutionEngine *v4 = engine.handle();
    QQmlComponent component(&engine, testFileUrl("memberLeaf.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    const auto createLeaf = [&](QObject *parent) -> QObject * {
        QObject *leaf = component.create();
        if (!leaf)
            return nullptr;
        QJSEngine::setObjectOwnership(leaf, QJSEngine::JavaScriptOwnership);
        leaf->setParent(parent);
        QV4::QObjectWrapper::ensureWrapper(v4, leaf);
        return leaf;
    };

    QPointer<QObject> referenced = new QObject;
    QJSEngine::setObjectOwnership(referenced, QJSEngine::JavaScriptOwnership);
    QV4::QObjectWrapper::ensureWrapper(v4, referenced);

    QPointer<QObject> child = createLeaf(nullptr);
    QPointer<QObject> grandChild = createLeaf(child);
    QVERIFY(child && grandChild && referenced);
    QVERIFY(QQmlProperty::write(child, "other", QVariant::fromValue<QObject *>(referenced)));

    // Nothing references any of the objects. MarkWeakValues doesn't mark them.
    startGcAndRunUntil(v4, QV4::GCState(QV4::GCState::MarkWeakValues + 1));

    // C++ takes over. This writes nothing into the JS heap.
    QObject holder;
    const auto cleanup = qScopeGuard([&] { delete child; });
    if (cppOwnershipVia == CppOwnershipChangeVia::ExplicitCppOwnership)
        QJSEngine::setObjectOwnership(child, QJSEngine::CppOwnership);
    else
        child->setParent(&holder);

    QVERIFY(v4->memoryManager->tryForceGCCompletion());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    for (QObject *o : { child.get(), grandChild.get() }) {
        QVERIFY(o);
        verifyMembers(engine, o);
        if (QTest::currentTestFailed())
            return;
    }

    QVERIFY(referenced);
    QCOMPARE(qvariant_cast<QObject *>(QQmlProperty::read(child, "other")), referenced.get());
}

enum class RootReachableVia { Wrapper, WrapperAfterCppOwnership, ConstWrapper };
void tst_qv4mm::keepObjectMovedUnderMarkedRoot_data()
{
    QTest::addColumn<RootReachableVia>("rootReachableVia");
    QTest::addRow("wrapper") << RootReachableVia::Wrapper;
    QTest::addRow("wrapper, after C++ ownership") << RootReachableVia::WrapperAfterCppOwnership;
    QTest::addRow("const wrapper") << RootReachableVia::ConstWrapper;
}

// When we mark the wrapper of a parentless object, we mark the wrappers of the descendants it
// has at that moment. An object moved into its tree afterwards has to be kept alive, too.
void tst_qv4mm::keepObjectMovedUnderMarkedRoot()
{
    QFETCH(RootReachableVia, rootReachableVia);

    QQmlEngine engine;
    QV4::ExecutionEngine *v4 = engine.handle();
    QQmlComponent component(&engine, testFileUrl("memberLeaf.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    QPointer<QObject> root = new QObject;
    QPointer<QObject> leaf = component.create();
    QVERIFY(leaf);
    for (QObject *o : { root.get(), leaf.get() })
        QJSEngine::setObjectOwnership(o, QJSEngine::JavaScriptOwnership);
    QV4::QObjectWrapper::ensureWrapper(v4, leaf);

    // Only the root is reachable from JS. Wrappers of the same object mark each other. A root
    // that only has a const wrapper, though, has no wrapper in QQmlData::jsWrapper.
    const QJSValue rootRef = rootReachableVia == RootReachableVia::ConstWrapper
            ? QJSValuePrivate::fromReturnedValue(QV4::QObjectWrapper::wrapConst(v4, root))
            : engine.newQObject(root);
    if (rootReachableVia == RootReachableVia::WrapperAfterCppOwnership)
        QJSEngine::setObjectOwnership(root, QJSEngine::CppOwnership);

    // Marking is done. The root's wrapper has been marked, and its descendants with it.
    startGcAndRunUntil(v4, QV4::GCState::InitCallDestroyObjects);

    leaf->setParent(root);
    if (rootReachableVia == RootReachableVia::WrapperAfterCppOwnership)
        QJSEngine::setObjectOwnership(root, QJSEngine::JavaScriptOwnership);

    QVERIFY(v4->memoryManager->tryForceGCCompletion());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QVERIFY(root);
    const auto cleanup = qScopeGuard([&] { delete root; });
    QVERIFY(leaf);
    verifyMembers(engine, leaf);
}

// Once the GC has decided what to destroy, taking an object over is too late. The object
// was unreachable, and its JavaScript state is lost.
void tst_qv4mm::takeOverAfterDestroyDecision()
{
    QQmlEngine engine;
    QV4::ExecutionEngine *v4 = engine.handle();
    QQmlComponent component(&engine, testFileUrl("memberLeaf.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    QPointer<QObject> floatingParent = component.create();
    QPointer<QObject> child = component.create();
    QVERIFY(floatingParent && child);
    child->setParent(floatingParent);
    for (QObject *o : { floatingParent.get(), child.get() }) {
        QJSEngine::setObjectOwnership(o, QJSEngine::JavaScriptOwnership);
        QV4::QObjectWrapper::ensureWrapper(v4, o);
    }

    // InitCallDestroyObjects has run, but no wrapper has been destroyed yet.
    startGcAndRunUntil(v4, QV4::GCState(QV4::GCState::CallDestroyObjects));

    QObject holder;
    child->setParent(&holder);

    QVERIFY(v4->memoryManager->tryForceGCCompletion());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QVERIFY(!floatingParent);
    QVERIFY(child);
    QCOMPARE(child->parent(), &holder);
    QCOMPARE(QQmlProperty::read(child, "value").toInt(), 0);
}

// MarkPersistentValues marks the persistent values incrementally. Assigning a source persistent
// value to a target whose slot the iterator has already passed has to mark the value. Otherwise,
// if the source is gone before the iterator reaches it, nothing marks the value.
void tst_qv4mm::copyPersistentValueDuringMarking()
{
    QJSEngine engine;
    QV4::ExecutionEngine *v4 = engine.handle();
    QV4::Scope scope(v4);

    // Objects referenced only by persistent values, not by any stack slot.
    const auto newObject = [&](int x) {
        QV4::Scope inner(v4);
        QV4::ScopedObject object(inner, v4->newObject());
        QV4::ScopedString key(inner, v4->newString(u"x"_s));
        object->put(key, QV4::Value::fromInt32(x));
        return object->d();
    };

    // Enough slots to cover multiple slices of marking so we can stop between source and target
    QV4::Heap::Object *object = newObject(42);
    auto source = std::make_unique<QV4::PersistentValue>(v4, QV4::Value::fromHeapObject(object));
    std::vector<QV4::PersistentValue> fillers;
    fillers.reserve(2048);
    for (int i = 0; i < 2048; ++i)
        fillers.emplace_back(v4, QV4::Value::fromInt32(i));
    QV4::Heap::Object *marker = newObject(0);
    QV4::PersistentValue target(v4, QV4::Value::fromHeapObject(marker));

    // Mark persistent values until the iterator has passed the target, but not the source.
    startGcAndRunUntil(v4, QV4::GCState::MarkPersistentValues);
    QV4::GCStateMachine *sm = v4->memoryManager->gcStateMachine.get();
    while (sm->state == QV4::GCState::MarkPersistentValues && !marker->isMarked()) {
        QV4::GCStateInfo &stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QCOMPARE(sm->state, QV4::GCState::MarkPersistentValues);
    QVERIFY(marker->isMarked());
    QVERIFY(!object->isMarked());

    target = *source;
    source.reset();

    QVERIFY(v4->memoryManager->tryForceGCCompletion());

    QVERIFY(object->inUse());
    QV4::ScopedObject targetObject(scope, target.value());
    QVERIFY(targetObject);
    QV4::ScopedString key(scope, v4->newString(u"x"_s));
    QCOMPARE(targetObject->get(key), QV4::Encode(42));
}

void tst_qv4mm::variantAssociationObjectMarksMember()
{
    QJSEngine jsEngine;
    QV4::ExecutionEngine &engine = *jsEngine.handle();

    QV4::Scope scope(&engine);
    QVariantHash assoc;
    assoc[QLatin1String("test")] = 2;
    QV4::ScopedObject o(scope, engine.newObject());
    QV4::Scoped<QV4::VariantAssociationObject> varAssocObject(
            scope,
            QV4::VariantAssociationPrototype::fromQVariantHash(&engine, assoc, o->d(), -1, QV4::Heap::ReferenceObject::NoFlag)
    );
    bool hasProperty = false;
    // ensure that the propertyIndexMapping gets initialized
    QV4::ScopedString test(scope, jsEngine.handle()->newString(QLatin1String("test")));
    varAssocObject->virtualGet(varAssocObject, test->toPropertyKey(), nullptr, &hasProperty);
    QVERIFY(hasProperty);
    gc(engine);
    auto mapping = varAssocObject->d()->propertyIndexMapping;
    QVERIFY(mapping);
    QVERIFY(mapping->inUse());
}

#ifdef QT_BUILD_INTERNAL
void tst_qv4mm::validateIncrementalMarkPhase_data() {
    QTest::addColumn<void>("");
    for (quint8 i = 1; i <= 100; ++i)
        QTest::addRow("Randomized Sample %d", i);
}

void tst_qv4mm::validateIncrementalMarkPhase() {
    QRandomGenerator& generator = *QRandomGenerator::global();

    auto undefined = [](QQmlEngine&) {
        return QJSValue();
    };

    auto null = [](QQmlEngine&) {
        return QJSValue(QJSValue::NullValue);
    };

    auto boolean = [&generator](QQmlEngine& engine) {
        return engine.toScriptValue(generator.bounded(2) == 0);
    };

    auto number = [&generator](QQmlEngine& engine) {
        return engine.toScriptValue(generator.bounded(std::numeric_limits<double>::max()));
    };

    auto qstring = [&generator]() {
        // We don't really care much about the actual content, just
        // that we have randomized objects on the heap that might or
        // might not be hit by the random mutations, thus the naive
        // and limited randomization.
        int length = generator.bounded(1, 10);

        QString new_string(length, 'a');
        std::generate_n(new_string.begin(), length, [&generator](){
            return QChar(generator.bounded('a', 'z'));
        });

        return new_string;
    };

    auto string = [&qstring](QQmlEngine& engine) {
        return engine.toScriptValue(qstring());
    };

    auto symbol = [&qstring](QQmlEngine& engine) {
        return engine.newSymbol(qstring());
    };

    auto regex = [&qstring](QQmlEngine& engine) {
        return engine.toScriptValue(qstring());
    };

    auto date = [&generator](QQmlEngine& engine) {
        return engine.toScriptValue(QTime(
            generator.bounded(24),
            generator.bounded(60),
            generator.bounded(60),
            generator.bounded(1000)
        ));
    };

    auto array = [&generator](QQmlEngine& engine, quint8 max_depth, auto value) {
        int length = generator.bounded(10);
        auto new_array = engine.newArray(length);

        for (int i = 0; i < length; ++i)
            new_array.setProperty(i, value(engine, max_depth - 1, value));

        return new_array;
    };

    auto object = [&qstring, &generator](QQmlEngine& engine, quint8 max_depth, auto value) {
        auto new_object = engine.newObject();

        int max_count = generator.bounded(10);
        for (int i = 0; i < max_count; ++i) {
            auto prop = qstring();
            if (new_object.hasProperty(prop)) continue;
            new_object.setProperty(prop, value(engine, max_depth - 1, value));
        }

        return new_object;
    };

    auto value = [&](QQmlEngine& engine, quint8 max_depth, auto value) {
        bool generate_leaf = max_depth == 0;

        switch (generator.bounded(generate_leaf ? 8 : 10)) {
            case 0: return undefined(engine);
            case 1: return null(engine);
            case 2: return boolean(engine);
            case 3: return number(engine);
            case 4: return string(engine);
            case 5: return symbol(engine);
            case 6: return regex(engine);
            case 7: return date(engine);
            case 8: return array(engine, max_depth, value);
            case 9: return object(engine, max_depth, value);
            default: Q_UNREACHABLE();
        };
    };

    QQmlEngine engine;
    auto handle = engine.handle();
    handle->memoryManager->crossValidateIncrementalGC = true;

    std::vector<QJSValue> values;
    {
        int object_count = generator.bounded(30,100);
        values.reserve(object_count);

        while (object_count > 0) {
            values.emplace_back(value(engine, 5, value));
            --object_count;
        }
    }

    engine.collectGarbage();

    auto state_machine = handle->memoryManager->gcStateMachine.get();
    std::vector<QV4::GCStateMachine::BitmapError> bitmapErrors;
    state_machine->bitmapErrors = &bitmapErrors;

    QCOMPARE(handle->memoryManager->gcBlocked, QV4::MemoryManager::Unblocked);
    state_machine->reset();
    handle->memoryManager->gcBlocked = QV4::MemoryManager::NormalBlocked;
    while (state_machine->state != QV4::GCState::CrossValidateIncrementalMarkPhase) {
        QV4::GCStateInfo& stateInfo = state_machine->stateInfoMap[int(state_machine->state)];
        state_machine->state = stateInfo.execute(state_machine, state_machine->stateData);
    }

    std::vector<QV4::GCStateMachine::BitmapError> block_mutations;
    {
        std::size_t mutations_count = generator.bounded(30);
        block_mutations.reserve(mutations_count);

        std::size_t fuel = 100;

        auto& chunks = handle->memoryManager->blockAllocator.chunks;

        while (mutations_count > 0 && fuel > 0) {
            std::size_t chunk_index = generator.bounded(quint64(chunks.size()));
            QV4::Chunk* chunk = chunks[chunk_index];

            std::size_t bitmap_index = generator.bounded(quint64(QV4::Chunk::EntriesInBitmap));
            auto& bitmap = chunk->blackBitmap[bitmap_index];

            if (bitmap) {
                std::vector<quintptr> object_aligned_masks{};

                quintptr copy = bitmap;
                for (quintptr mask{1}; copy; mask <<= 1) {
                    if (copy & mask) {
                        object_aligned_masks.push_back(mask);
                        copy ^= mask;
                    }
                }

                quintptr choice = object_aligned_masks[generator.bounded(quint64(object_aligned_masks.size()))];

                bitmap ^= choice;

                block_mutations.emplace_back(chunk_index, bitmap_index, std::log2(choice));

                --mutations_count;
            } else {
                --fuel;
            }
        }
    }
    std::sort(block_mutations.begin(), block_mutations.end());

    QCOMPARE(state_machine->state, QV4::GCState::CrossValidateIncrementalMarkPhase);
    QV4::GCStateInfo& stateInfo = state_machine->stateInfoMap[int(state_machine->state)];
    state_machine->state = stateInfo.execute(state_machine, state_machine->stateData);

    QCOMPARE(bitmapErrors.size(), block_mutations.size());

    for (std::size_t i = 0; i < block_mutations.size(); ++i)
        QCOMPARE(bitmapErrors[i], block_mutations[i]);
}
#endif

void tst_qv4mm::trackObjectDoesNotAccessGarbageOnTheStackOnAllocation()
{
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
    QSKIP("Our main visibility tool for this test is an assertion. Thus the test needs assertions to be enabled.");
#endif

    QJSEngine jsengine;
    QV4::ExecutionEngine* engine = jsengine.handle();

    engine->memoryManager->aggressiveGC = true;
    engine->memoryManager->setGCTimeLimit(0);

    *engine->jsStackTop = QV4::Value::fromHeapObject(engine->memoryManager->allocManaged<QV4::String>());

    jsengine.collectGarbage();

    QV4::Scope scope(engine);
    ObjectInCreationGCAnchorList tracker(scope);

    QObject object{};
    tracker.trackObject(engine, &object);
}

void tst_qv4mm::spreadArgumentDoesNotAccessGarbageOnTheStackOnAllocation()
{
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
    QSKIP("Our main visibility tool for this test is an assertion. Thus the test needs assertions to be enabled.");
#endif

    QJSEngine jsengine;
    QV4::ExecutionEngine* engine = jsengine.handle();

    engine->memoryManager->aggressiveGC = true;
    engine->memoryManager->setGCTimeLimit(0);

    QJSValue function = jsengine.evaluate("function foo(){}; foo");
    QV4::Value* function_value = QJSValuePrivate::takeManagedValue(&function);

    QV4::Scope scope(engine);
    QV4::ScopedObject thisobject(scope);
    QV4::ScopedString spread(scope, engine->newString(QString(u"abc")));
    QV4::Value argv[2] = { QV4::Value::emptyValue(), spread };

    {
        QV4::Value value = QV4::Value::fromHeapObject(engine->memoryManager->allocManaged<QV4::String>());
        for (QV4::Value* top = engine->jsStackTop; top < engine->jsStackLimit; ++top)
            *top = value;
    }

    jsengine.collectGarbage();

    QV4::Runtime::CallWithSpread::call(engine, *function_value, thisobject, argv, 1);
}

void tst_qv4mm::scopedConvertToStringFromReturnedValueDoesNotAccessGarbageOnTheStackOnAllocation()
{
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
    QSKIP("Our main visibility tool for this test is an assertion. Thus the test needs assertions to be enabled.");
#endif

    QJSEngine jsengine;
    QV4::ExecutionEngine* engine = jsengine.handle();

    engine->memoryManager->aggressiveGC = true;
    engine->memoryManager->setGCTimeLimit(0);

    *engine->jsStackTop = QV4::Value::fromHeapObject(engine->memoryManager->allocManaged<QV4::String>());

    jsengine.collectGarbage();

    QV4::Scope scope(engine);
    QV4::ScopedString string(scope, QV4::StaticValue::fromDouble(1.24).asReturnedValue(), QV4::ScopedString::Convert);
}

void tst_qv4mm::scopedConvertToObjectFromReturnedValueDoesNotAccessGarbageOnTheStackOnAllocation()
{
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
    QSKIP("Our main visibility tool for this test is an assertion. Thus the test needs assertions to be enabled.");
#endif

    QJSEngine jsengine;
    QV4::ExecutionEngine* engine = jsengine.handle();

    engine->memoryManager->aggressiveGC = true;
    engine->memoryManager->setGCTimeLimit(0);

    *engine->jsStackTop = QV4::Value::fromHeapObject(engine->memoryManager->allocManaged<QV4::String>());

    jsengine.collectGarbage();

    QV4::Scope scope(engine);
    QV4::ScopedObject object(scope, QV4::StaticValue::fromBoolean(true).asReturnedValue(), QV4::ScopedObject::Convert);
}

void tst_qv4mm::scopedConvertToStringFromValueDoesNotAccessGarbageOnTheStackOnAllocation()
{
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
    QSKIP("Our main visibility tool for this test is an assertion. Thus the test needs assertions to be enabled.");
#endif

    QJSEngine jsengine;
    QV4::ExecutionEngine* engine = jsengine.handle();

    engine->memoryManager->aggressiveGC = true;
    engine->memoryManager->setGCTimeLimit(0);

    *engine->jsStackTop = QV4::Value::fromHeapObject(engine->memoryManager->allocManaged<QV4::String>());

    jsengine.collectGarbage();

    QV4::Scope scope(engine);
    QV4::ScopedString string(scope, QV4::StaticValue::fromDouble(1.24).asValue<QV4::Value>(), QV4::ScopedString::Convert);
}


void tst_qv4mm::scopedConvertToObjectFromValueDoesNotAccessGarbageOnTheStackOnAllocation()
{
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
    QSKIP("Our main visibility tool for this test is an assertion. Thus the test needs assertions to be enabled.");
#endif

    QJSEngine jsengine;
    QV4::ExecutionEngine* engine = jsengine.handle();

    engine->memoryManager->aggressiveGC = true;
    engine->memoryManager->setGCTimeLimit(0);

    *engine->jsStackTop = QV4::Value::fromHeapObject(engine->memoryManager->allocManaged<QV4::String>());

    jsengine.collectGarbage();

    QV4::Scope scope(engine);
    QV4::ScopedObject object(scope, QV4::StaticValue::fromBoolean(true).asValue<QV4::Value>(), QV4::ScopedObject::Convert);
}

void tst_qv4mm::dontCrashOnScopedStackFrame()
{
    QJSEngine jsengine;
    QV4::ExecutionEngine *engine = jsengine.handle();

    QV4::Scope scope(engine);
    QV4::ScopedStackFrame frame(scope, engine->rootContext());

    jsengine.collectGarbage();
}

void tst_qv4mm::sweepTriggeringChunkAllocation_data()
{
    QTest::addColumn<bool>("doInitalAlloc");
    QTest::addRow("without_inital")  << true;
    QTest::addRow("with_inital")  << false;
}

QT_BEGIN_NAMESPACE

namespace QV4 {

namespace Heap {

struct AllocatingDestroy : Object {
    void init(bool *wasDestroyed, QV4::PersistentValue *pval) {
        Object::init();
        m_wasDestroyed = wasDestroyed;
        m_pval = pval;
    }
    void destroy() {
        auto v4 = internalClass->engine;
        for (int i = 0; i != 4096; ++i) {
            v4->newArrayObject(100);
        }
        m_pval->set(v4, v4->newString(QLatin1String("foobar"))->asReturnedValue());
        *m_wasDestroyed = true;
        Object::destroy();
    }

    QV4::PersistentValue *m_pval;
    bool *m_wasDestroyed;
};

} // Heap


struct AllocatingDestroy : Object {
    V4_OBJECT2(AllocatingDestroy, Object)
    V4_NEEDS_DESTROY
};

DEFINE_OBJECT_VTABLE(AllocatingDestroy);
}

QT_END_NAMESPACE



void tst_qv4mm::sweepTriggeringChunkAllocation()
{
    QFETCH(bool, doInitalAlloc);
    QJSEngine jsEngine;
    QV4::ExecutionEngine &engine = *jsEngine.handle();
    QV4::PersistentValue pval;


    bool wasDestroyed = false;

    engine.memoryManager->gcBlocked = QV4::MemoryManager::InCriticalSection;
    if (doInitalAlloc) {
        // ensure that we end up with an empty Chunk,
        // so that with a "dead" first chunk which doesn't allocate
        for (int i = 0; i != 1024; ++i) {
            engine.newArrayObject(100);
        }
    }

    engine.memoryManager->allocate<QV4::AllocatingDestroy>(&wasDestroyed, &pval);
    engine.memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
    gc(engine);
    QVERIFY(wasDestroyed);
    QVERIFY(!pval.isEmpty());
    QVERIFY(pval.asManaged()->inUse());
    QCOMPARE(pval.asManaged()->toQStringNoThrow(), QLatin1String("foobar"));

    for (const QV4::BlockAllocator *allocator : {
                 &engine.memoryManager->blockAllocator,
                 &engine.memoryManager->icAllocator }) {
        std::vector<QV4::HeapItem *> freeItems;
        if (QV4::HeapItem *nextFree = allocator->nextFree) {
            // nextFree has to point into some live chunk.
            const auto it = std::find(
                    allocator->chunks.begin(), allocator->chunks.end(), nextFree->chunk());
            QVERIFY(it != allocator->chunks.end());
            freeItems.push_back(nextFree);
        }

        for (int i = 0; i < QV4::BlockAllocator::NumBins; ++i) {
            for (QV4::HeapItem *heapItem = allocator->freeBins[i];
                    heapItem; heapItem = heapItem->freeData.next) {

                // Every free list item has to be part of some live chunk.
                auto it = std::find(
                        allocator->chunks.cbegin(), allocator->chunks.cend(), heapItem->chunk());
                QVERIFY(it != allocator->chunks.cend());
                freeItems.push_back(heapItem);
            }
        }

        // There must not be any duplicate free list items.
        std::sort(freeItems.begin(), freeItems.end());
        const auto it = std::unique(freeItems.begin(), freeItems.end());
        QCOMPARE(it, freeItems.end());
    }
}

QT_BEGIN_NAMESPACE

namespace QV4 {

static std::vector<PersistentValue> allocatedDuringSweep;
static int allocatedInSweptWord = 0;

namespace Heap {

struct AllocateDuringSweep : Object {
    void init() { Object::init(); }

    void destroy()
    {
        /*
            Allocating from destroy() is allowed - see sweepTriggeringChunkAllocation -
            and stock destroy() implementations do it, for instance by way of the
            Component.onDestruction handlers that ~QQmlContextData emits.

            The free lists we allocate from are still the ones the previous sweep built,
            so some of these objects land in the very bitmap word Chunk::sweep() is
            working on. Remember those; they are the interesting ones.
        */
        auto v4 = internalClass->engine;
        const HeapItem *self = reinterpret_cast<const HeapItem *>(this);
        Chunk *chunk = self->chunk();
        const size_t word = size_t(self - chunk->realBase()) / Chunk::Bits;

        for (int i = 0; i < 256; ++i) {
            Heap::Object *o = v4->newObject();
            const HeapItem *item = reinterpret_cast<const HeapItem *>(o);
            if (item->chunk() != chunk
                    || size_t(item - chunk->realBase()) / Chunk::Bits != word) {
                continue;
            }

            ++allocatedInSweptWord;
            allocatedDuringSweep.emplace_back(v4, Value::fromHeapObject(o));
        }

        Object::destroy();
    }
};

} // namespace Heap

struct AllocateDuringSweep : Object {
    V4_OBJECT2(AllocateDuringSweep, Object)
    V4_NEEDS_DESTROY
};

DEFINE_OBJECT_VTABLE(AllocateDuringSweep);

namespace Heap {

// Small enough to be served from a single orphaned slot.
struct OneSlot : Object {
    void init() { Object::init(); }
};

} // namespace Heap

struct OneSlot : Object {
    V4_OBJECT2(OneSlot, Object)
    enum { NInlineProperties = 0 };
};

DEFINE_OBJECT_VTABLE(OneSlot);

} // namespace QV4

QT_END_NAMESPACE

void tst_qv4mm::allocationDuringSweepKeepsAllItsSlots()
{
    QJSEngine jsEngine;
    QV4::ExecutionEngine &engine = *jsEngine.handle();
    QV4::MemoryManager *mm = engine.memoryManager;

    // Leave holes all over the heap, so that the allocations the sweep triggers below
    // are served from free list entries rather than from a fresh chunk.
    std::vector<QV4::PersistentValue> keepAlive;
    mm->gcBlocked = QV4::MemoryManager::InCriticalSection;
    for (int i = 0; i < 2048; ++i) {
        QV4::Heap::Object *o = engine.newObject();
        if (i % 2)
            keepAlive.emplace_back(&engine, QV4::Value::fromHeapObject(o));
    }
    mm->gcBlocked = QV4::MemoryManager::Unblocked;
    gc(engine);

    QV4::allocatedDuringSweep.clear();
    QV4::allocatedInSweptWord = 0;

    mm->allocate<QV4::AllocateDuringSweep>();
    gc(engine);

    // The scenario has to actually occur, otherwise the test proves nothing.
    QVERIFY(QV4::allocatedInSweptWord > 0);

    // Rooting the new objects in a PersistentValue works: PersistentValue::set runs a
    // write barrier, the objects are marked, and Chunk::sweep() keeps the object bits
    // of everything that is black.
    int stillAllocated = 0;
    for (const QV4::PersistentValue &value : std::as_const(QV4::allocatedDuringSweep)) {
        const QV4::HeapItem *item
                = reinterpret_cast<const QV4::HeapItem *>(value.asManaged()->heapObject());
        QV4::Chunk *chunk = item->chunk();
        if (QV4::Chunk::testBit(chunk->objectBitmap, item - chunk->realBase()))
            ++stillAllocated;
    }
    QCOMPARE(stillAllocated, QV4::allocatedInSweptWord);

    /*
        Their extends bits have to survive too. Chunk::sweep() clears the object and
        extends bits of a whole 64 slot word once that word's destructors have run, and
        it must clear exactly the bits it decided to free - not assign the words from
        values it captured beforehand, which would drop whatever setAllocatedSlots() set
        in the meantime. Otherwise sortIntoBins(), which derives the free lists from
        objectBitmap | extendsBitmap, treats the tail slots of these live objects as
        free.
    */
    int freeSlotsInsideLiveObjects = 0;
    for (const QV4::PersistentValue &value : std::as_const(QV4::allocatedDuringSweep)) {
        const QV4::HeapItem *owner
                = reinterpret_cast<const QV4::HeapItem *>(value.asManaged()->heapObject());
        const size_t nValues = value.asManaged()->vtable()->nInlineProperties
                + value.asManaged()->vtable()->inlinePropertyOffset;
        const size_t nSlots = nValues * sizeof(QV4::Value) / QV4::Chunk::SlotSize;

        for (int bin = 0; bin < QV4::BlockAllocator::NumBins; ++bin) {
            for (const QV4::HeapItem *item = mm->blockAllocator.freeBins[bin]; item;
                 item = item->freeData.next) {
                if (item > owner && item < owner + nSlots)
                    ++freeSlotsInsideLiveObjects;
            }
        }
    }

    QCOMPARE(freeSlotsInsideLiveObjects, 0);

    // Which is not merely a bookkeeping problem: a request small enough to be served
    // from one of those slots gets handed a piece of a live object.
    int allocatedInsideLiveObject = 0;
    mm->gcBlocked = QV4::MemoryManager::InCriticalSection;
    for (int i = 0; i < 512; ++i) {
        const QV4::HeapItem *item = reinterpret_cast<const QV4::HeapItem *>(
                mm->allocate<QV4::OneSlot>());
        for (const QV4::PersistentValue &value : std::as_const(QV4::allocatedDuringSweep)) {
            const QV4::HeapItem *owner
                    = reinterpret_cast<const QV4::HeapItem *>(value.asManaged()->heapObject());
            const size_t nValues = value.asManaged()->vtable()->nInlineProperties
                    + value.asManaged()->vtable()->inlinePropertyOffset;
            const size_t nSlots = nValues * sizeof(QV4::Value) / QV4::Chunk::SlotSize;
            if (item > owner && item < owner + nSlots)
                ++allocatedInsideLiveObject;
        }
    }
    mm->gcBlocked = QV4::MemoryManager::Unblocked;
    QCOMPARE(allocatedInsideLiveObject, 0);

    QV4::allocatedDuringSweep.clear();
}

void tst_qv4mm::partitionGrowingContainer()
{
    std::vector<int> prePopulated;
    std::vector<int> growing;
    std::vector<int> extraEntries;

    for (int i = 0; i < 256; ++i) {
        growing.push_back((i * 37) % 512);
        extraEntries.push_back((i * 41) % 512);
    }

    prePopulated = growing;
    prePopulated.insert(prePopulated.end(), extraEntries.begin(), extraEntries.end());

    std::size_t predicateCallsPrePopulated = 0;
    const auto it = std::partition(prePopulated.begin(), prePopulated.end(), [&](int entry) {
        ++predicateCallsPrePopulated;
        return entry < 256;
    });

    std::size_t predicateCallsGrowing = 0;
    const std::size_t j = QV4::partition(growing, [&](const std::size_t index) {
        ++predicateCallsGrowing;
        if (index < extraEntries.size())
            growing.push_back(extraEntries[index]);
        return growing[index] < 256;
    });

    // We've iterated every entry exactly once, thereby adding each extraEntry exactly once.
    // Now the sizes of the two vectors are the same.
    QCOMPARE(predicateCallsGrowing, growing.size());
    QCOMPARE(predicateCallsPrePopulated, prePopulated.size());
    QCOMPARE(growing.size(), prePopulated.size());

    // Since both vectors have the same entries, the partitioning point is at the same place.
    QCOMPARE(j, it - prePopulated.begin());

    // The entries before the partition point fulfill the predicate
    for (std::size_t index = 0; index < j; ++index) {
        QVERIFY(growing[index] < 256);
        QVERIFY(prePopulated[index] < 256);
    }

    // The entries after the partition point don't fulfill the predicate
    for (std::size_t index = j; index < growing.size(); ++index) {
        QVERIFY(growing[index] >= 256);
        QVERIFY(prePopulated[index] >= 256);
    }
}

void tst_qv4mm::findObjectsForCompilationUnit_data()
{
    QTest::addColumn<QString>("component1File");
    QTest::addColumn<QString>("component2File");
    QTest::addColumn<int>("component1InstanceCount");
    QTest::addColumn<int>("component2InstanceCount");
    QTest::addColumn<int>("expectedUnit1ObjectCount");
    QTest::addColumn<int>("expectedUnit2ObjectCount");
    QTest::addColumn<bool>("component2HasChildObject");
    QTest::addColumn<bool>("component2InheritsComponent1");

    QTest::newRow("single_instance_each")
            << "recordTest1.qml"
            << "recordTest2.qml"
            << 1      // component1InstanceCount
            << 1      // component2InstanceCount
            << 1      // expectedUnit1ObjectCount
            << 2      // expectedUnit2ObjectCount (includes child)
            << true   // component2HasChildObject
            << false; // component2InheritsComponent1

    QTest::newRow("multiple_instances")
            << "recordTest1.qml"
            << "recordTest2.qml"
            << 3      // component1InstanceCount
            << 2      // component2InstanceCount
            << 3      // expectedUnit1ObjectCount
            << 4      // expectedUnit2ObjectCount (includes children)
            << true   // component2HasChildObject
            << false; // component2InheritsComponent1

    QTest::newRow("derived_type_found_via_base_compilation_unit")
            << "RecordTestBase.qml" // base type
            << "recordTest3.qml"    // derived type
            << 1     // component1InstanceCount (base type)
            << 2     // component2InstanceCount (derived type)
            << 3     // expectedUnit1ObjectCount (1 base + 2 derived, all have base's compilation unit)
            << 2     // expectedUnit2ObjectCount (only the 2 derived instances)
            << false // component2HasChildObject
            << true; // component2InheritsComponent1

    QTest::newRow("base_type_found_via_derived_compilation_unit")
            << "RecordTestBase.qml" // base type
            << "recordTest4.qml"    // derived type
            << 1      // component1InstanceCount (base type)
            << 2      // component2InstanceCount (QtObject with base type as child)
            << 3      // expectedUnit1ObjectCount (1 base + 2 children, all have base's compilation unit)
            << 4      // expectedUnit2ObjectCount (2 QtObject and 2 children)
            << true   // component2HasChildObject
            << false; // component2InheritsComponent1

    QTest::newRow("non_vme_child_found_via_compilation_unit")
            << "recordTest1.qml"
            << "recordTestNonVme.qml"
            << 1      // component1InstanceCount
            << 1      // component2InstanceCount
            << 1      // expectedUnit1ObjectCount
            << 2      // expectedUnit2ObjectCount (root + non-VME child)
            << true   // component2HasChildObject
            << false; // component2InheritsComponent1

    QTest::newRow("grouped_child_without_compilation_unit")
            << "recordTest1.qml"
            << "recordTestGroupedNoUnit.qml"
            << 1      // component1InstanceCount
            << 1      // component2InstanceCount
            << 1      // expectedUnit1ObjectCount
            << 3      // expectedUnit2ObjectCount (root + grouped child + Binding)
            << true   // component2HasChildObject
            << false; // component2InheritsComponent1
}

void tst_qv4mm::findObjectsForCompilationUnit()
{
    QFETCH(QString, component1File);
    QFETCH(QString, component2File);
    QFETCH(int, component1InstanceCount);
    QFETCH(int, component2InstanceCount);
    QFETCH(int, expectedUnit1ObjectCount);
    QFETCH(int, expectedUnit2ObjectCount);
    QFETCH(bool, component2HasChildObject);
    QFETCH(bool, component2InheritsComponent1);

    QQmlEngine engine;
    QQmlComponent component1(&engine, testFileUrl(component1File));
    QQmlComponent component2(&engine, testFileUrl(component2File));

    std::vector<std::unique_ptr<QObject>> component1Objects;
    for (int i = 0; i < component1InstanceCount; ++i) {
        std::unique_ptr<QObject> obj(component1.create());
        QVERIFY(obj);
        component1Objects.push_back(std::move(obj));
    }

    std::vector<std::unique_ptr<QObject>> component2Objects;
    for (int i = 0; i < component2InstanceCount; ++i) {
        std::unique_ptr<QObject> obj(component2.create());
        QVERIFY(obj);
        component2Objects.push_back(std::move(obj));
    }

    QQmlData *ddata1 = QQmlData::get(component1Objects.front().get());
    QVERIFY(ddata1);
    QVERIFY(ddata1->compilationUnit);
    const QQmlRefPointer<QV4::CompiledData::CompilationUnit> unit1
            = ddata1->compilationUnit->baseCompilationUnit();

    QQmlData *ddata2 = QQmlData::get(component2Objects.front().get());
    QVERIFY(ddata2);
    QVERIFY(ddata2->compilationUnit);
    const QQmlRefPointer<QV4::CompiledData::CompilationUnit> unit2
            = ddata2->compilationUnit->baseCompilationUnit();

    QCOMPARE_NE(unit1, unit2);

    const auto contains = [](const std::vector<QObject *> &container, QObject *o) {
        return std::find(container.begin(), container.end(), o) != container.end();
    };

    QV4::ExecutionEngine *v4 = engine.handle();
    const std::vector<QObject *> recorded1
            = v4->memoryManager->findObjectsForCompilationUnits({unit1});

    QCOMPARE(recorded1.size(), expectedUnit1ObjectCount);
    for (const auto &obj : component1Objects)
        QVERIFY(contains(recorded1, obj.get()));
    for (const auto &obj : component2Objects)
        QCOMPARE(contains(recorded1, obj.get()), component2InheritsComponent1);

    const std::vector<QObject *> recorded2
            = v4->memoryManager->findObjectsForCompilationUnits({unit2});

    QCOMPARE(recorded2.size(), expectedUnit2ObjectCount);
    for (const auto &obj : component2Objects)
        QVERIFY(contains(recorded2, obj.get()));
    for (const auto &obj : component1Objects)
        QVERIFY(!contains(recorded2, obj.get()));

    if (component2HasChildObject) {
        QObject *child = component2Objects.front()->property("child").value<QObject *>();
        QVERIFY(child);
        QVERIFY(contains(recorded2, child));
    }
}

void tst_qv4mm::transitionWithExpiredDeadline()
{
    QV4::ExecutionEngine engine;
    auto *mm = engine.memoryManager;
    auto *sm = mm->gcStateMachine.get();

    for (int i = 0; i < 1000; ++i) {
        if (sm->state != QV4::GCState::Invalid) {
            sm->timeLimit = std::chrono::microseconds(0);
            while (sm->state != QV4::GCState::Invalid)
                sm->transition();
        }
        mm->m_markStack.reset();
        mm->gcBlocked = QV4::MemoryManager::NormalBlocked;
        sm->reset();

        QCOMPARE(sm->state, QV4::GCState::MarkStart);
        QVERIFY(!mm->m_markStack);

        // Minimal timeLimit to maximize chance of deadline expiring before first check.
        sm->timeLimit = std::chrono::microseconds(1);
        sm->transition();

        // At least one step must have executed. That creates the mark stack.
        QVERIFY(mm->m_markStack);
    }
}

void tst_qv4mm::redrainDuringSweepWhenRunningToCompletion()
{
    // When running GC to completion (timeLimit == 0), the markStack should be
    // drained before each state (via redrainDuringSweep).

    QV4::ExecutionEngine engine;
    auto *mm = engine.memoryManager;
    auto *sm = mm->gcStateMachine.get();

    QV4::Scope scope(&engine);

    // Run GC up to HandleQObjectWrappers (after InitCallDestroyObjects)
    mm->gcBlocked = QV4::MemoryManager::NormalBlocked;
    sm->reset();
    while (sm->state != QV4::GCState::Invalid
           && sm->state < QV4::GCState::HandleQObjectWrappers) {
        QV4::GCStateInfo &stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
    QCOMPARE(sm->state, QV4::GCState::HandleQObjectWrappers);
    QVERIFY(mm->m_markStack);

    QV4::ScopedObject referenced(scope, engine.newObject());
    QVERIFY(!referenced->heapObject()->isMarked());

    sm->timeLimit = std::chrono::microseconds(0);
    sm->transition();

    QCOMPARE(sm->state, QV4::GCState::Invalid);
    mm->gcBlocked = QV4::MemoryManager::Unblocked;

    // The referenced object has to survive the GC completion because it's on the stack.
    QVERIFY(referenced->heapObject()->inUse());
}

struct EngineShutdownState
{
    int destroyCount = 0;
};

using EngineShutdownFunction = std::function<void(EngineShutdownState *)>;

QT_BEGIN_NAMESPACE

namespace QV4 {

namespace Heap {

struct ShutdownProbe : Object {
    void init(EngineShutdownState *state) {
        Object::init();
        m_state = state;
    }
    void destroy() {
        // A nested sweep destroys us a second time. Don't trigger again then, or we
        // recurse until the stack is exhausted.
        if (m_state->destroyCount++ == 0) {
            ExecutionEngine *v4 = internalClass->engine;
            MemoryManager *mm = v4->memoryManager;

            // Model a destruction handler that holds unmanaged memory and runs code in a
            // critical section, the way Component.onDestruction reaches
            // ExecutableCompilationUnit::populate().
            mm->changeUnmanagedHeapSizeUsage(qptrdiff(2 * mm->unmanagedHeapSizeGCLimit));
            GCCriticalSection criticalSection(v4);
        }
        Object::destroy();
    }

    EngineShutdownState *m_state;
};

} // Heap

struct ShutdownProbe : Object {
    V4_OBJECT2(ShutdownProbe, Object)
    V4_NEEDS_DESTROY
};

DEFINE_OBJECT_VTABLE(ShutdownProbe);
}

QT_END_NAMESPACE

void tst_qv4mm::destroyOnEngineShutdown_data()
{
    QTest::addColumn<EngineShutdownFunction>("createAndShutDownEngine");

    QTest::addRow("QJSEngine") << EngineShutdownFunction{ [](EngineShutdownState *state) {
        QJSEngine jsEngine;
        QV4::ExecutionEngine *engine = jsEngine.handle();
        QV4::PersistentValue keepAlive;
        keepAlive.set(
                engine,
                engine->memoryManager->allocate<QV4::ShutdownProbe>(state)->asReturnedValue());
    } };

    QTest::addRow("ExecutionEngine") << EngineShutdownFunction{ [](EngineShutdownState *state) {
        QV4::ExecutionEngine engine;
        QV4::PersistentValue keepAlive;
        keepAlive.set(&engine,
                      engine.memoryManager->allocate<QV4::ShutdownProbe>(state)->asReturnedValue());
    } };
}

void tst_qv4mm::destroyOnEngineShutdown()
{
    QFETCH(EngineShutdownFunction, createAndShutDownEngine);

    // The final sweep in ~MemoryManager runs destruction handlers on an engine that has
    // already deleted its identifier table and its persistent values. A gc started from
    // such a handler marks through that freed state and sweeps the very objects the final
    // sweep is in the middle of freeing, destroying them twice.
    EngineShutdownState state;
    createAndShutDownEngine(&state);
    QCOMPARE(state.destroyCount, 1);
}

static QV4::Heap::Base *trackedGeneratorLocal = nullptr;

static QV4::ReturnedValue method_track_generator_local(const QV4::FunctionObject *,
                                                       const QV4::Value *, const QV4::Value *argv,
                                                       int argc)
{
    Q_ASSERT(argc == 1);
    trackedGeneratorLocal = argv[0].heapObject();
    return argv[0].asReturnedValue();
}

static void runGcUntil(QV4::GCStateMachine *sm, QV4::GCState target)
{
    while (sm->state != target) {
        QV4::GCStateInfo &stateInfo = sm->stateInfoMap[int(sm->state)];
        sm->state = stateInfo.execute(sm, sm->stateData);
    }
}

static QV4::ReturnedValue method_finish_gc(const QV4::FunctionObject *f, const QV4::Value *,
                                           const QV4::Value *, int)
{
    runGcUntil(f->engine()->memoryManager->gcStateMachine.get(), QV4::GCState::Invalid);
    return QV4::Encode::undefined();
}

void tst_qv4mm::generatorFrameMarking_data()
{
    QTest::addColumn<QString>("duringGc");

    // The generator stores a fresh string in a local and yields after the generator's
    // frame has already been marked.
    QTest::addRow("suspended") << u"suspended.next()"_s;

    // The gc completes while the generator is still executing.
    QTest::addRow("executing") << u"executing.next()"_s;
}

void tst_qv4mm::generatorFrameMarking()
{
    QFETCH(QString, duringGc);

    QJSEngine jsEngine;
    QV4::ExecutionEngine *v4 = jsEngine.handle();
    v4->globalObject->defineDefaultProperty(u"__track"_s, method_track_generator_local);
    v4->globalObject->defineDefaultProperty(u"__finishGc"_s, method_finish_gc);

    jsEngine.evaluate(uR"(
        function* suspendedGenerator() {
            for (;;) {
                const s = __track("x".repeat(64) + Math.random());
                yield;
                s.length;
            }
        }
        var suspended = suspendedGenerator();
        suspended.next();

        function* executingGenerator() {
            const s = __track("x".repeat(64) + Math.random());
            __finishGc();
            yield;
            s.length;
        }
        var executing = executingGenerator();
    )"_s);

    auto *sm = v4->memoryManager->gcStateMachine.get();
    sm->reset();
    v4->memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
    runGcUntil(sm, QV4::GCState::MarkReady);

    trackedGeneratorLocal = nullptr;
    jsEngine.evaluate(duringGc);
    QVERIFY(trackedGeneratorLocal);

    runGcUntil(sm, QV4::GCState::Invalid);
    QVERIFY(trackedGeneratorLocal->inUse());
}

void tst_qv4mm::jittedSetLookupDoesNotLeaveGarbageOnJSStack()
{
    QQmlEngine engine;
    // Run a GC on every allocation
    engine.handle()->memoryManager->aggressiveGC = true;

    qmlRegisterType<IntListBackend>("Test", 1, 0, "IntListBackend");

    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQml
        import Test
        QtObject {
            id: root
            property var map: ({})
            property IntListBackend backend: IntListBackend {}
            function update() {
                root.map = {};
                for (const id of backend.ids()) {
                    root.map[id] = () => id;
                }
            }
        }
    )", QUrl());
    std::unique_ptr<QObject> root(component.create());
    QVERIFY2(root, qPrintable(component.errorString()));

    // Call often enough for update() to get baseline-JIT-compiled (threshold is 3)
    for (int i = 0; i < 100; ++i)
        QMetaObject::invokeMethod(root.get(), "update");
    // should not crassh
}

void tst_qv4mm::defaultDerivedConstructorDuringGc_data()
{
    QTest::addColumn<QString>("source");
    QTest::addRow("base finishes gc") << uR"(
        class Base { constructor() { __finishGc(); } }
        class Derived extends Base {}
        new Derived();
    )"_s;
    QTest::addRow("two levels") << uR"(
        class Base { constructor() { __finishGc(); } }
        class Middle extends Base {}
        class Derived extends Middle {}
        new Derived();
    )"_s;
    QTest::addRow("inside generator") << uR"(
        class Base { constructor() { __finishGc(); } }
        class Derived extends Base {}
        function* g() { const d = new Derived(); yield d; }
        g().next();
    )"_s;
}

void tst_qv4mm::defaultDerivedConstructorDuringGc()
{
    QFETCH(QString, source);

    QJSEngine jsEngine;
    QV4::ExecutionEngine *v4 = jsEngine.handle();
    v4->globalObject->defineDefaultProperty(u"__finishGc"_s, method_finish_gc);

    auto *sm = v4->memoryManager->gcStateMachine.get();
    sm->reset();
    v4->memoryManager->gcBlocked = QV4::MemoryManager::Unblocked;
    runGcUntil(sm, QV4::GCState::MarkReady);

    const QJSValue result = jsEngine.evaluate(source);
    QVERIFY2(!result.isError(), qPrintable(result.toString()));
}

void tst_qv4mm::weakCollectionsDropDeadKeys_data()
{
    QTest::addColumn<QString>("source");
    QTest::addColumn<bool>("isMap");

    QTest::addRow("WeakMap") << uR"(
        (function() {
            new WeakMap().set({}, 1);
            const live = new WeakMap();
            live.set({}, 2);
            return live;
        })()
    )"_s << true;
    QTest::addRow("WeakSet") << uR"(
        (function() {
            new WeakSet().add({});
            const live = new WeakSet();
            live.add({});
            return live;
        })()
    )"_s << false;
    QTest::addRow("WeakMap subclass") << uR"(
        (function() {
            class Derived extends WeakMap {}
            new Derived().set({}, 1);
            const live = new Derived();
            live.set({}, 2);
            return live;
        })()
    )"_s << true;
    QTest::addRow("WeakSet subclass") << uR"(
        (function() {
            class Derived extends WeakSet {}
            new Derived().add({});
            const live = new Derived();
            live.add({});
            return live;
        })()
    )"_s << false;
}

template <typename Collection>
static bool registryContains(Collection *list, Collection *needle, Collection *Collection::*next)
{
    bool found = false;
    for (Collection *entry = list; entry; entry = entry->*next) {
        if (!entry->inUse())
            return false;
        if (entry == needle)
            found = true;
    }
    return found;
}

template <typename Collection>
static bool registryInUse(Collection *list, Collection *Collection::*next)
{
    for (Collection *entry = list; entry; entry = entry->*next) {
        if (!entry->inUse())
            return false;
    }
    return true;
}

void tst_qv4mm::weakCollectionsDropDeadKeys()
{
    QFETCH(QString, source);
    QFETCH(bool, isMap);

    QJSEngine jsEngine;
    QV4::ExecutionEngine *v4 = jsEngine.handle();
    QV4::MemoryManager *mm = v4->memoryManager;

    const QJSValue collection = jsEngine.evaluate(source);
    QVERIFY2(!collection.isError(), qPrintable(collection.toString()));

    QV4::Scope scope(v4);
    const QV4::ScopedValue value(scope, QJSValuePrivate::asReturnedValue(&collection));
    QV4::Heap::Base *heapObject = value->heapObject();
    QVERIFY(heapObject);

    const auto isRegistered = [&]() {
        if (isMap) {
            auto *map = static_cast<QV4::Heap::MapObject *>(heapObject);
            return map->isWeakMap
                    && registryContains(mm->weakMaps, map, &QV4::Heap::MapObject::nextWeakMap);
        }
        auto *set = static_cast<QV4::Heap::SetObject *>(heapObject);
        return set->isWeakSet
                && registryContains(mm->weakSets, set, &QV4::Heap::SetObject::nextWeakSet);
    };

    QVERIFY(isRegistered());

#ifdef QT_BUILD_INTERNAL
    const auto liveKeys = [&]() -> uint {
        return isMap ? static_cast<QV4::Heap::MapObject *>(heapObject)->esTable->size()
                     : static_cast<QV4::Heap::SetObject *>(heapObject)->esTable->size();
    };
    QCOMPARE(liveKeys(), 1u);
#endif

    gc(*v4);
    QVERIFY(isRegistered());
#ifdef QT_BUILD_INTERNAL
    QCOMPARE(liveKeys(), 0u);
#endif

    gc(*v4);
    QVERIFY(isRegistered());
}

void tst_qv4mm::weakCollectionCreatedAfterPruning_data()
{
    QTest::addColumn<QString>("source");
    QTest::addColumn<QV4::GCState>("state");

    const QString weakMap = u"(function() { new WeakMap(); })()"_s;
    const QString weakSet = u"(function() { new WeakSet(); })()"_s;

    QTest::addRow("WeakMap before sweep") << weakMap << QV4::GCState::HandleQObjectWrappers;
    QTest::addRow("WeakSet before sweep") << weakSet << QV4::GCState::HandleQObjectWrappers;

    QTest::addRow("WeakMap between prunings") << weakMap << QV4::GCState::FreeWeakSets;
}

void tst_qv4mm::weakCollectionCreatedAfterPruning()
{
    QFETCH(QString, source);
    QFETCH(QV4::GCState, state);

    QJSEngine jsEngine;
    QV4::ExecutionEngine *v4 = jsEngine.handle();
    QV4::MemoryManager *mm = v4->memoryManager;

    auto *sm = mm->gcStateMachine.get();
    sm->reset();
    mm->gcBlocked = QV4::MemoryManager::Unblocked;
    runGcUntil(sm, state);

    const QJSValue result = jsEngine.evaluate(source);
    QVERIFY2(!result.isError(), qPrintable(result.toString()));

    runGcUntil(sm, QV4::GCState::Invalid);
    QVERIFY(registryInUse(mm->weakMaps, &QV4::Heap::MapObject::nextWeakMap));
    QVERIFY(registryInUse(mm->weakSets, &QV4::Heap::SetObject::nextWeakSet));

    gc(*v4);
    QCOMPARE(mm->weakMaps, nullptr);
    QCOMPARE(mm->weakSets, nullptr);
}

void tst_qv4mm::mapValueSetAfterMarking_data()
{
    QTest::addColumn<QString>("ctor");
    QTest::addRow("Map") << u"Map"_s;
    QTest::addRow("WeakMap") << u"WeakMap"_s;
}

void tst_qv4mm::mapValueSetAfterMarking()
{
    QFETCH(QString, ctor);

    QJSEngine jsEngine;
    QV4::ExecutionEngine *v4 = jsEngine.handle();
    QV4::MemoryManager *mm = v4->memoryManager;

    QJSValue result =
            jsEngine.evaluate(u"var key = {}; var map = new %1(); map.set(key, null);"_s.arg(ctor));
    QVERIFY2(!result.isError(), qPrintable(result.toString()));

    auto *sm = mm->gcStateMachine.get();
    sm->reset();
    mm->gcBlocked = QV4::MemoryManager::Unblocked;
    // Marking is done: key and map are marked and map's entries have been visited.
    runGcUntil(sm, QV4::GCState::InitCallDestroyObjects);

    // The new value is referenced only from the map's table once this returns.
    result = jsEngine.evaluate(u"map.set(key, { answer: 42 })"_s);
    QVERIFY2(!result.isError(), qPrintable(result.toString()));

    QVERIFY(mm->tryForceGCCompletion());

    const QJSValue value = jsEngine.evaluate(u"map.get(key)"_s);
    QV4::Scope scope(v4);
    const QV4::ScopedValue v(scope, QJSValuePrivate::asReturnedValue(&value));
    QV4::Heap::Base *heapObject = v->heapObject();
    QVERIFY(heapObject);
    QVERIFY2(heapObject->inUse(), "map value was swept although the map still holds it");
}

QTEST_MAIN(tst_qv4mm)

#include "tst_qv4mm.moc"
