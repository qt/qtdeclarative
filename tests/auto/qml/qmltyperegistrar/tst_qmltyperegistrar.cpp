// Copyright (C) 2021 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include "tst_qmltyperegistrar.h"

#include "UnregisteredTypes/uncreatable.h"
#include "hppheader.hpp"
#include "tst_qmltyperegistrar_namespaced_tst_qmltyperegistrar_namespaced_module.h"

#include <QtTest/qtest.h>

#include <QtQmlTypeRegistrar/private/qqmltyperegistrarutils_p.h>

#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/qqmlprivate.h>
#include <QtQml/qtqmlglobal.h>
#include <QtQml/private/qtqmlglobal_p.h>

#include <QtCore/qcoreapplication.h>
#include <QtCore/qdir.h>
#include <QtCore/qfile.h>
#include <QtCore/qlibraryinfo.h>
#include <QtCore/qprocess.h>
#include <QtCore/qtemporarydir.h>

void tst_qmltyperegistrar::initTestCase()
{
    Q_ASSERT(QCoreApplication::instance());
    QFile file(QCoreApplication::applicationDirPath() + "/tst_qmltyperegistrar.qmltypes");
    QVERIFY(file.open(QIODevice::ReadOnly));
    qmltypesData = file.readAll();
    QVERIFY(file.atEnd());
    QCOMPARE(file.error(), QFile::NoError);

    m_qmljsrootgenPath = QLibraryInfo::path(QLibraryInfo::LibraryExecutablesPath)
            + QLatin1String("/qmljsrootgen");

#ifdef Q_OS_WIN
    m_qmljsrootgenPath += QLatin1String(".exe");
#endif

#ifdef QT_QMLJSROOTGEN_PRESENT
    if (!QFileInfo(m_qmljsrootgenPath).exists()) {
        QString message = QStringLiteral("qmljsrootgen executable not found (looked for %0)")
                                  .arg(m_qmljsrootgenPath);
        QFAIL(qPrintable(message));
    }
#endif
}

void tst_qmltyperegistrar::qmltypesHasForeign()
{
    QVERIFY(qmltypesData.contains("things"));
}

void tst_qmltyperegistrar::qmltypesHasHppClassAndNoext()
{
    QVERIFY(qmltypesData.contains("HppClass"));
    QVERIFY(qmltypesData.contains("Noext"));
}

void tst_qmltyperegistrar::qmltypesHasReadAndWrite()
{
    QVERIFY(qmltypesData.contains(R"(read: "eieiei")"));
    QVERIFY(qmltypesData.contains(R"(write: "setEieiei")"));
}

void tst_qmltyperegistrar::qmltypesHasNotify()
{
    QVERIFY(qmltypesData.contains(R"(notify: "eieieiChanged")"));
}

void tst_qmltyperegistrar::qmltypesHasPropertyIndex()
{
    qsizetype start = qmltypesData.indexOf("notify: \"eieieiChanged\"");
    qsizetype end = qmltypesData.indexOf("}", start);
    // [start, end) - range in which index information of eieiei should exist
    QVERIFY(qmltypesData.indexOf("index: 0", start) < end); // belongs to eieiei

    start = qmltypesData.indexOf("read: \"eieiei2\"");
    end = qmltypesData.indexOf("}", start);
    QVERIFY(qmltypesData.indexOf("index: 1", start) < end); // belongs to eieiei2

    HppClass eieieiClass;
    const QMetaObject *mo = eieieiClass.metaObject();
    QVERIFY(mo);
    // NB: add 0 and 1 as relative indices "parsed" from qmltypesData
    QCOMPARE(mo->indexOfProperty("eieiei"), mo->propertyOffset() + 0);
    QCOMPARE(mo->indexOfProperty("eieiei2"), mo->propertyOffset() + 1);
}

void tst_qmltyperegistrar::qmltypesHasFileNames()
{
    QVERIFY(qmltypesData.contains("file: \"hppheader.hpp\""));
    QVERIFY(qmltypesData.contains("file: \"noextheader\""));
    QVERIFY(qmltypesData.contains("file: \"tst_qmltyperegistrar.h\""));
}

void tst_qmltyperegistrar::qmltypesHasVirtualAndOverride()
{
    QVERIFY(qmltypesData.contains(
            R"(Property { name: "virtualP"; type: "int"; index: 0; lineNumber: 924; isVirtual: true })"));
    QVERIFY(qmltypesData.contains(
            R"(Property { name: "virtualP"; type: "QString"; index: 0; lineNumber: 933; isOverride: true })"));
}

void tst_qmltyperegistrar::qmltypesHasFlags()
{
    QVERIFY(qmltypesData.contains("name: \"Flags\""));
    QVERIFY(qmltypesData.contains("alias: \"Flag\""));
    QVERIFY(qmltypesData.contains("isFlag: true"));
}

void tst_qmltyperegistrar::superAndForeignTypes()
{
    QVERIFY(qmltypesData.contains("values: [\"Pixel\", \"Centimeter\", \"Inch\", \"Point\"]"));
    QVERIFY(qmltypesData.contains("name: \"SizeGadget\""));
    QVERIFY(qmltypesData.contains("prototype: \"SizeEnums\""));
    QVERIFY(qmltypesData.contains(R"(Property {
            name: "height"
            type: "int"
            read: "height"
            write: "setHeight"
            index: 0
            lineNumber: 31
            isFinal: true
        })"));
    QVERIFY(qmltypesData.contains(R"(Property {
            name: "width"
            type: "int"
            read: "width"
            write: "setWidth"
            index: 0
            lineNumber: 94
            isFinal: true
        })"));
    QVERIFY(qmltypesData.contains("Method { name: \"sizeToString\"; type: \"QString\"; "
                                  "isMethodConstant: true; lineNumber: 100 }"));
    QCOMPARE(qmltypesData.count("extension: \"SizeValueType\""), 1);
}

void tst_qmltyperegistrar::accessSemantics()
{
    QVERIFY(qmltypesData.contains("accessSemantics: \"reference\""));
    QVERIFY(qmltypesData.contains("accessSemantics: \"value\""));
}

void tst_qmltyperegistrar::isBindable()
{
    QVERIFY(qmltypesData.contains(R"(Property {
            name: "someProperty"
            type: "int"
            bindable: "bindableSomeProperty"
            index: 0
            lineNumber: 162
        })"));
}

void tst_qmltyperegistrar::doNotRestrictToImportVersion()
{
    QVERIFY(qmltypesData.contains("ExcessiveVersion"));
    QVERIFY(qmltypesData.contains("1536"));           // Q_REVISION(6, 0)
    QVERIFY(qmltypesData.contains("paletteChanged")); // Added in version 6.0
}

void tst_qmltyperegistrar::pastMajorVersions()
{
    QTest::ignoreMessage(QtWarningMsg, "Invalid QML element name \"lowercaseType\"; type names must begin with an uppercase letter");
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData("import QML\nimport QmlTypeRegistrarTest 0.254\nQtObject {}", QUrl());
    QVERIFY2(!c.isError(), qPrintable(c.errorString()));
}

void tst_qmltyperegistrar::implementsInterfaces()
{
    QVERIFY(qmltypesData.contains("interfaces: [\"Interface1\"]"));
    QVERIFY(qmltypesData.contains("interfaces: [\"Interface1\", \"Interface2\"]"));
}

void tst_qmltyperegistrar::namespacedElement()
{
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData("import QML\nimport QmlTypeRegistrarTest 1.0\nElement {}", QUrl());
    QVERIFY2(!c.isError(), qPrintable(c.errorString()));
}

void tst_qmltyperegistrar::derivedFromForeign()
{
    QVERIFY(qmltypesData.contains("name: \"DerivedFromForeign\""));
    QVERIFY(qmltypesData.contains("prototype: \"QTimeLine\""));
    QVERIFY(qmltypesData.contains("name: \"QTimeLine\""));
}

