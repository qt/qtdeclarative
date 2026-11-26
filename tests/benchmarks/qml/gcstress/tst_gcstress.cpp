// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include "adopter.h"

#include <private/qv4mm_p.h>

#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/private/qv4engine_p.h>
#include <QtQml/private/qv4mm_p.h>

#include <QtQuickTestUtils/private/qmlutils_p.h>

#include <QtCore/qcoreapplication.h>

#include <QtTest/qtest.h>

#include <memory>

using namespace Qt::StringLiterals;

class tst_gcstress : public QQmlDataTest
{
    Q_OBJECT

public:
    tst_gcstress() : QQmlDataTest(QT_QMLTEST_DATADIR) { }

private slots:
    void reparentDuringIncrementalGC_data();
    void reparentDuringIncrementalGC();
};

void tst_gcstress::reparentDuringIncrementalGC_data()
{
    QTest::addColumn<int>("poolSize");
    QTest::addColumn<int>("treeDepth");
    QTest::addColumn<int>("treeFanout");
    QTest::addColumn<int>("garbagePerStep");
    QTest::addColumn<int>("adoptionsPerStep");
    QTest::addColumn<int>("dropsPerStep");
    QTest::addColumn<int>("ticks");

    QTest::newRow("single children") << 10'000 << 1 << 1 << 20'000 << 50 << 0 << 1'250;
    QTest::newRow("deep trees") << 40 << 8 << 2 << 20'000 << 1 << 1 << 1'250;
}

void tst_gcstress::reparentDuringIncrementalGC()
{
    QFETCH(int, poolSize);
    QFETCH(int, treeDepth);
    QFETCH(int, treeFanout);
    QFETCH(int, garbagePerStep);
    QFETCH(int, adoptionsPerStep);
    QFETCH(int, dropsPerStep);
    QFETCH(int, ticks);

    QQmlEngine engine;
    Adopter adopter;
    QQmlComponent component(&engine, testFileUrl("reparentDuringGc.qml"));
    std::unique_ptr<QObject> root(component.createWithInitialProperties(
            { { u"adopter"_s, QVariant::fromValue<QObject *>(&adopter) },
              { u"poolSize"_s, poolSize },
              { u"treeDepth"_s, treeDepth },
              { u"treeFanout"_s, treeFanout },
              { u"garbagePerStep"_s, garbagePerStep },
              { u"adoptionsPerStep"_s, adoptionsPerStep },
              { u"dropsPerStep"_s, dropsPerStep } }));
    QVERIFY2(root, qPrintable(component.errorString()));

    engine.collectGarbage();
    auto *sm = engine.handle()->memoryManager->gcStateMachine.get();
    sm->collectTimings = true;

    constexpr int ticksPerCleanup = 10;
    for (int tick = 1; tick <= ticks; ++tick) {
        QMetaObject::invokeMethod(root.get(), "step");

        // Run GC slice
        QCoreApplication::processEvents();

        // Periodically drop the adopted children, so that the C++-owned tree doesn't keep growing.
        if (tick % ticksPerCleanup == 0) {
            const QObjectList adopted = adopter.holder.children();
            qDeleteAll(adopted);
        }
    }

    // Let the last cycle finish in slices so that every timed cycle is complete.
    while (sm->inProgress())
        QCoreApplication::processEvents();

    const auto cycles = sm->executionTiming[QV4::GCState::MarkStart].count;
    qDebug().noquote() << cycles << "GC cycles";
    if (cycles == 0)
        return;

    const auto gcStateMetaEnum = QMetaEnum::fromType<QV4::GCState>();
    for (auto i = 0; i < QV4::GCState::Count; ++i) {
        const auto [sum, count] = sm->executionTiming[i];
        if (count == 0)
            continue;
        qDebug().noquote().nospace()
                << gcStateMetaEnum.valueToKey(i) << ": " << sum / cycles << "us per cycle";
    }
}

QTEST_GUILESS_MAIN(tst_gcstress)

#include "tst_gcstress.moc"