void tst_qmltyperegistrar::metaTypesRegistered()
{
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData("import QmlTypeRegistrarTest\nOoo {}", QUrl());
    QVERIFY(c.isReady());
    QScopedPointer<QObject> obj(c.create());

    auto verifyMetaType = [](const char *name, const char *className) {
        const auto foundMetaType = QMetaType::fromName(name);
        QVERIFY2(foundMetaType.isValid(), name);
        QCOMPARE(foundMetaType.name(), name);
        QVERIFY2(foundMetaType.metaObject(), name);
        QCOMPARE(foundMetaType.metaObject()->className(), className);
    };

    verifyMetaType("Foo", "Foo");
    verifyMetaType("Ooo*", "Ooo");
    verifyMetaType("Bbb*", "Bbb");
    verifyMetaType("Ccc*", "Ccc");
    verifyMetaType("SelfExtensionHack", "SelfExtensionHack");
}

void tst_qmltyperegistrar::multiExtensions()
{
    QVERIFY(qmltypesData.contains("name: \"MultiExtension\""));
    QVERIFY(qmltypesData.contains("prototype: \"MultiExtensionParent\""));
    QVERIFY(qmltypesData.contains("name: \"MultiExtensionParent\""));
    QVERIFY(qmltypesData.contains("extension: \"ExtensionA\""));
    QVERIFY(qmltypesData.contains("extension: \"ExtensionB\""));
    QVERIFY(qmltypesData.contains("interfaces: [\"Interface3\"]"));
}

void tst_qmltyperegistrar::localDefault()
{
    QQmlEngine engine;
    {
        QQmlComponent c(&engine);
        c.setData("import QmlTypeRegistrarTest\n"
                  "import QtQml\n"
                  "ForeignWithoutDefault { QtObject {} }", QUrl());
        QVERIFY(c.isError());
        QVERIFY(c.errorString().contains(
                    QStringLiteral("Cannot assign to non-existent default property")));
    }
    {
        QQmlComponent c(&engine);
        c.setData("import QmlTypeRegistrarTest\n"
                  "import QtQml\n"
                  "Local { QtObject {} }", QUrl());
        QVERIFY(c.isReady());
    }

    QCOMPARE(qmltypesData.count("name: \"LocalWithDefault\""), 1);
    QCOMPARE(qmltypesData.count("name: \"ForeignWithoutDefault\""), 1);
    QCOMPARE(qmltypesData.count("defaultProperty: \"d\""), 1);

    const int local = qmltypesData.indexOf("name: \"LocalWithDefault\"");
    const int foreign = qmltypesData.indexOf("name: \"ForeignWithoutDefault\"");
    const int defaultProp = qmltypesData.indexOf("defaultProperty: \"d\"");

    // We assume that name is emitted before defaultProperty.
    // Then this proves that the default property does not belong to ForeignWithoutDefault.
    QVERIFY(local < defaultProp);
    QVERIFY(foreign > defaultProp || foreign < local);
}

void tst_qmltyperegistrar::requiredProperty()
{
    QCOMPARE(qmltypesData.count("name: \"RequiredProperty\""), 1);
    QCOMPARE(qmltypesData.count("isRequired: true"), 1);
}

void tst_qmltyperegistrar::hiddenAccessor()
{
    const auto start = qmltypesData.indexOf("name: \"hiddenRead\""); // rely on name being 1st field
    QVERIFY(start != -1);
    const auto end = qmltypesData.indexOf("}", start); // enclosing '}' of hiddenRead property
    QVERIFY(end != -1);
    QVERIFY(start < end);

    const auto hiddenReadData = QByteArrayView(qmltypesData).sliced(start, end - start);
    // QVERIFY(hiddenReadData.contains("name: \"hiddenRead\"")); // tested above by start != -1
    QVERIFY(hiddenReadData.contains("type: \"QString\""));
    QVERIFY(hiddenReadData.contains("read: \"hiddenRead\""));
    QVERIFY(hiddenReadData.contains("privateClass: \"HiddenAccessorsPrivate\""));
    QVERIFY(hiddenReadData.contains("isReadonly: true"));
}

void tst_qmltyperegistrar::finalProperty()
{
    QCOMPARE(qmltypesData.count("name: \"FinalProperty\""), 1);
    QCOMPARE(qmltypesData.count(
                     "Property { name: \"fff\"; type: \"int\"; index: 0; lineNumber: 244; isFinal: true }"),
             1);
}

void tst_qmltyperegistrar::parentProperty()
{
    QCOMPARE(qmltypesData.count("parentProperty: \"ppp\""), 1);
}

void tst_qmltyperegistrar::namespacesAndValueTypes()
{
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData("import QmlTypeRegistrarTest\nLocal {}", QUrl());
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer o(c.create());
    QVERIFY(!o.isNull());

    auto check = [&](QMetaType m1, QMetaType m2) {
        QVERIFY(m1.isValid());
        QVERIFY(m2.isValid());

        // Does not actually help if we have two types with equal IDs. It only compares the IDs.
        QVERIFY(m1 == m2);
        QCOMPARE(m1.id(), m2.id());

        // If we had a bogus namespace value type, it wouldn't be able to create the type.
        void *v1 = m1.create();
        QVERIFY(v1 != nullptr);
        m1.destroy(v1);

        void *v2 = m2.create();
        QVERIFY(v2 != nullptr);
        m2.destroy(v2);

        QMetaType m3(m1.id());
        QVERIFY(m3.isValid());
        void *v3 = m3.create();
        QVERIFY(v3 != nullptr);
        m3.destroy(v3);
    };

    check(QMetaType::fromName("ValueTypeWithEnum1"), QMetaType::fromType<ValueTypeWithEnum1>());
    check(QMetaType::fromName("ValueTypeWithEnum2"), QMetaType::fromType<ValueTypeWithEnum2>());
}

void tst_qmltyperegistrar::namespaceExtendedNamespace()
{
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData("import QtQml\n"
              "import QmlTypeRegistrarTest\n"
              "QtObject {\n"
              "    property int b: ForeignNamespace.B\n"
              "    property int f: ForeignNamespace.F\n"
              "}", QUrl());
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer o(c.create());
    QVERIFY(!o.isNull());

    QCOMPARE(o->property("b").toInt(), int(ExtensionValueType::B));
    QCOMPARE(o->property("f").toInt(), int(BaseNamespace::F));
}

void tst_qmltyperegistrar::deferredNames()
{
    QVERIFY(qmltypesData.contains("deferredNames: [\"\"]"));
    QVERIFY(qmltypesData.contains("deferredNames: [\"A\", \"B\", \"C\"]"));
}

void tst_qmltyperegistrar::immediateNames()
{
    QVERIFY(qmltypesData.contains("immediateNames: [\"\"]"));
    QVERIFY(qmltypesData.contains("immediateNames: [\"A\", \"B\", \"C\"]"));
}

void tst_qmltyperegistrar::derivedFromForeignPrivate()
{
    QVERIFY(qmltypesData.contains("file: \"private/foreign_p.h\""));
}

void tst_qmltyperegistrar::methodReturnType()
{
    QVERIFY(qmltypesData.contains("createAThing"));
    QVERIFY(!qmltypesData.contains("QQmlComponent*"));
    QVERIFY(qmltypesData.contains("type: \"QQmlComponent\""));
}

void tst_qmltyperegistrar::addRemoveVersion_data()
{
    QTest::addColumn<QTypeRevision>("importVersion");
    for (int i = 0; i < 20; ++i)
        QTest::addRow("v1.%d.qml", i) << QTypeRevision::fromVersion(1, i);
}

void tst_qmltyperegistrar::addRemoveVersion()
{
    QFETCH(QTypeRevision, importVersion);

    const bool creatable
            = importVersion > QTypeRevision::fromVersion(1, 2)
            && importVersion < QTypeRevision::fromVersion(1, 18);
    const bool thingAccessible = importVersion > QTypeRevision::fromVersion(1, 3);

    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData(QStringLiteral("import QmlTypeRegistrarTest %1.%2\n"
                             "Versioned {\n"
                             "    property int thing: revisioned\n"
                             "}")
              .arg(importVersion.majorVersion()).arg(importVersion.minorVersion()).toUtf8(),
              QUrl(QTest::currentDataTag()));
    if (!creatable) {
        QVERIFY(c.isError());
        return;
    }
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    if (!thingAccessible) {
        QTest::ignoreMessage(
                    QtWarningMsg,
                    qPrintable(QStringLiteral("%1:3: ReferenceError: revisioned is not defined")
                               .arg(QTest::currentDataTag())));
    }
    QScopedPointer o(c.create());
    QVERIFY(!o.isNull());
    QCOMPARE(o->property("thing").toInt(), thingAccessible ? 24 : 0);
}

void tst_qmltyperegistrar::addInMinorVersion()
{
    QVERIFY(qmltypesData.contains("exports: [\"QmlTypeRegistrarTest/MinorVersioned 1.5\"]"));
    QVERIFY(qmltypesData.contains("exports: [\"QmlTypeRegistrarTest/MinorVersioned 1.2\"]"));
}

#ifdef QT_QUICK_LIB
void tst_qmltyperegistrar::foreignRevisionedProperty()
{
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData("import QmlTypeRegistrarTest\n"
              "ForeignRevisionedProperty {\n"
              "    activeFocusOnTab: true\n"
              "}",
              QUrl());

    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer o(c.create());
    QVERIFY(!o.isNull());
}
#endif

void tst_qmltyperegistrar::typeInModuleMajorVersionZero()
{
    QQmlEngine engine;
    QQmlComponent c(&engine);
    c.setData(QStringLiteral("import VersionZero\n"
                             "TypeInModuleMajorVersionZero {}\n").toUtf8(),
              QUrl(QTest::currentDataTag()));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
}

void tst_qmltyperegistrar::resettableProperty()
{
    QVERIFY(qmltypesData.contains(R"(reset: "resetFoo")"));
}

void tst_qmltyperegistrar::duplicateExportWarnings()
{
    QmlTypeRegistrar r;
    QString moduleName = "tstmodule";
    QString targetNamespace = "tstnamespace";
    r.setModuleNameAndNamespace(moduleName, targetNamespace);

    MetaTypesJsonProcessor processor(true);
    QVERIFY(processor.processTypes({ ":/duplicatedExports.json" }));
    processor.postProcessTypes();
    QList<MetaType> types = processor.types();
    QList<MetaType> typesforeign = processor.foreignTypes();
    QList<MetaType> typesOpaque = processor.opaqueTypes();
    r.setTypes(types, typesforeign, typesOpaque);

    const auto expectWarning = [](const char *message) {
        QTest::ignoreMessage(QtWarningMsg, message);
    };
    expectWarning("Warning: duplicatedExports.h:: ExportedQmlElement is registered multiple times "
                  "by the following C++ classes: ExportedQmlElement, ExportedQmlElement2 "
                  "(added in 1.2), ExportedQmlElementDifferentVersion (added in 1.0) "
                  "(removed in 1.7)");
    expectWarning("Warning: duplicatedExports.h:: SameNameSameExport is registered multiple times "
                  "by the following C++ classes: SameNameSameExport, SameNameSameExport2 "
                  "(added in 1.2), SameNameSameExportDifferentVersion (added in 1.0)");

    QString outputData;
    QTextStream output(&outputData, QIODeviceBase::ReadWrite);
    r.write(output, "tst_qmltyperegistrar_qmltyperegistrations.cpp");
}

void tst_qmltyperegistrar::consistencyWarnings()
{
    QmlTypeRegistrar r;
    r.setModuleVersions(QTypeRevision::fromVersion(1, 1), {}, false);
    QString moduleName = "tstmodule";
    QString targetNamespace = "tstnamespace";
    r.setModuleNameAndNamespace(moduleName, targetNamespace);

    MetaTypesJsonProcessor processor(true);

    QVERIFY(processor.processTypes({ ":/missingTypes.json" }));
    processor.postProcessTypes();

    const auto expectWarning = [](const char *message) {
        QTest::ignoreMessage(QtWarningMsg, message);
    };

    expectWarning("Warning: tst_qmltyperegistrar.h:: "
                  "NotQObject is used as base type but cannot be found.");
    expectWarning("Warning: tst_qmltyperegistrar.h:: NotQObject is used as base type "
                  "but cannot be found.");
    expectWarning("Warning: tst_qmltyperegistrar.h:: Invisible is declared as foreign type, "
                  "but cannot be found.");
    expectWarning("Warning: tst_qmltyperegistrar.h:: NotQByteArray is used as sequence value type "
                  "but cannot be found.");
    expectWarning("Warning: tst_qmltyperegistrar.h:: NotAnUnderlyingType is used as enum type "
                  "but cannot be found.");
    QTest::failOnWarning();

    processor.postProcessForeignTypes();

    QList<MetaType> types = processor.types();
    QList<MetaType> typesforeign = processor.foreignTypes();
    QList<MetaType> typesOpaque = processor.opaqueTypes();
    r.setTypes(types, typesforeign, typesOpaque);

    QString outputData;
    QTextStream output(&outputData, QIODeviceBase::ReadWrite);

    expectWarning("Warning: tst_qmltyperegistrar.h:: AddedInLateVersion is trying to register "
                  "property revisioned with future version 1.4 when module version is only 1.1");
    expectWarning("Warning: tst_qmltyperegistrar.h:: ExcessiveVersion is trying to register "
                  "property palette with future version 6.0 when module version is only 1.1");

    r.write(output, "tst_qmltyperegistrar_qmltyperegistrations.cpp");

    QTemporaryFile pluginTypes;
    QVERIFY(pluginTypes.open());

    expectWarning("Warning: tst_qmltyperegistrar.h:: Refusing to generate non-lowercase name "
                  "Invisible for unknown foreign type");

    r.generatePluginTypes(pluginTypes.fileName());
}

void tst_qmltyperegistrar::deduplicateCleanPaths()
{
    QTest::failOnWarning();

    QmlTypeRegistrar r;
    r.setModuleVersions(QTypeRevision::fromVersion(1, 1), {}, false);
    QString moduleName = "tstmodule";
    QString targetNamespace = "tstnamespace";
    r.setModuleNameAndNamespace(moduleName, targetNamespace);

    MetaTypesJsonProcessor processor(true);

    QVERIFY(processor.processTypes({ ":/processTwice.json", ":/./processTwice.json" }));
    processor.postProcessTypes();
    processor.postProcessForeignTypes();
    QList<MetaType> typesOpaque = processor.opaqueTypes();

    r.setTypes(processor.types(), processor.foreignTypes(), typesOpaque);

    QString outputData;
    QTextStream output(&outputData, QIODeviceBase::ReadWrite);

    r.write(output, "tstmodule_qmltyperegistrations.cpp");

    QTemporaryFile pluginTypes;
    QVERIFY(pluginTypes.open());

    r.generatePluginTypes(pluginTypes.fileName());
}

void tst_qmltyperegistrar::finalTypeErrors()
{
    QmlTypeRegistrar r;
    r.setModuleVersions(QTypeRevision::fromVersion(1, 1), {}, false);
    r.setModuleNameAndNamespace(QStringLiteral("tstmodule"), QStringLiteral("tstnamespace"));

    MetaTypesJsonProcessor processor(true);
    QVERIFY(processor.processTypes({ ":/finalTypes.json" }));
    processor.postProcessTypes();
    processor.postProcessForeignTypes();
    r.setTypes(processor.types(), processor.foreignTypes(), processor.opaqueTypes());

    QTemporaryFile pluginTypes;
    QVERIFY(pluginTypes.open());

    QTest::ignoreMessage(QtCriticalMsg,
                         "Error: finalTypes.h:: DerivedFromFinal derives from final type Final");
    QTest::ignoreMessage(QtCriticalMsg, "Error: finalTypes.h:: Cannot extend final type Final");
    QVERIFY(!r.generatePluginTypes(pluginTypes.fileName()));
}

void tst_qmltyperegistrar::enumWarnings()
{
    QmlTypeRegistrar r;
    r.setModuleVersions(QTypeRevision::fromVersion(1, 1), {}, false);
    QString moduleName = "tstmodule";
    QString targetNamespace = "tstnamespace";
    r.setModuleNameAndNamespace(moduleName, targetNamespace);

    const auto expectWarning = [](const char *message) {
        QTest::ignoreMessage(QtWarningMsg, message);
    };

    expectWarning("Warning: tst_qmltyperegistrar.h:885: "
                  "Unrecognized value for RegisterEnumClassesUnscoped: horst");
    expectWarning("Warning: tst_qmltyperegistrar.h:878: "
                  "Setting RegisterEnumClassesUnscoped to true has no effect.");

    QTest::failOnWarning();


    MetaTypesJsonProcessor processor(true);

    QVERIFY(processor.processTypes({ ":/brokenEnums.json" }));
    processor.postProcessTypes();
    processor.postProcessForeignTypes();

    QList<MetaType> types = processor.types();
    QList<MetaType> typesforeign = processor.foreignTypes();
    QList<MetaType> opaqueTypes = processor.opaqueTypes();
    r.setTypes(types, typesforeign, opaqueTypes);

    QString outputData;
    QTextStream output(&outputData, QIODeviceBase::ReadWrite);

    r.write(output, "tst_qmltyperegistrar_qmltyperegistrations.cpp");

    QTemporaryFile pluginTypes;
    QVERIFY(pluginTypes.open());

    r.generatePluginTypes(pluginTypes.fileName());
}

void tst_qmltyperegistrar::clonedSignal()
{
    QVERIFY(qmltypesData.contains(R"(Signal {
            name: "clonedSignal"
            lineNumber: 548
            Parameter { name: "i"; type: "int" }
        })"));

    QVERIFY(qmltypesData.contains(R"(Signal { name: "clonedSignal"; isCloned: true; lineNumber: 548 })"));
}

void tst_qmltyperegistrar::hasIsConstantInParameters()
{
    QVERIFY(qmltypesData.contains(R"(        Signal {
            name: "mySignal"
            lineNumber: 17
            Parameter { name: "myObject"; type: "QObject"; isPointer: true }
            Parameter { name: "myConstObject"; type: "QObject"; isPointer: true; isTypeConstant: true }
            Parameter { name: "myConstObject2"; type: "QObject"; isPointer: true; isTypeConstant: true }
            Parameter { name: "myObject2"; type: "QObject"; isPointer: true }
            Parameter { name: "myConstObject3"; type: "QObject"; isPointer: true; isTypeConstant: true }
        }
)"));

    QVERIFY(qmltypesData.contains(R"(Signal {
            name: "myVolatileSignal"
            lineNumber: 19
            Parameter { name: "a"; type: "volatile QObject"; isPointer: true; isTypeConstant: true }
            Parameter { name: "b"; type: "volatile QObject"; isPointer: true; isTypeConstant: true }
            Parameter { name: "nonConst"; type: "volatile QObject"; isPointer: true }
        }
)"));
}

void tst_qmltyperegistrar::uncreatable()
{
    using namespace QQmlPrivate;

    // "normal" constructible types
    QVERIFY(QmlMetaType<Creatable>::hasAcceptableCtors());
    QVERIFY(QmlMetaType<Creatable2>::hasAcceptableCtors());

    // good singletons
    static_assert((singletonConstructionMode<SingletonCreatable, SingletonCreatable>()) ==
             SingletonConstructionMode::Factory);
    static_assert((singletonConstructionMode<SingletonCreatable2, SingletonCreatable2>()) ==
             SingletonConstructionMode::Constructor);
    static_assert((singletonConstructionMode<SingletonCreatable3, SingletonCreatable3>()) ==
             SingletonConstructionMode::Constructor);
    static_assert((singletonConstructionMode<SingletonForeign, SingletonLocalCreatable>()) ==
             SingletonConstructionMode::FactoryWrapper);

    // good uncreatable singletons
    static_assert((singletonConstructionMode<SingletonExplicitUncreatable, SingletonExplicitUncreatable>()) ==
             SingletonConstructionMode::ExplicitNone);
    static_assert((singletonConstructionMode<SingletonExplicitUncreatable2, SingletonExplicitUncreatable2>()) ==
             SingletonConstructionMode::ExplicitNone);
    static_assert((singletonConstructionMode<SingletonExplicitUncreatable3, SingletonExplicitUncreatable3>()) ==
             SingletonConstructionMode::ExplicitNone);
    static_assert((singletonConstructionMode<SingletonExplicitUncreatable4, SingletonExplicitUncreatable4>()) ==
             SingletonConstructionMode::ExplicitNone);
    static_assert((singletonConstructionMode<SingletonForeign, SingletonLocalExplicitUncreatable>()) ==
             SingletonConstructionMode::ExplicitNone);

    // bad singletons
    static_assert((singletonConstructionMode<SingletonIncreatable, SingletonIncreatable>()) ==
             SingletonConstructionMode::None);
    static_assert((singletonConstructionMode<SingletonIncreatable2, SingletonIncreatable2>()) ==
             SingletonConstructionMode::None);
    static_assert((singletonConstructionMode<SingletonIncreatable3, SingletonIncreatable3>()) ==
             SingletonConstructionMode::None);
    static_assert((singletonConstructionMode<SingletonIncreatable4, SingletonIncreatable4>()) ==
             SingletonConstructionMode::None);
    static_assert((singletonConstructionMode<SingletonIncreatableExtended, SingletonIncreatableExtended>()) ==
             SingletonConstructionMode::None);
    static_assert((singletonConstructionMode<SingletonForeign, SingletonLocalUncreatable1>()) ==
             SingletonConstructionMode::None);
    static_assert((singletonConstructionMode<SingletonForeign, SingletonLocalUncreatable2>()) ==
             SingletonConstructionMode::None);

#if QT_DEPRECATED_SINCE(6, 4)
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonIncreatable needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonIncreatable>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonIncreatable2 needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonIncreatable2>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonIncreatable3 needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonIncreatable3>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonIncreatable4 needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonIncreatable4>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonIncreatableExtended needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonIncreatableExtended>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonForeign needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonLocalUncreatable1>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "Singleton SingletonForeign needs to be a concrete class with either a "
                "default constructor or, when adding a default constructor is infeasible, "
                "a public static create(QQmlEngine *, QJSEngine *) method.");
    qmlRegisterTypesAndRevisions<SingletonLocalUncreatable2>("A", 1);
#endif

    // QML_UNCREATABLE types
    QVERIFY(!QmlMetaType<BadUncreatable>::hasAcceptableCtors());
    QVERIFY(!QmlMetaType<BadUncreatableExtended>::hasAcceptableCtors());
    QVERIFY(!QmlMetaType<GoodUncreatable>::hasAcceptableCtors());
    QVERIFY(!QmlMetaType<UncreatableNeedsForeign>::hasAcceptableCtors());
    QVERIFY(!QmlMetaType<GoodUncreatableExtended>::hasAcceptableCtors());
#if QT_DEPRECATED_SINCE(6, 4)
    QTest::ignoreMessage(
                QtWarningMsg,
                "BadUncreatable is neither a default constructible QObject, nor a default- "
                "and copy-constructible Q_GADGET, nor a QObject marked as uncreatable.\n"
                "You should not use it as a QML type.");
    qmlRegisterTypesAndRevisions<BadUncreatable>("A", 1);
    QTest::ignoreMessage(
                QtWarningMsg,
                "BadUncreatableExtended is neither a default constructible QObject, nor a default- "
                "and copy-constructible Q_GADGET, nor a QObject marked as uncreatable.\n"
                "You should not use it as a QML type.");
    qmlRegisterTypesAndRevisions<BadUncreatableExtended>("A", 1);
#endif
#if QT_DEPRECATED_SINCE(6, 10)
    QTest::ignoreMessage(
                QtWarningMsg,
                "UncreatableGadget is neither a default constructible QObject, nor a default- "
                "and copy-constructible Q_GADGET, nor a QObject marked as uncreatable.\n"
                "You should not use it as a QML type.");
    qmlRegisterTypesAndRevisions<UncreatableGadget>("A", 1);
#endif

    const auto oldHandler = qInstallMessageHandler(
                [](QtMsgType, const QMessageLogContext &, const QString &message) {
        QFAIL(qPrintable(message));
    });
    const auto guard = qScopeGuard([oldHandler](){qInstallMessageHandler(oldHandler); });

    // These should not print any messages.

    qmlRegisterTypesAndRevisions<Creatable>("A", 1);
    qmlRegisterTypesAndRevisions<Creatable2>("A", 1);

    qmlRegisterTypesAndRevisions<SingletonCreatable>("A", 1);
    qmlRegisterTypesAndRevisions<SingletonCreatable2>("A", 1);
    qmlRegisterTypesAndRevisions<SingletonCreatable3>("A", 1);

    qmlRegisterTypesAndRevisions<GoodUncreatable>("A", 1);
    qmlRegisterTypesAndRevisions<GoodUncreatable2>("A", 1);
    qmlRegisterTypesAndRevisions<GoodUncreatableExtended>("A", 1);
}

void tst_qmltyperegistrar::singletonVersions()
{
    QQmlEngine engine;
    qmlRegisterTypesAndRevisions<SingletonVesion0>("A", 0);
    qmlRegisterTypesAndRevisions<SingletonVesion1>("B", 1);

    QQmlComponent c(&engine);
    c.setData("import QtQuick\n"
              "import A\n"
              "import B\n"
              "QtObject {\n"
              "    property QtObject v0: SingletonVesion0\n"
              "    property QtObject v1: SingletonVesion1\n"
              "}", QUrl());
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> obj(c.create());
    QVERIFY2(!obj->property("v0").isNull(), "Singleton version 0 is not registered");
    QVERIFY2(!obj->property("v1").isNull(), "Singleton version 1 is not registered");
}

void tst_qmltyperegistrar::baseVersionInQmltypes()
{
    // Since it has no QML_ADDED_IN_VERSION, WithMethod was added in .0 of the current version.
    // The current version is 1.1, so it's 1.0.
    QVERIFY(qmltypesData.contains("exports: [\"QmlTypeRegistrarTest/WithMethod 1.0\"]"));
}

void tst_qmltyperegistrar::unconstructibleValueType()
{
    QVERIFY(qmltypesData.contains(
            R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 551
        name: "Unconstructible"
        accessSemantics: "value"
        exports: ["QmlTypeRegistrarTest/unconstructible 1.0"]
        isCreatable: false
        exportMetaObjectRevisions: [256]
    })"));
}

void tst_qmltyperegistrar::valueTypeList()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 974
        name: "QList<QBarSet *>"
        accessSemantics: "sequence"
        valueType: "QBarSet"
    }
    )"));
}

void tst_qmltyperegistrar::constructibleValueType()
{
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 558
        name: "Constructible"
        accessSemantics: "value"
        exports: ["QmlTypeRegistrarTest/constructible 1.0"]
        exportMetaObjectRevisions: [256]
        Method {
            name: "Constructible"
            isConstructor: true
            lineNumber: 564
            Parameter { name: "i"; type: "int" }
        }
        Method { name: "Constructible"; isCloned: true; isConstructor: true; lineNumber: 564 }
    })"));
}

void tst_qmltyperegistrar::structuredValueType()
{
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 570
        name: "Structured"
        accessSemantics: "value"
        isStructured: true
        exports: ["QmlTypeRegistrarTest/structured 1.0"]
        exportMetaObjectRevisions: [256]
        Property { name: "i"; type: "int"; index: 0; lineNumber: 575; isFinal: true }
    })"));
}

void tst_qmltyperegistrar::anonymousStructuredValueType()
{
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 982
        name: "AnonymousStructured"
        accessSemantics: "value"
        isStructured: true
        Property { name: "i"; type: "int"; index: 0; lineNumber: 987; isFinal: true }
    })"));
}

void tst_qmltyperegistrar::finalMethods()
{
    QVERIFY(qmltypesData.contains(
    R"(        name: "FinalMethods"
        accessSemantics: "reference"
        prototype: "QObject"
        isTypeFinal: true
        exports: ["QmlTypeRegistrarTest/FinalMethods 1.0"])"));
}

void tst_qmltyperegistrar::anonymousAndUncreatable()
{
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 581
        name: "AnonymousAndUncreatable"
        accessSemantics: "reference"
        prototype: "QObject"
    })"));
}

void tst_qmltyperegistrar::omitInvisible()
{
    // If it cannot resolve the type a QML_FOREIGN refers to, it should not generate anything.
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 592
        name: "Invisible"
        accessSemantics: "none"
    })"));
}

void tst_qmltyperegistrar::typedEnum()
{
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 599
        name: "TypedEnum"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/TypedEnum 1.0"]
        exportMetaObjectRevisions: [256]
        Enum {
            name: "UChar"
            type: "quint8"
            lineNumber: 604
            values: ["V0"]
        }
        Enum {
            name: "Int8_T"
            type: "qint8"
            lineNumber: 606
            values: ["V1"]
        }
        Enum {
            name: "UInt8_T"
            type: "quint8"
            lineNumber: 608
            values: ["V2"]
        }
        Enum {
            name: "Int16_T"
            type: "short"
            lineNumber: 610
            values: ["V3"]
        }
        Enum {
            name: "UInt16_T"
            type: "ushort"
            lineNumber: 612
            values: ["V4"]
        }
        Enum {
            name: "Int32_T"
            type: "int"
            lineNumber: 614
            values: ["V5"]
        }
        Enum {
            name: "UInt32_T"
            type: "uint"
            lineNumber: 616
            values: ["V6"]
        }
        Enum {
            name: "S"
            type: "short"
            lineNumber: 622
            values: ["A", "B", "C"]
        }
        Enum {
            name: "T"
            type: "ushort"
            lineNumber: 627
            values: ["D", "E", "F"]
        }
        Enum {
            name: "U"
            type: "qint8"
            lineNumber: 632
            values: ["G", "H", "I"]
        }
        Enum {
            name: "V"
            type: "quint8"
            lineNumber: 637
            values: ["J", "K", "L"]
        }
    })"));
}

void tst_qmltyperegistrar::listSignal()
{
    QVERIFY(qmltypesData.contains(
    R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 643
        name: "ListSignal"
        accessSemantics: "reference"
        prototype: "QObject"
        Signal {
            name: "objectListHappened"
            lineNumber: 649
            Parameter { type: "QObjectList" }
        }
    })"));
}

void tst_qmltyperegistrar::withNamespace()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 652
        name: "Bar"
        accessSemantics: "reference"
        prototype: "QObject"
        Property {
            name: "outerBarProp"
            type: "int"
            read: "bar"
            index: 0
            lineNumber: 655
            isReadonly: true
            isPropertyConstant: true
        }
    })"));

    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 672
        name: "Testing::Bar"
        accessSemantics: "reference"
        prototype: "Testing::Foo"
        exports: ["QmlTypeRegistrarTest/Bar 1.0"]
        exportMetaObjectRevisions: [256]
        Property {
            name: "barProp"
            type: "int"
            read: "bar"
            index: 0
            lineNumber: 676
            isReadonly: true
            isPropertyConstant: true
        }
    })"));

    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 663
        name: "Testing::Foo"
        accessSemantics: "reference"
        prototype: "QObject"
        Property {
            name: "fooProp"
            type: "int"
            read: "foo"
            index: 0
            lineNumber: 666
            isReadonly: true
            isPropertyConstant: true
        }
    })"));

    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 684
        name: "Testing::Inner::Baz"
        accessSemantics: "reference"
        prototype: "Testing::Bar"
        extension: "Bar"
        exports: ["QmlTypeRegistrarTest/Baz 1.0"]
        exportMetaObjectRevisions: [256]
        attachedType: "Testing::Foo"
    })"));
}

void tst_qmltyperegistrar::sequenceRegistration()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 699
        name: "std::vector<QByteArray>"
        accessSemantics: "sequence"
        valueType: "QByteArray"
    })"));
}

void tst_qmltyperegistrar::valueTypeSelfReference()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 708
        name: "QPersistentModelIndex"
        accessSemantics: "value"
        extension: "QPersistentModelIndexValueType"
        isSelfExtension: true
    })"));
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 708
        name: "QPersistentModelIndexValueType"
        accessSemantics: "value"
        Property {
            name: "row"
            type: "int"
            read: "row"
            index: 0
            lineNumber: 711
            isReadonly: true
            isFinal: true
        }
    })"));
}

void tst_qmltyperegistrar::foreignNamespaceFromGadget()
{
    QQmlEngine engine;
    {
        QQmlComponent c(&engine);
        c.setData(QStringLiteral(R"(
            import QtQml
            import QmlTypeRegistrarTest
            QtObject {
                objectName: 'b' + NetworkManager.B
            }
        )").toUtf8(), QUrl("foreignNamespaceFromGadget.qml"));
        QVERIFY2(c.isReady(), qPrintable(c.errorString()));
        QScopedPointer<QObject> o(c.create());
        QCOMPARE(o->objectName(), QStringLiteral("b1"));
    }

    {
        QQmlComponent c(&engine);
        c.setData(QStringLiteral(R"(
            import QtQml
            import QmlTypeRegistrarTest
            QtObject {
                objectName: 'b' + NotNamespaceForeign.B
            }
        )").toUtf8(), QUrl("foreignNamespaceFromGadget2.qml"));
        QVERIFY2(c.isReady(), qPrintable(c.errorString()));
        QScopedPointer<QObject> o(c.create());
        QCOMPARE(o->objectName(), QStringLiteral("b1"));
    }
}

void tst_qmltyperegistrar::nameExplosion_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addRow("Name1") << QByteArray("import QmlTypeRegistrarTest\nName1{}");
    QTest::addRow("Name2") << QByteArray("import QmlTypeRegistrarTest\nName2{}");
    QTest::addRow("NameExplosion") << QByteArray("import QmlTypeRegistrarTest\nNameExplosion{}");
}

void tst_qmltyperegistrar::nameExplosion()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 751
        name: "NameExplosion"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: [
            "QmlTypeRegistrarTest/Name1 1.0",
            "QmlTypeRegistrarTest/Name2 1.0",
            "QmlTypeRegistrarTest/NameExplosion 1.0"
        ]
        exportMetaObjectRevisions: [256, 256, 256]
    })"));

    QFETCH(QByteArray, qml);

    QQmlEngine engine;
    QQmlComponent c(&engine);

    c.setData(qml, QUrl());
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());
}

void tst_qmltyperegistrar::javaScriptExtension()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 760
        name: "JavaScriptExtension"
        accessSemantics: "reference"
        prototype: "QObject"
        extension: "SymbolPrototype"
        extensionIsJavaScript: true
        exports: ["QmlTypeRegistrarTest/JavaScriptExtension 1.0"]
        exportMetaObjectRevisions: [256]
    })"));
}

void tst_qmltyperegistrar::relatedAddedInVersion()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 511
        name: "AddedIn1_0"
        accessSemantics: "reference"
        prototype: "AddedIn1_5"
        exports: [
            "QmlTypeRegistrarTest/AddedIn1_0 1.0",
            "QmlTypeRegistrarTest/AddedIn1_0 1.5"
        ]
        exportMetaObjectRevisions: [256, 261]
    })"));
}

void tst_qmltyperegistrar::longNumberTypes()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 768
        name: "LongNumberTypes"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/LongNumberTypes 1.0"]
        exportMetaObjectRevisions: [256]
        Property { name: "a"; type: "qlonglong"; index: 0; lineNumber: 772 }
        Property { name: "b"; type: "qlonglong"; index: 1; lineNumber: 773 }
        Property { name: "c"; type: "qulonglong"; index: 2; lineNumber: 774 }
        Property { name: "d"; type: "qulonglong"; index: 3; lineNumber: 775 }
    })"));
}

void tst_qmltyperegistrar::enumList() {
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 783
        name: "QList<NetworkManager::NM>"
        accessSemantics: "sequence"
        valueType: "NetworkManager::NM"
    })"));
}

void tst_qmltyperegistrar::constReturnType()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 791
        name: "ConstInvokable"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/ConstInvokable 1.0"]
        exportMetaObjectRevisions: [256]
        Method {
            name: "getObject"
            type: "QObject"
            isPointer: true
            isTypeConstant: true
            lineNumber: 796
        }
    })"));
}

void tst_qmltyperegistrar::usingDeclaration()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 808
        name: "WithMyInt"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/WithMyInt 1.0"]
        exportMetaObjectRevisions: [256]
        Property {
            name: "a"
            type: "int"
            read: "a"
            index: 0
            lineNumber: 812
            isReadonly: true
            isPropertyConstant: true
        }
    })"));
}

void tst_qmltyperegistrar::enumsRegistered()
{
    QCOMPARE(QMetaType::fromName("SizeEnums::Unit"), QMetaType::fromType<SizeEnums::Unit>());
    QCOMPARE(QMetaType::fromName("Local::Flag"), QMetaType::fromType<Local::Flag>());
    QCOMPARE(QMetaType::fromName("Local::Flags"), QMetaType::fromType<Local::Flags>());
    QCOMPARE(QMetaType::fromName("ValueTypeWithEnum1::Quality"),
             QMetaType::fromType<ValueTypeWithEnum1::Quality>());
    QCOMPARE(QMetaType::fromName("ValueTypeWithEnum2::Quality"),
             QMetaType::fromType<ValueTypeWithEnum2::Quality>());
    QCOMPARE(QMetaType::fromName("BaseNamespace::BBB"), QMetaType::fromType<BaseNamespace::BBB>());
    QCOMPARE(QMetaType::fromName("ExtensionValueType::EEE"),
             QMetaType::fromType<ExtensionValueType::EEE>());
    QCOMPARE(QMetaType::fromName("TypedEnum::UChar"), QMetaType::fromType<TypedEnum::UChar>());
    QCOMPARE(QMetaType::fromName("TypedEnum::Int8_T"), QMetaType::fromType<TypedEnum::Int8_T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::UInt8_T"), QMetaType::fromType<TypedEnum::UInt8_T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::Int16_T"), QMetaType::fromType<TypedEnum::Int16_T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::UInt16_T"), QMetaType::fromType<TypedEnum::UInt16_T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::Int32_T"), QMetaType::fromType<TypedEnum::Int32_T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::UInt32_T"), QMetaType::fromType<TypedEnum::UInt32_T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::S"), QMetaType::fromType<TypedEnum::S>());
    QCOMPARE(QMetaType::fromName("TypedEnum::T"), QMetaType::fromType<TypedEnum::T>());
    QCOMPARE(QMetaType::fromName("TypedEnum::U"), QMetaType::fromType<TypedEnum::U>());
    QCOMPARE(QMetaType::fromName("TypedEnum::V"), QMetaType::fromType<TypedEnum::V>());
    QCOMPARE(QMetaType::fromName("NetworkManager::NM"), QMetaType::fromType<NetworkManager::NM>());
    QCOMPARE(QMetaType::fromName("NotNamespace::Abc"), QMetaType::fromType<NotNamespace::Abc>());
}

void tst_qmltyperegistrar::doNotDuplicateQtNamespace()
{
    QVERIFY(!qmltypesData.contains(R"(file: "qnamespace.h")"));
}

void tst_qmltyperegistrar::doNotDuplicateQObject()
{
    QVERIFY(!qmltypesData.contains(R"(file: "qobject.h")"));
}

void tst_qmltyperegistrar::slotsBeforeInvokables()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 826
        name: "SlotsBeforeInvokables"
        accessSemantics: "reference"
        prototype: "QObject"
        Method { name: "bar"; lineNumber: 833 }
        Method { name: "foo"; lineNumber: 831 }
        Method { name: "baz"; lineNumber: 835 }
    })"));
}

void tst_qmltyperegistrar::omitQQmlV4FunctionPtrArg()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 838
        name: "JavaScriptFunction"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/JavaScriptFunction 1.0"]
        exportMetaObjectRevisions: [256]
        Method { name: "jsfunc"; isJavaScriptFunction: true; lineNumber: 844 }
    })"));
}

void tst_qmltyperegistrar::preserveVoidStarPropTypes()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 855
        name: "VoidProperties"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/VoidProperties 1.0"]
        exportMetaObjectRevisions: [256]
        Property {
            name: "void1"
            type: "void"
            isPointer: true
            read: "void1"
            index: 0
            lineNumber: 858
            isReadonly: true
            isPropertyConstant: true
        }
        Property {
            name: "void2"
            type: "void"
            isPointer: true
            read: "void2"
            index: 1
            lineNumber: 859
            isReadonly: true
            isPropertyConstant: true
        }
    })"));
}
void tst_qmltyperegistrar::allReferencedTypesCollected()
{
    // reproduce the issue from the comment in QTBUG-118112
    // and make sure that the type is only listed as an opaque type
    QVERIFY(qmltypesData.contains(R"(Component {
        isTypeOpaque: true
        file: "typereferencinganother.h"
        lineNumber: 11
        name: "SampleHeader"
        accessSemantics: "reference"
        prototype: "QObject"
    })"));
}

void tst_qmltyperegistrar::inaccessibleBase()
{
    // This shows up in qmltypes but we're not actually including base.h
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "base.h"
        lineNumber: 9
        name: "InaccessibleBase"
        accessSemantics: "reference"
        prototype: "QObject"
        Property { name: "a"; type: "int"; index: 0; lineNumber: 12; isPropertyConstant: true }
    })"));

    // This shows up, but we won't include property.h, because the type is only marked as opaque
    // Since we don't actually need the include, it compiles.
    QVERIFY(qmltypesData.contains(R"(Component {
        isTypeOpaque: true
        file: "property.h"
        lineNumber: 9
        name: "InaccessibleProperty"
        accessSemantics: "reference"
        prototype: "QObject"
        Property { name: "b"; type: "int"; index: 0; lineNumber: 12; isPropertyConstant: true }
    })"));

    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 868
        name: "AccessibleDerived"
        accessSemantics: "reference"
        prototype: "InaccessibleBase"
        exports: ["QmlTypeRegistrarTest/AccessibleDerived 1.0"]
        exportMetaObjectRevisions: [256]
        Property {
            name: "p"
            type: "InaccessibleProperty"
            isPointer: true
            index: 0
            lineNumber: 872
            isPropertyConstant: true
        }
    })"));
}

void tst_qmltyperegistrar::opaqueBase()
{
    // OpaqueWithOpaqueBase is only used as a property type, so it is opaque.
    QVERIFY(qmltypesData.contains(R"(Component {
        isTypeOpaque: true
        file: "opaquetypes.h"
        lineNumber: 23
        name: "OpaqueWithOpaqueBase"
        accessSemantics: "reference"
        prototype: "OpaqueGrandBase"
        Property { name: "o"; type: "int"; index: 0; lineNumber: 26; isPropertyConstant: true }
    })"));

    // Its base is not registered either. Since the derived type is opaque, the
    // base must show up as opaque as well, rather than as a fully registered type.
    QVERIFY(qmltypesData.contains(R"(Component {
        isTypeOpaque: true
        file: "opaquetypes.h"
        lineNumber: 12
        name: "OpaqueGrandBase"
        accessSemantics: "reference"
        prototype: "QObject"
        Property { name: "g"; type: "int"; index: 0; lineNumber: 15; isPropertyConstant: true }
    })"));

    // OpaqueWithRegisteredBase is also only used as a property type and thus opaque.
    QVERIFY(qmltypesData.contains(R"(Component {
        isTypeOpaque: true
        file: "opaquetypes.h"
        lineNumber: 48
        name: "OpaqueWithRegisteredBase"
        accessSemantics: "reference"
        prototype: "RegisteredBase"
        Property { name: "w"; type: "int"; index: 0; lineNumber: 51; isPropertyConstant: true }
    })"));

    // Its base, however, is a properly registered type. It must therefore appear
    // as a normal, exported type and must not be turned into an opaque type.
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "opaquetypes.h"
        lineNumber: 35
        name: "RegisteredBase"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/RegisteredBase 1.0"]
        exportMetaObjectRevisions: [256]
        Property { name: "r"; type: "int"; index: 0; lineNumber: 39; isPropertyConstant: true }
    })"));

    // OpaqueSharingBase is opaque, and it derives from SharedBase. On its own that
    // would make SharedBase opaque as well.
    QVERIFY(qmltypesData.contains(R"(Component {
        isTypeOpaque: true
        file: "opaquetypes.h"
        lineNumber: 74
        name: "OpaqueSharingBase"
        accessSemantics: "reference"
        prototype: "SharedBase"
        Property { name: "os"; type: "int"; index: 0; lineNumber: 77; isPropertyConstant: true }
    })"));

    // However, SharedBase is also the base of the registered RegisteredSharingBase.
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "opaquetypes.h"
        lineNumber: 86
        name: "RegisteredSharingBase"
        accessSemantics: "reference"
        prototype: "SharedBase"
        exports: ["QmlTypeRegistrarTest/RegisteredSharingBase 1.0"]
        exportMetaObjectRevisions: [256]
        Property { name: "rs"; type: "int"; index: 0; lineNumber: 90; isPropertyConstant: true }
    })"));

    // Since a registered type derives from it, SharedBase must not be opaque even
    // though an opaque type derives from it, too. It has to be registered normally.
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "opaquetypes.h"
        lineNumber: 61
        name: "SharedBase"
        accessSemantics: "reference"
        prototype: "QObject"
        Property { name: "s"; type: "int"; index: 0; lineNumber: 64; isPropertyConstant: true }
    })"));
}

void tst_qmltyperegistrar::enumsExplicitlyScoped()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 879
        name: "EnumsExplicitlyScoped"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/EnumsExplicitlyScoped 1.0"]
        enforcesScopedEnums: true
        exportMetaObjectRevisions: [256]
    })"));
}

void tst_qmltyperegistrar::namespacedExtracted()
{
    // Make sure that the foreign type declaration is in the namespace "nnn"
    static_assert(std::is_same_v<
        decltype(nnn::NamespacedForeign::staticMetaObject),
        const QMetaObject
    >);

    QQmlEngine engine;
    QQmlComponent c(&engine, "Namespaced", "Namespaced");
    QVERIFY(c.isReady());
    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());
}

void tst_qmltyperegistrar::derivedFromInvisible()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 886
        name: "DerivedFromInvisible"
        accessSemantics: "reference"
        prototype: "InvisibleBase"
        exports: ["QmlTypeRegistrarTest/DerivedFromInvisible 1.0"]
        exportMetaObjectRevisions: [256]
        Property {
            name: "b"
            type: "int"
            read: "b"
            index: 0
            lineNumber: 890
            isReadonly: true
            isPropertyConstant: true
        }
    })"));
}

void tst_qmltyperegistrar::foreignFileAndLinePointsToNonForeign()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 938
        resolvedFile: "mytype.h"
        lineNumberInResolvedFile: 10
        name: "MyType"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/ForeignFromAnotherFile 1.0"]
)"));
}

void tst_qmltyperegistrar::foreignNamespacedWithEnum()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 910
        resolvedFile: "tst_qmltyperegistrar.h"
        lineNumberInResolvedFile: 900
        name: "F::ForeignQObject"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: ["QmlTypeRegistrarTest/ForeignQObject 1.0"]
        isCreatable: false
        exportMetaObjectRevisions: [256]
        Enum {
            name: "Enum"
            isScoped: true
            lineNumber: 903
            values: ["ValueA", "ValueB"]
        }
    })"));
}

void tst_qmltyperegistrar::splitTokenQmlForeign()
{
    QVERIFY(qmltypesData.contains(R"(Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 953
        name: "QList<SplitTokenQmlForeignStruct>"
        accessSemantics: "none"
    }
)"));
    QVERIFY(!qmltypesData.contains("QList < SplitTokenQmlForeignStruct >"));
}

void tst_qmltyperegistrar::multiWordQmlForeign()
{
    QVERIFY(qmltypesData.contains(R"(    Component {
        file: "tst_qmltyperegistrar.h"
        lineNumber: 960
        name: "unsigned long long"
        accessSemantics: "none"
    }
)"));
    QVERIFY(!qmltypesData.contains("unsignedlonglong"));
}

void tst_qmltyperegistrar::multiVersion()
{
    Q_ASSERT(QCoreApplication::instance());
    QFile file(QCoreApplication::applicationDirPath()
               + "/MultiVersion/tst_qmltyperegistrar_multi_version.qmltypes");
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray multiVersionData = file.readAll();
    QVERIFY(file.atEnd());
    QCOMPARE(file.error(), QFile::NoError);

    QVERIFY(multiVersionData.contains(R"(Component {
        file: "multiversion.h"
        lineNumber: 9
        name: "MultiVersion"
        accessSemantics: "reference"
        prototype: "QObject"
        exports: [
            "MultiVersion/Multi 1.4",
            "MultiVersion/Version 1.4",
            "MultiVersion/Multi 2.0",
            "MultiVersion/Version 2.0",
            "MultiVersion/Multi 6.0",
            "MultiVersion/Version 6.0"
        ]
        exportMetaObjectRevisions: [260, 260, 512, 512, 1536, 1536]
    })"));
}

void tst_qmltyperegistrar::mergeQtConfImportPathOrder()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const auto writeFile = [](const QString &path, const QString &contents) {
        QFile file(path);
        if (!file.open(QFile::WriteOnly | QFile::Text))
            return false;
        const QByteArray utf8 = contents.toUtf8();
        return file.write(utf8) == utf8.size();
    };

    // The QML engine resolves a module against its import paths in order, using the
    // first match, so the order the roots are listed in has to survive the merge.
    // Repeating a root also pins that de-duplication keeps the first occurrence.
    const QString first = dir.filePath(QStringLiteral("first"));
    const QString second = dir.filePath(QStringLiteral("second"));
    const QString third = dir.filePath(QStringLiteral("third"));

    const QString partsDir = dir.filePath(QStringLiteral("parts"));
    QVERIFY(QDir().mkpath(partsDir));
    const QString partFile = partsDir + QLatin1String("/app_qt.part.conf");
    QVERIFY(writeFile(partFile, first + QLatin1Char('\n') + second + QLatin1Char('\n')
                              + first + QLatin1Char('\n') + third + QLatin1Char('\n')));

    const QString qtConfFile = dir.filePath(QStringLiteral("qt.conf"));
    const QString listFile = dir.filePath(QStringLiteral("parts.txt"));
    const QString mergedPathsFile = dir.filePath(QStringLiteral("merged.txt"));
    QVERIFY(writeFile(listFile, partFile + QLatin1Char('\n')));
    QVERIFY(writeFile(mergedPathsFile,
                      partFile + QLatin1Char(';') + qtConfFile + QLatin1Char('\n')));

    QCOMPARE(mergeQtConfFiles(listFile, mergedPathsFile), EXIT_SUCCESS);

    QFile qtConf(qtConfFile);
    QVERIFY(qtConf.open(QFile::ReadOnly | QFile::Text));
    const QStringList lines =
            QString::fromUtf8(qtConf.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    // The private marker that the install-time QML deployment uses to tell a
    // generated qt.conf apart from one placed there by the user.
    QVERIFY(lines.contains(QLatin1String("MergeQtConf = true")));

    const QLatin1String importsPrefix("QmlImports = ");
    QString imports;
    bool foundImports = false;
    for (const QString &line : lines) {
        if (line.startsWith(importsPrefix)) {
            imports = line.sliced(importsPrefix.size());
            foundImports = true;
            break;
        }
    }
    QVERIFY2(foundImports, "no QmlImports entry in the generated qt.conf");

    QCOMPARE(imports.split(QLatin1Char(',')), QStringList({ first, second, third }));
}

void tst_qmltyperegistrar::lowercaseEnumWarning()
{
    QmlTypeRegistrar r;
    QString moduleName = "tstmodule";
    QString targetNamespace = "tstnamespace";
    r.setModuleNameAndNamespace(moduleName, targetNamespace);

    MetaTypesJsonProcessor processor(true);
    QVERIFY(processor.processTypes({ ":/lowercaseEnum.json" }));
    processor.postProcessTypes();

    QList<MetaType> types = processor.types();
    QList<MetaType> typesforeign = processor.foreignTypes();
    r.setTypes(types, typesforeign, { });

    const auto expectWarning = [](const char *message) {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(message));
    };

    expectWarning("Warning: lowercaseEnum.h:: QML type 'lowercaseType' starts with a lowercase letter and exports enums, which are not accessible from QML or JavaScript.");

    QString outputData;
    QTextStream output(&outputData, QIODeviceBase::ReadWrite);
    r.write(output, "tst_qmltyperegistrar_qmltyperegistrations.cpp");
}

void tst_qmltyperegistrar::lowercaseNamespaceEnumNoWarning()
{
    // The class lives in a lowercase C++ namespace, but its own name (and thus the
    // auto-derived QML element name) starts with an uppercase letter. The namespace
    // casing must not trigger the "starts with a lowercase letter" warning.
    QTest::failOnWarning();

    QmlTypeRegistrar r;
    QString moduleName = "tstmodule";
    QString targetNamespace = "tstnamespace";
    r.setModuleNameAndNamespace(moduleName, targetNamespace);

    MetaTypesJsonProcessor processor(true);
    QVERIFY(processor.processTypes({ ":/lowercaseNamespaceEnum.json" }));
    processor.postProcessTypes();

    QList<MetaType> types = processor.types();
    QList<MetaType> typesforeign = processor.foreignTypes();
    r.setTypes(types, typesforeign, { });

    QString outputData;
    QTextStream output(&outputData, QIODeviceBase::ReadWrite);
    r.write(output, "tst_qmltyperegistrar_qmltyperegistrations.cpp");
}

#ifdef QT_QMLJSROOTGEN_PRESENT
void tst_qmltyperegistrar::verifyJsRoot()
{
#if !QT_CONFIG(qml_xml_http_request)
    QSKIP("root types are inconsistent if feature has been disabled - QTBUG-138605");
#endif
    QProcess process;

    QTemporaryDir dir;

    QProcess jsrootProcess;
    connect(&jsrootProcess, &QProcess::errorOccurred,
            this, [&jsrootProcess](QProcess::ProcessError error) {
        qWarning() << error << jsrootProcess.errorString();
    });
    jsrootProcess.setWorkingDirectory(dir.path());
    jsrootProcess.start(m_qmljsrootgenPath, {"jsroot.json"});

    jsrootProcess.waitForFinished();

    QCOMPARE(jsrootProcess.exitStatus(), QProcess::NormalExit);
    QCOMPARE(jsrootProcess.exitCode(), 0);

    QString currentJsRootContent, generatedJsRootContent;

    QFile currentJsRoot(":/qt-project.org/meta_types/jsroot_metatypes.json");
    QVERIFY(currentJsRoot.open(QFile::ReadOnly | QIODevice::Text));
    currentJsRootContent = QString::fromUtf8(currentJsRoot.readAll());
    currentJsRoot.close();

    QFile generatedJsRoot(dir.path() + QDir::separator() + "jsroot.json");
    QVERIFY(generatedJsRoot.open(QFile::ReadOnly | QIODevice::Text));
    generatedJsRootContent = QString::fromUtf8(generatedJsRoot.readAll());
    generatedJsRoot.close();

           // If any of the following asserts fail you need to update
           // src/qmltyperegistrar/jsroot_metatypes.json to reflect the changes.
           // You can generate the jsroot metatypes with qmljsrootgen.
    QStringList currentLines = currentJsRootContent.split(QLatin1Char('\n'));
    QStringList generatedLines = generatedJsRootContent.split(QLatin1Char('\n'));

    QCOMPARE(currentLines.size(), generatedLines.size());

    for (qsizetype i = 0; i < currentLines.size(); i++) {
        QCOMPARE(currentLines[i], generatedLines[i]);
    }
}

#endif

QTEST_MAIN(tst_qmltyperegistrar)
