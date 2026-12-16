// Copyright (C) 2016 Canonical Limited and/or its subsidiary(-ies).
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <private/qmlutils_p.h>
#include <private/qqmlcomponent_p.h>
#include <private/qqmldata_p.h>
#include <private/qqmlengine_p.h>
#include <private/qqmlfileselector_p.h>
#include <private/qqmlirbuilder_p.h>
#include <private/qqmlmetatype_p.h>
#include <private/qqmltypedata_p.h>
#include <private/qqmltypeloader_p.h>
#include <private/testhttpserver_p.h>

#include <QtTest/qtest.h>

#include <QtQml/qqmlapplicationengine.h>
#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/qqmlfile.h>
#include <QtQml/qqmlnetworkaccessmanagerfactory.h>

#include <QtQuick/qquickitem.h>
#include <QtQuick/qquickview.h>

#include <QtCore/qfileinfo.h>
#include <QtCore/qlibraryinfo.h>
#include <QtCore/qmutex.h>
#include <QtCore/qrandom.h>
#include <QtCore/qtimer.h>

#if QT_CONFIG(process)
#include <QtCore/qprocess.h>
#endif

#include <QtCore/qresource.h>
#include <QtCore/qscopeguard.h>

#include <algorithm>

class tst_QQMLTypeLoader : public QQmlDataTest
{
    Q_OBJECT

public:
    tst_QQMLTypeLoader();

private slots:
    void testLoadComplete();
    void loadComponentSynchronously();
    void trimCache();
    void trimCache2();
    void trimCache3();
    void keepSingleton();
    void keepRegistrations();
    void importAndDestroy();
    void intercept();
    void redirect();
    void interceptSingletonsOnce();
    void qmlSingletonWithinModule();
    void multiSingletonModule();
    void multiSingletonModuleNoWarning();
    void implicitComponentModule();
    void customDiskCachePath();
    void qrcRootPathUrl();
    void implicitImport();
    void compositeSingletonCycle();
    void declarativeCppType();
    void circularDependency();
    void declarativeCppAndQmlDir();
    void signalHandlersAreCompatible();
    void loadTypeOnShutdown();
    void floodTypeLoaderEventQueue();
    void doNotRetainQmlTypeAcrossEngines();
    void loadLocalTypesAfterRemoteFails();
    void populateDirectoryCache();
    void resourceRegistrationInvalidatesCache();
    void removeFromCache();

    void fileExistsCorrectness_data();
    void fileExistsCorrectness();
    void cleanFilePathCorrectness_data();
    void cleanFilePathCorrectness();
    void addImportPathDuringAsyncLoad();
    void addImportPathFromStatusChanged();
    void urlNotRepresentableAsLocalFile_data();
    void urlNotRepresentableAsLocalFile();

private:
    void checkSingleton(const QString & dataDirectory);
    void addFileSystemAndResourceRows();
};

tst_QQMLTypeLoader::tst_QQMLTypeLoader()
    : QQmlDataTest(QT_QMLTEST_DATADIR)
{
}

void tst_QQMLTypeLoader::testLoadComplete()
{
#ifdef Q_OS_ANDROID
    QSKIP("Loading dynamic plugins does not work on Android");
#endif
    if (!QLibraryInfo::isSharedBuild())
        QSKIP("Loads a QML module plugin at runtime, which needs a shared build");
    std::unique_ptr<QQuickView> window = std::make_unique<QQuickView>();
    window->engine()->addImportPath(QT_TESTCASE_BUILDDIR);
    qDebug() << window->engine()->importPathList();
    window->setGeometry(0,0,240,320);
    window->setSource(testFileUrl("test_load_complete.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.get()));

    QObject *rootObject = window->rootObject();
    QTRY_VERIFY(rootObject != nullptr);
    QTRY_COMPARE(rootObject->property("created").toInt(), 2);
    QTRY_COMPARE(rootObject->property("loaded").toInt(), 2);
}

void tst_QQMLTypeLoader::loadComponentSynchronously()
{
    QQmlEngine engine;
    const QUrl url = testFileUrl("load_synchronous.qml");
#if QT_CONFIG(qml_type_loader_thread)
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(
                             QLatin1String(".*nonprotocol::1:1: QtObject is not a type.*")));
#else
    QTest::ignoreMessage(
            QtWarningMsg,
            qPrintable(
                    url.toString()
                    + QLatin1String(":10: Error: Qt.createQmlObject(): Failed to force synchronous "
                                    "loading of asynchronous URL 'nonprotocol:'")));
#endif
    QQmlComponent component(&engine, url);
    QScopedPointer<QObject> o(component.create());
    QVERIFY(o);
}

void tst_QQMLTypeLoader::trimCache()
{
    QQmlEngine engine;
    QQmlTypeLoader *loader = QQmlTypeLoader::get(&engine);
    QList<QQmlTypeData *> releaseLater;
    QList<QV4::CompiledData::CompilationUnit *> releaseCompilationUnitLater;
    for (int i = 0; i < 256; ++i) {
        QUrl url = testFileUrl("trim_cache.qml");
        url.setQuery(QString::number(i));

        QQmlTypeData *data = loader->getType(url).take();

        // Backup source code should be dropped right after loading, even without cache trimming.
        QVERIFY(!data->backupSourceCode().isValid());

        // Run an event loop to receive the callback that release()es.
        QTRY_COMPARE(data->count(), 2);

        // keep references to some of them so that they aren't trimmed. References to either the
        // QQmlTypeData or its compiledData() should prevent the trimming.
        if (i % 10 == 0) {
            // keep ref on data, don't add ref on data->compiledData()
            releaseLater.append(data);
        } else if (i % 5 == 0) {
            data->compilationUnit()->addref();
            releaseCompilationUnitLater.append(data->compilationUnit());
            data->release();
        } else {
            data->release();
        }
    }

    for (int i = 0; i < 256; ++i) {
        QUrl url = testFileUrl("trim_cache.qml");
        url.setQuery(QString::number(i));
        if (i % 5 == 0)
            QVERIFY(loader->isTypeLoaded(url));
        else if (i < 128)
            QVERIFY(!loader->isTypeLoaded(url));
        // The cache is free to keep the others.
    }

    for (auto *data : std::as_const(releaseCompilationUnitLater))
        data->release();

    for (auto *data : std::as_const(releaseLater))
        data->release();
}

void tst_QQMLTypeLoader::trimCache2()
{
    QScopedPointer<QQuickView> window(new QQuickView());
    window->setSource(testFileUrl("trim_cache2.qml"));
    QQmlTypeLoader *loader = QQmlTypeLoader::get(window->engine());
    // in theory if gc has already run this could be false
    // QCOMPARE(loader.isTypeLoaded(testFileUrl("MyComponent2.qml")), true);
    window->engine()->collectGarbage();
    QTest::qWait(1);    // force event loop
    window->engine()->trimComponentCache();
    QCOMPARE(loader->isTypeLoaded(testFileUrl("MyComponent2.qml")), false);
}

// test trimming the cache of an item that contains sub-items created via incubation
void tst_QQMLTypeLoader::trimCache3()
{
    QScopedPointer<QQuickView> window(new QQuickView());
    window->setSource(testFileUrl("trim_cache3.qml"));
    QQmlTypeLoader *loader = QQmlTypeLoader::get(window->engine());
    QCOMPARE(loader->isTypeLoaded(testFileUrl("ComponentWithIncubator.qml")), true);

    QQmlProperty::write(window->rootObject(), "source", QString());

    // handle our deleteLater and cleanup
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
    window->engine()->collectGarbage();

    window->engine()->trimComponentCache();

    QCOMPARE(loader->isTypeLoaded(testFileUrl("ComponentWithIncubator.qml")), false);
}

void tst_QQMLTypeLoader::checkSingleton(const QString &dataDirectory)
{
    QQmlEngine engine;
    engine.addImportPath(dataDirectory);
    QQmlComponent component(&engine);
    component.setData("import ClusterDemo 1.0\n"
                      "import QtQuick 2.6\n"
                      "import \"..\"\n"
                      "Item { property int t: ValueSource.something }",
                      testFileUrl("abc/Xyz.qml"));
    QVERIFY2(component.status() == QQmlComponent::Ready, qPrintable(component.errorString()));
    QScopedPointer<QObject> o(component.create());
    QVERIFY(o.data());
    QCOMPARE(o->property("t").toInt(), 10);
}

void tst_QQMLTypeLoader::keepSingleton()
{
    qmlRegisterSingletonType(testFileUrl("ValueSource.qml"), "ClusterDemo", 1, 0, "ValueSource");
    checkSingleton(dataDirectory());
    QQmlMetaType::freeUnusedTypesAndCaches();
    checkSingleton(dataDirectory());
}

class TestObject : public QObject
{
    Q_OBJECT
public:
    TestObject(QObject *parent = nullptr) : QObject(parent) {}
};

QML_DECLARE_TYPE(TestObject)

static void verifyTypes(bool shouldHaveTestObject, bool shouldHaveFast)
{
    bool hasTestObject = false;
    bool hasFast = false;
    for (const QQmlType &type : QQmlMetaType::qmlAllTypes()) {
        if (type.elementName() == QLatin1String("Fast"))
            hasFast = true;
        else if (type.elementName() == QLatin1String("TestObject"))
            hasTestObject = true;
    }
    QCOMPARE(hasTestObject, shouldHaveTestObject);
    QCOMPARE(hasFast, shouldHaveFast);
}

void tst_QQMLTypeLoader::keepRegistrations()
{
    verifyTypes(false, false);
    qmlRegisterType<TestObject>("Test", 1, 0, "TestObject");
    verifyTypes(true, false);

    {
        QQmlEngine engine;
        engine.addImportPath(dataDirectory());
        QQmlComponent component(&engine);
        component.setData("import Fast 1.0\nFast {}", QUrl());
        QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8().constData());
        QCOMPARE(component.status(), QQmlComponent::Ready);
        QScopedPointer<QObject> o(component.create());
        QVERIFY(o.data());
        verifyTypes(true, true);
    }

    verifyTypes(true, false); // Fast is gone again, even though an event was still scheduled.
    QQmlMetaType::freeUnusedTypesAndCaches();
    verifyTypes(true, false); // qmlRegisterType creates an undeletable type.
}

class NetworkReply : public QNetworkReply
{
public:
    NetworkReply()
    {
        open(QIODevice::ReadOnly);
    }

    void setData(const QByteArray &data)
    {
        if (isFinished())
            return;
        m_buffer = data;
        emit readyRead();
        setFinished(true);
        emit finished();
    }

    void fail()
    {
        if (isFinished())
            return;
        m_buffer.clear();
        setError(ContentNotFoundError, "content not found");
        emit errorOccurred(ContentNotFoundError);
        setFinished(true);
        emit finished();
    }

    qint64 bytesAvailable() const override
    {
        return m_buffer.size();
    }

    qint64 readData(char *data, qint64 maxlen) override
    {
        if (m_buffer.size() < maxlen)
            maxlen = m_buffer.size();
        std::memcpy(data, m_buffer.data(), maxlen);
        m_buffer.remove(0, maxlen);
        return maxlen;
    }

    void abort() override
    {
        if (isFinished())
            return;
        m_buffer.clear();
        setFinished(true);
        emit finished();
    }

private:
    QByteArray m_buffer;
};

class NetworkAccessManager : public QNetworkAccessManager
{
    Q_OBJECT
public:

    NetworkAccessManager(QObject *parent) : QNetworkAccessManager(parent)
    {
    }

    QNetworkReply *createRequest(Operation op, const QNetworkRequest &request,
                                 QIODevice *outgoingData) override
    {
        QUrl url = request.url();
        QString scheme = url.scheme();
        if (op != GetOperation || !scheme.endsWith("+debug"))
            return QNetworkAccessManager::createRequest(op, request, outgoingData);

        scheme.chop(sizeof("+debug") - 1);
        url.setScheme(scheme);

        NetworkReply *reply = new NetworkReply;
        QString filename = QQmlFile::urlToLocalFileOrQrc(url);
        QTimer::singleShot(QRandomGenerator::global()->bounded(20), reply,
                           [this, reply, filename]() {
            if (filename.isEmpty()) {
                reply->fail();
            } else {
                QFile file(filename);
                if (file.open(QIODevice::ReadOnly)) {
                    emit loaded(filename);
                    reply->setData(transformQmldir(filename, file.readAll()));
                } else
                    reply->fail();
            }
        });
        return reply;
    }

    QByteArray transformQmldir(const QString &filename, const QByteArray &content)
    {
        if (!filename.endsWith("/qmldir"))
            return content;

        // Make qmldir plugin paths absolute, so that we don't try to load them over the network
        QByteArray result;
        QByteArray path = filename.toUtf8();
        path.chop(sizeof("qmldir") - 1);
        for (QByteArray line : content.split('\n')) {
            if (line.isEmpty())
                continue;
            QList<QByteArray> segments = line.split(' ');
            if (segments.startsWith("optional")) {
                result.append("optional ");
                segments.removeFirst();
            }
            if (segments.startsWith("plugin")) {
                if (segments.size() == 2) {
                    segments.append(path);
                } else if (segments.size() == 3) {
                    if (!segments[2].startsWith('/'))
                        segments[2] = path + segments[2];
                } else {
                    // Invalid plugin declaration. Ignore
                }
                result.append(segments.join(' '));
            } else {
                result.append(line);
            }
            result.append('\n');
        }
        return result;
    }

signals:
    void loaded(const QString &filename);
};

class NetworkAccessManagerFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QStringList loadedFiles;

    QNetworkAccessManager *create(QObject *parent) override
    {
        NetworkAccessManager *manager = new NetworkAccessManager(parent);
        QObject::connect(manager, &NetworkAccessManager::loaded,
                         manager, [this](const QString &filename) {
            loadedFiles.append(filename);
        });
        return manager;
    }
};

class ManualRedirectNetworkAccessManagerFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QStringList loadedFiles;

    QNetworkAccessManager *create(QObject *parent) override
    {
        NetworkAccessManager *manager = new NetworkAccessManager(parent);
        manager->setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
        return manager;
    }
};

class UrlInterceptor : public QQmlAbstractUrlInterceptor
{
public:
    QUrl intercept(const QUrl &path, DataType type) override
    {
        Q_UNUSED(type);
        if (!QQmlFile::isLocalFile(path))
            return path;

        QUrl result = path;
        QString scheme = result.scheme();
        if (!scheme.endsWith("+debug"))
            result.setScheme(scheme + "+debug");
        return result;
    }
};

void tst_QQMLTypeLoader::importAndDestroy()
{
#if defined Q_OS_ANDROID || defined Q_OS_IOS
    QSKIP("Data directory is not in the host file system on Android and iOS");
#endif
    if (!QLibraryInfo::isSharedBuild())
        QSKIP("Loads a QML module plugin at runtime, which needs a shared build");
    qmlClearTypeRegistrations();

    QQmlEngine engine;
    NetworkAccessManagerFactory factory;
    engine.setNetworkAccessManagerFactory(&factory);
    QQmlComponent component(&engine);

    // We redirect the import through the network access manager to make it asynchronous.
    // Otherwise the type loader will just directly call back into the main thread and we
    // won't get a chance to do mischief before initializeEngine gets called for the "Slow"
    // module. Note that the "Slow" module needs to be loaded from a "local" URL since plugins
    // can only be loaded locally.

    // Detour through testFileUrl to get the path right on windows ('C:' and things like that)
    QUrl url = testFileUrl("SlowImporter");
    url.setScheme(url.scheme() + QLatin1String("+debug"));

    component.setData(QString::fromLatin1(R"(
        import '%1'
        A {}
    )").arg(url.toString()).toUtf8(), QUrl());

    while (!QQmlMetaType::qmlType(
                    QStringLiteral("SlowStuff"), QStringLiteral("Slow"), QTypeRevision())
                    .isValid()) {
        // busy wait for type to be registered
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
#if !QT_CONFIG(qml_type_loader_thread)
        // The loading takes place on the main thread. Nudge it along by processing events.
        QCoreApplication::processEvents();
#endif
    }

    // Now the type loader thread is likely waiting for the main thread to process the
    // initializeEngine callback. We destroy the engine here to trigger the situation where the main
    // thread needs to wake the type loader thread one more time to process the isShutdown flag.
    // If it fails to do so, the type loader thread waits indefinitely for the main thread and the
    // engine dtor in turn waits indefinitely for the type loader thread to terminate.

    // The point of this test is that it _should not_ deadlock here.
}

void tst_QQMLTypeLoader::intercept()
{
#ifdef Q_OS_ANDROID
    QSKIP("Loading dynamic plugins does not work on Android");
#endif
    if (!QLibraryInfo::isSharedBuild())
        QSKIP("Loads the Slow QML module plugin at runtime, which needs a shared build");
    qmlClearTypeRegistrations();

    QQmlEngine engine;
    engine.addImportPath(dataDirectory());
    engine.addImportPath(QT_TESTCASE_BUILDDIR);

    UrlInterceptor interceptor;
    NetworkAccessManagerFactory factory;

    engine.addUrlInterceptor(&interceptor);
    engine.setNetworkAccessManagerFactory(&factory);

    QQmlComponent component(&engine, testFileUrl("test_intercept.qml"));

    QVERIFY(component.status() != QQmlComponent::Ready);
    QTRY_VERIFY2(component.status() == QQmlComponent::Ready,
                 component.errorString().toUtf8().constData());

    QScopedPointer<QObject> o(component.create());
    QVERIFY(o.data());

    QTRY_COMPARE(o->property("created").toInt(), 2);
    QTRY_COMPARE(o->property("loaded").toInt(), 2);

    QVERIFY(factory.loadedFiles.size() >= 6);
    QVERIFY(factory.loadedFiles.contains(dataDirectory() + "/test_intercept.qml"));
    QVERIFY(factory.loadedFiles.contains(dataDirectory() + "/Intercept.qml"));
    QVERIFY(factory.loadedFiles.contains(dataDirectory() + "/Fast/qmldir"));
    QVERIFY(factory.loadedFiles.contains(dataDirectory() + "/Fast/Fast.qml"));
    QVERIFY(factory.loadedFiles.contains(dataDirectory() + "/GenericView.qml"));
    QVERIFY(std::any_of(factory.loadedFiles.cbegin(), factory.loadedFiles.cend(),
                        [](const QString &file) {
                            return file.endsWith(QLatin1String("/Slow/qmldir"));
                        }));
}

class CountingInterceptor : public QQmlAbstractUrlInterceptor
{
public:
    QUrl intercept(const QUrl &url, DataType type) override
    {
        if (type == QmlFile) {
            const QMutexLocker locker(&mutex);
            ++counts[url.fileName()];
        }
        return url;
    }

    int count(const QString &fileName) const
    {
        const QMutexLocker locker(&mutex);
        return counts.value(fileName);
    }

private:
    mutable QMutex mutex;
    QHash<QString, int> counts;
};

void tst_QQMLTypeLoader::interceptSingletonsOnce()
{
    CountingInterceptor counter;
    QQmlEngine engine;

    // Add the counter first, so that it sees the URLs before the file selector changes them.
    engine.addUrlInterceptor(&counter);
    QQmlFileSelector selector(&engine);
    selector.setExtraSelectors({ QStringLiteral("sel") });

    QQmlComponent component(&engine, testFileUrl("singletonInterception/Main.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    std::unique_ptr<QObject> o(component.create());
    QVERIFY(o);
    QCOMPARE(o->property("names").toString(), QLatin1String("Plain selected"));

    // Each document resolves all the singletons of the directory. Only the first resolution
    // and the creation of the singleton should run the interceptors. The singleton is created
    // from its already intercepted URL, which is not in the type cache. That costs one more
    // interception for singletons that are actually changed by an interceptor.
    // TODO: Adjust this when we clean up the typeCache to be keyed by non-intercepted URLs only.
    QCOMPARE_LE(counter.count(QStringLiteral("Plain.qml")), 2);
    QCOMPARE_LE(counter.count(QStringLiteral("Selected.qml")), 3);
}

void tst_QQMLTypeLoader::redirect()
{
    TestHTTPServer server;
    QVERIFY2(server.listen(), qPrintable(server.errorString()));
    QVERIFY(server.serveDirectory(dataDirectory()));
    server.addRedirect("Base.qml", server.urlString("/redirected/Redirected.qml"));

    ManualRedirectNetworkAccessManagerFactory factory;
    QQmlEngine engine;
    engine.setNetworkAccessManagerFactory(&factory);
    QQmlComponent component(&engine);
    component.loadUrl(server.url("/Load.qml"), QQmlComponent::Asynchronous);
    QTRY_VERIFY2(component.isReady(), qPrintable(component.errorString()));

    QScopedPointer<QObject> object {component.create()};
    QTRY_COMPARE(object->property("xy").toInt(), 323232);
}

void tst_QQMLTypeLoader::qmlSingletonWithinModule()
{
    qmlClearTypeRegistrations();
    QQmlEngine engine;
    qmlRegisterSingletonType(testFileUrl("Singleton.qml"), "modulewithsingleton", 1, 0, "Singleton");

    QQmlComponent component(&engine, testFileUrl("singletonuser.qml"));
    QCOMPARE(component.status(), QQmlComponent::Ready);
    QScopedPointer<QObject> obj(component.create());
    QVERIFY(!obj.isNull());
    QVERIFY(obj->property("ok").toBool());
}

static void checkCleanCacheLoad(const QString &testCase)
{
    // QProcess is restricted on Android 8+ (exec from outside nativeLibraryDir is blocked).
    // See QTBUG-133037. In practice unreachable on Android: the test suite is not built
    // there (QT_FEATURE_private_tests=OFF).
#if QT_CONFIG(process) && !defined(Q_OS_ANDROID) && !defined(Q_OS_OHOS) && !defined(Q_OS_HARMONY)
    const char *skipKey = "QT_TST_QQMLTYPELOADER_SKIP_MISMATCH";
    if (qEnvironmentVariableIsSet(skipKey))
        return;
    for (int i = 0; i < 5; ++i) {
        QProcess child;
        child.setProgram(QCoreApplication::applicationFilePath());
        child.setArguments(QStringList(testCase));
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QLatin1String("QT_LOGGING_RULES"), QLatin1String("qt.qml.diskcache.debug=true"));
        env.insert(QLatin1String(skipKey), QLatin1String("1"));
        child.setProcessEnvironment(env);
        child.start();
        QVERIFY(child.waitForFinished());
        QCOMPARE(child.exitCode(), 0);
        QVERIFY(!child.readAllStandardOutput().contains("Checksum mismatch for cached version"));
        QVERIFY(!child.readAllStandardError().contains("Checksum mismatch for cached version"));
    }
#else
    Q_UNUSED(testCase);
#endif
}

void tst_QQMLTypeLoader::multiSingletonModule()
{
    qmlClearTypeRegistrations();
    QQmlEngine engine;
    engine.addImportPath(testFile("imports"));

    qmlRegisterSingletonType(testFileUrl("CppRegisteredSingleton1.qml"), "cppsingletonmodule",
                             1, 0, "CppRegisteredSingleton1");
    qmlRegisterSingletonType(testFileUrl("CppRegisteredSingleton2.qml"), "cppsingletonmodule",
                             1, 0, "CppRegisteredSingleton2");

    QQmlComponent component(&engine, testFileUrl("multisingletonuser.qml"));
    QCOMPARE(component.status(), QQmlComponent::Ready);
    QScopedPointer<QObject> obj(component.create());
    QVERIFY(!obj.isNull());
    QVERIFY(obj->property("ok").toBool());

    checkCleanCacheLoad(QLatin1String("multiSingletonModule"));
}

void tst_QQMLTypeLoader::multiSingletonModuleNoWarning()
{
    // Should not warn about a "cyclic" dependency between the singletons
    QTest::failOnWarning(QRegularExpression(".*"));

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("imports/multisingletonmodule/a.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    QScopedPointer<QObject> o(component.create());
    QVERIFY(!o.isNull());
}

void tst_QQMLTypeLoader::implicitComponentModule()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("implicitcomponent.qml"));
    QCOMPARE(component.status(), QQmlComponent::Ready);
    QScopedPointer<QObject> obj(component.create());
    QVERIFY(!obj.isNull());

    checkCleanCacheLoad(QLatin1String("implicitComponentModule"));
}

void tst_QQMLTypeLoader::customDiskCachePath()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_OHOS) || defined(Q_OS_HARMONY)
    QSKIP("Cannot launch external process on this platform");
#endif

#if QT_CONFIG(process)
    const char *skipKey = "QT_TST_QQMLTYPELOADER_SKIP_MISMATCH";
    if (qEnvironmentVariableIsSet(skipKey)) {
        QQmlEngine engine;
        QQmlComponent component(&engine, testFileUrl("Base.qml"));
        QCOMPARE(component.status(), QQmlComponent::Ready);
        QScopedPointer<QObject> obj(component.create());
        QVERIFY(!obj.isNull());
        return;
    }

    QTemporaryDir dir;
    QProcess child;
    child.setProgram(QCoreApplication::applicationFilePath());
    child.setArguments(QStringList(QLatin1String("customDiskCachePath")));
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QLatin1String(skipKey), QLatin1String("1"));
    env.insert(QLatin1String("QML_DISK_CACHE_PATH"), dir.path());
    child.setProcessEnvironment(env);
    child.start();
    QVERIFY(child.waitForFinished());
    QCOMPARE(child.exitCode(), 0);
    QDir cacheDir(dir.path());
    QVERIFY(!cacheDir.isEmpty());
#endif
}

void tst_QQMLTypeLoader::qrcRootPathUrl()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("qrcRootPath.qml"));
    QCOMPARE(component.status(), QQmlComponent::Ready);
}

void tst_QQMLTypeLoader::implicitImport()
{
    QQmlEngine engine;
    engine.addImportPath(testFile("imports"));
    {
        QQmlComponent component(&engine, testFileUrl("implicitimporttest.qml"));
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        QScopedPointer<QObject> obj(component.create());
        QVERIFY(!obj.isNull());
    }
    {
        QQmlComponent component(&engine, testFileUrl("implicitautoimporttest.qml"));
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        QScopedPointer<QObject> obj(component.create());
        QVERIFY(!obj.isNull());
    }
    {
        QQmlComponent component(&engine, testFileUrl("implicitversionedimporttest.qml"));
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        QScopedPointer<QObject> obj(component.create());
        QVERIFY(!obj.isNull());
    }

}

void tst_QQMLTypeLoader::compositeSingletonCycle()
{
    TestHTTPServer server;
    QVERIFY2(server.listen(), qPrintable(server.errorString()));
    QVERIFY(server.serveDirectory(dataDirectory()));

    QQmlEngine engine;
    QQmlComponent component(&engine);
    engine.addImportPath(server.baseUrl().toString());
    component.loadUrl(server.url("Com/Orga/Handlers/Handler.qml"), QQmlComponent::Asynchronous);
    QTRY_VERIFY2(component.isReady(), qPrintable(component.errorString()));

    QScopedPointer<QObject> object {component.create()};
    QVERIFY(object);
    QCOMPARE(qvariant_cast<QColor>(object->property("color")), QColorConstants::Black);
}

void tst_QQMLTypeLoader::declarativeCppType()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("declarativeCppType.qml"));
    QCOMPARE(component.status(), QQmlComponent::Ready);
    QScopedPointer<QObject> obj(component.create());
    QVERIFY(!obj.isNull());
}

void tst_QQMLTypeLoader::circularDependency()
{
    QQmlEngine engine;
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Cyclic dependency detected between (.*) and (.*)"));
    QQmlComponent component(&engine, testFileUrl("CircularDependency.qml"));
    QCOMPARE(component.status(), QQmlComponent::Error);
    QVERIFY(component.errorString().contains(QLatin1String("Cyclic dependency detected")));
}

void tst_QQMLTypeLoader::declarativeCppAndQmlDir()
{
    QQmlEngine engine;
    engine.addImportPath("qrc:/");
    QQmlComponent component(&engine, testFileUrl("cppAndQmlDir.qml"));
    QVERIFY2(!component.isError(), qPrintable(component.errorString()));
    QScopedPointer<QObject> root(component.create());
    QCOMPARE(root->objectName(), "Singleton");
}

static void getCompilationUnitAndRuntimeInfo(QQmlRefPointer<QV4::ExecutableCompilationUnit> &unit,
                                             QList<int> &runtimeFunctionIndices, const QUrl &url,
                                             QQmlEngine *engine)
{
    QQmlTypeLoader *loader = QQmlTypeLoader::get(engine);
    auto typeData = loader->getType(url);
    QVERIFY(typeData);
    QVERIFY(!typeData->backupSourceCode().isValid());

    if (typeData->isError()) {
        const auto errors = typeData->errors();
        for (const QQmlError &e : errors)
            qDebug().noquote() << e.toString();
        QVERIFY(!typeData->isError()); // this returns
    }

    unit = engine->handle()->executableCompilationUnit(typeData->compilationUnit());
    QVERIFY(unit);

    const QV4::CompiledData::Unit *unitData = unit->unitData();
    const QV4::CompiledData::Object *root = unitData->qmlUnit()->objectAt(0);
    runtimeFunctionIndices.clear();
    for (const QV4::CompiledData::Binding *b = root->bindingsBegin(), *end = root->bindingsEnd();
         b != end; ++b) {
        if (b->type() == QV4::CompiledData::Binding::Type_Script)
            runtimeFunctionIndices.append(b->value.compiledScriptIndex);
    }
    const quint32_le *functionIdx = root->functionOffsetTable();
    for (uint i = 0; i < root->nFunctions; ++i, ++functionIdx)
        runtimeFunctionIndices.append(*functionIdx);
}

void tst_QQMLTypeLoader::signalHandlersAreCompatible()
{
    QQmlEngine engine;

    QQmlRefPointer<QV4::ExecutableCompilationUnit> unitFromCachegen;
    QList<int> runtimeFunctionIndicesFromCachegen;
    getCompilationUnitAndRuntimeInfo(unitFromCachegen, runtimeFunctionIndicesFromCachegen,
                                     // use qmlcachegen version
                                     QUrl("qrc:/data/compilercompatibility/signalHandlers.qml"),
                                     &engine);
    if (QTest::currentTestFailed())
        return;

    QQmlRefPointer<QV4::ExecutableCompilationUnit> unitFromTypeCompiler;
    QList<int> runtimeFunctionIndicesFromTypeCompiler;
    getCompilationUnitAndRuntimeInfo(unitFromTypeCompiler, runtimeFunctionIndicesFromTypeCompiler,
                                     // use qqmltypecompiler version
                                     testFileUrl("compilercompatibility/signalHandlers.qml"),
                                     &engine);
    if (QTest::currentTestFailed())
        return;

    // this is a "bare minimum" test, but if this succeeds, we could test other
    // things elsewhere
    QCOMPARE(runtimeFunctionIndicesFromCachegen, runtimeFunctionIndicesFromTypeCompiler);
    QCOMPARE(unitFromCachegen->runtimeFunctions.size(),
             unitFromTypeCompiler->runtimeFunctions.size());
    // make sure that units really come from different places (the machinery
    // could in theory be smart enough to figure the qmlcachegen cached
    // version), fairly questionable check but better than nothing
#if defined(Q_OS_ANDROID) || defined(Q_OS_HARMONY) || defined(Q_OS_VXWORKS)
    QSKIP("Test data is embedded as qrc resources on this platform");
#endif
    QVERIFY(unitFromCachegen->url() != unitFromTypeCompiler->url());
}

void tst_QQMLTypeLoader::loadTypeOnShutdown()
{
    bool dead1 = false;
    bool dead2 = false;

    {
        QQmlEngine engine;
        auto good = new QQmlComponent(
                &engine, testFileUrl("doesExist.qml"),
                QQmlComponent::CompilationMode::Asynchronous, &engine);
        QObject::connect(
                good, &QQmlComponent::statusChanged, &engine,
                [&](QQmlComponent::Status) {

            // Must not call this if the engine is already dead.
            QVERIFY(engine.rootContext());

        });

        QObject::connect(good, &QQmlComponent::destroyed, good, [&]() { dead1 = true; });
#if QT_CONFIG(qml_type_loader_thread)
        QVERIFY(good->isLoading());
#else
        QVERIFY(good->isReady());
#endif

        auto bad = new QQmlComponent(
                &engine, testFileUrl("doesNotExist.qml"),
                QQmlComponent::CompilationMode::Asynchronous, &engine);
        QObject::connect(
                bad, &QQmlComponent::statusChanged, &engine,
                [&](QQmlComponent::Status) {

            // Must not call this if the engine is already dead.
            // Must also not leak memory from the events the error produces.
            QVERIFY(engine.rootContext());

        });

        QObject::connect(bad, &QQmlComponent::destroyed, bad, [&]() { dead2 = true; });
#if QT_CONFIG(qml_type_loader_thread)
        QVERIFY(bad->isLoading());
#else
        QVERIFY(bad->isError());
#endif
    }

    QVERIFY(dead1);
    QVERIFY(dead2);
}

void tst_QQMLTypeLoader::floodTypeLoaderEventQueue()
{
    QQmlEngine engine;

    // Flood the typeloader with useless messages.
    for (int i = 0; i < 1000; ++i) {
        QQmlComponent c(&engine);
        c.setData(QString::fromLatin1(R"(
                import "barf:/not/actually/there%1"
                SomeElement {}
            )").arg(i).toUtf8(), QUrl::fromLocalFile(QString::fromLatin1("foo%1.qml").arg(i)));
        QVERIFY(!c.isReady());
        // Should not crash when destrying the QQmlComponent.
    }
}

void tst_QQMLTypeLoader::doNotRetainQmlTypeAcrossEngines()
{
    QQmlEngine engine1;
    QQmlComponent component1(&engine1, testFileUrl("B.qml"));
    QVERIFY2(component1.isReady(), qPrintable(component1.errorString()));

    QQmlEngine engine2;
    QQmlComponent component2(&engine2, testFileUrl("B.qml"));
    QVERIFY2(component2.isReady(), qPrintable(component2.errorString()));

    QQmlEngine engine3;
    QQmlComponent component3(&engine3, testFileUrl("C.qml"));
    QVERIFY2(component3.isReady(), qPrintable(component3.errorString()));

    QQmlComponentPrivate *p1 = QQmlComponentPrivate::get(&component1);
    QVERIFY(p1);
    const auto cu1 = p1->compilationUnit();
    QVERIFY(cu1);

    QQmlComponentPrivate *p2 = QQmlComponentPrivate::get(&component2);
    QVERIFY(p2);
    const auto cu2 = p2->compilationUnit();
    QVERIFY(cu2);

    QQmlComponentPrivate *p3 = QQmlComponentPrivate::get(&component3);
    QVERIFY(p3);
    const auto cu3 = p3->compilationUnit();
    QVERIFY(cu3);

    // The _executable_ CUs are all different
    QVERIFY(cu1 != cu2);
    QVERIFY(cu1 != cu3);
    QVERIFY(cu2 != cu3);

    const auto base1 = cu1->baseCompilationUnit();
    const auto base2 = cu2->baseCompilationUnit();
    const auto base3 = cu3->baseCompilationUnit();

    // Each engine has its own base CU, too
    QVERIFY(base1 != base2);
    QVERIFY(base1 != base3);
    QVERIFY(base2 != base3);

    const QQmlType qmltype1 = base1->qmlType;
    const QMetaObject *mo1 = qmltype1.typeId().metaObject();
    QVERIFY(mo1);

    const QQmlType qmltype3 = base3->qmlType;
    const QMetaObject *mo3 = qmltype3.typeId().metaObject();
    QVERIFY(mo3);

    QVERIFY(mo1 != mo3);

    // The base classes are also different.
    QVERIFY(mo1->superClass() != mo3->superClass());
}

class SingletonTypeExample : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int someProperty READ someProperty WRITE setSomeProperty NOTIFY somePropertyChanged)

public:
    explicit SingletonTypeExample(QObject* parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE int doSomething()
    {
        setSomeProperty(5);
        return m_someProperty;
    }

    int someProperty() const { return m_someProperty; }
    void setSomeProperty(int val) {
        if (m_someProperty != val) {
            m_someProperty = val;
            emit somePropertyChanged(val);
        }
    }

signals:
    void somePropertyChanged(int newValue);

private:
    int m_someProperty = 0;
};

class HttpUrlInterceptor : public QQmlAbstractUrlInterceptor
{
public:
    QUrl intercept(const QUrl &path, DataType type) override
    {
        QUrl result = path;
        if (path.scheme() == "http" && type == QmldirFile)
            result.setFragment("qmldir");
        return result;
    }
};

void tst_QQMLTypeLoader::loadLocalTypesAfterRemoteFails()
{
    std::unique_ptr<SingletonTypeExample> example = std::make_unique<SingletonTypeExample>();
    qmlRegisterSingletonInstance("Qt.example.qobjectSingleton", 1, 0, "MyApi", example.get());

    HttpUrlInterceptor interceptor;
    QQmlEngine engine;
    engine.addUrlInterceptor(&interceptor);
    engine.addImportPath(QString("http:/127.0.0.1/"));

    QQmlComponent component(&engine, testFileUrl("qobjectSingletonUser.qml"));
    QTRY_VERIFY2(component.isReady(), qPrintable(component.errorString()));

    QScopedPointer<QObject> object(component.create());
    QCOMPARE(object->property("someValue").toInt(), 5);
    QCOMPARE(object->property("doneSomething").toInt(), 5);
}

void tst_QQMLTypeLoader::populateDirectoryCache()
{
    QQmlEngine engine;
    QQmlTypeLoader *typeLoader = QQmlTypeLoader::get(&engine);

    // Deliberately confuse it with a double slash
    QVERIFY(typeLoader->directoryExists(dataDirectory() + "//"));

    // One slash used to be required.
    QVERIFY(typeLoader->fileExists(dataDirectory() + '/', "doesExist.qml"));
}

void tst_QQMLTypeLoader::resourceRegistrationInvalidatesCache()
{
    // The type loader's directory cache assumes the file system underneath it does not change.
    // That holds for the local file system but NOT for the qrc file system: a module registers
    // its own resources lazily as it loads, so a ":/..." path that is absent when first probed
    // can appear moments later. If the cache is not invalidated when resources are (un)registered,
    // a negative result cached during the gap is returned forever, and the just-registered file
    // is wrongly considered missing. This is a real correctness problem, independent of any
    // performance optimization.

    const QString rcc = QFINDTESTDATA("lazyresource.rcc");
    QVERIFY2(!rcc.isEmpty(), "lazyresource.rcc was not built");

    const QString dir = QStringLiteral(":/qt_test_lazy_resource");
    const QString file = QStringLiteral("Probe.qml");
    const QString path = dir + u'/' + file;

    // Make sure we start from a clean slate (e.g. if a previous run left it registered).
    QResource::unregisterResource(rcc);
    QVERIFY(!QFileInfo::exists(path));

    QQmlEngine engine;
    QQmlTypeLoader *typeLoader = QQmlTypeLoader::get(&engine);

    // Probe while the resource is absent. This caches a negative entry for the directory.
    QVERIFY(!typeLoader->fileExists(dir, file));
    QVERIFY(typeLoader->cleanFilePath(path).isEmpty());

    // The resource appears (as it would when a module's plugin registers its qrc mid-load).
    QVERIFY(QResource::registerResource(rcc));
    auto unregister = qScopeGuard([&] { QResource::unregisterResource(rcc); });
    QVERIFY(QFileInfo::exists(path)); // sanity: it really is there now

    // A register can only turn "missing" into "present": the type loader must not keep serving
    // the stale "absent" answer it cached above.
    QVERIFY(typeLoader->fileExists(dir, file));
    QCOMPARE(typeLoader->cleanFilePath(path), path);

    // Symmetrically, once the resource is unregistered again, the cached "present" answer must
    // not stick: an unregister can turn "present" back into "missing".
    QVERIFY(QResource::unregisterResource(rcc));
    unregister.dismiss();
    QVERIFY(!QFileInfo::exists(path));
    QVERIFY(!typeLoader->fileExists(dir, file));
    QVERIFY(typeLoader->cleanFilePath(path).isEmpty());
}

void tst_QQMLTypeLoader::removeFromCache()
{
    QQmlEngine engine;

    const QUrl url = testFileUrl("Simple.qml");

    QQmlComponent component(&engine, url);
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    QScopedPointer<QObject> obj(component.create());
    QVERIFY(obj);

    QQmlData *ddata = QQmlData::get(obj.data());
    QVERIFY(ddata);
    QVERIFY(ddata->compilationUnit);

    QQmlTypeLoader *typeLoader = QQmlTypeLoader::get(&engine);

    QVERIFY(typeLoader->isTypeLoaded(url));
    typeLoader->removeFromCache(url);
    QVERIFY(!typeLoader->isTypeLoaded(url));
}

// The "file location" phase of compilation is entirely contained in
// QQmlTypeLoader::fileExists() and QQmlTypeLoader::cleanFilePath(). The
// following tests poke those two functions directly, in the same access
// patterns a real compile produces (a cold directory scan that populates the
// import-dir cache, followed by many cached hits and misses while resolving
// imports), without paying for parsing, IR construction or code generation.

// The same data files exist both on the physical file system (the "data"
// directory) and in this test's resource file system (see CMakeLists.txt), so
// every test below can be run against either. The resource file system is
// reachable both through a raw ":/" path and through a "qrc:/" URL, which take
// different branches in fileExists()/cleanFilePath().
void tst_QQMLTypeLoader::addFileSystemAndResourceRows()
{
    QTest::addColumn<QString>("dir");

    QTest::newRow("filesystem") << dataDirectory();
    QTest::newRow("resources") << QStringLiteral(":/data");
}

void tst_QQMLTypeLoader::fileExistsCorrectness_data()
{
    addFileSystemAndResourceRows();
}

void tst_QQMLTypeLoader::fileExistsCorrectness()
{
    QFETCH(QString, dir);

    QQmlEngine engine;
    QQmlTypeLoader *loader = QQmlTypeLoader::get(&engine);

    // Existing file via the two-argument overload (dir + file) and the
    // single-argument convenience overload (full path).
    QVERIFY(loader->fileExists(dir, QLatin1String("doesExist.qml")));
    QVERIFY(loader->fileExists(dir + QLatin1String("/doesExist.qml")));

    // Missing file in an existing (and now cached) directory.
    QVERIFY(!loader->fileExists(dir, QLatin1String("doesNotExist.qml")));

    // Missing directory.
    QVERIFY(!loader->fileExists(dir + QLatin1String("/no/such/qml/dir"), QLatin1String("x.qml")));

    // The lookup is case-sensitive even on case-insensitive file systems, so a
    // differently-cased name must not resolve.
    QVERIFY(!loader->fileExists(dir, QLatin1String("DOESEXIST.QML")));

    // Empty inputs are rejected.
    QVERIFY(!loader->fileExists(QString(), QLatin1String("doesExist.qml")));
    QVERIFY(!loader->fileExists(dir, QString()));
}

void tst_QQMLTypeLoader::cleanFilePathCorrectness_data()
{
    QTest::addColumn<QString>("dir");
    QTest::addColumn<QString>("expected");

    // The raw ":/" qrc path resolves to the canonical resource path that QFileInfo reports.
    // Note there is deliberately no "qrc:/" URL row: cleanFilePath() handles paths only, not
    // URLs. Callers rewrite local URLs to paths before calling it (see localPathForUrlOrPath()).
    const QString resourcePath =
            QFileInfo(QStringLiteral(":/data/doesExist.qml")).absoluteFilePath();

    QTest::newRow("filesystem")
            << dataDirectory()
            << QFileInfo(dataDirectory() + QLatin1String("/doesExist.qml")).absoluteFilePath();
    QTest::newRow("resources") << QStringLiteral(":/data") << resourcePath;
}

void tst_QQMLTypeLoader::cleanFilePathCorrectness()
{
    QFETCH(QString, dir);
    QFETCH(QString, expected);

    QQmlEngine engine;
    QQmlTypeLoader *loader = QQmlTypeLoader::get(&engine);

    // Existing file resolves to its absolute path.
    QCOMPARE(loader->cleanFilePath(dir + QLatin1String("/doesExist.qml")), expected);

    // Missing file and empty path resolve to an empty string.
    QVERIFY(loader->cleanFilePath(dir + QLatin1String("/doesNotExist.qml")).isEmpty());
    QVERIFY(loader->cleanFilePath(QString()).isEmpty());

    // cleanFilePath() takes paths, not URLs. A "qrc:/" URL is not a path, so even though it
    // points at an existing resource it does not resolve here; callers must convert it first.
    QVERIFY(loader->cleanFilePath(QStringLiteral("qrc:/data/doesExist.qml")).isEmpty());
}

// Regression test for QTBUG-146210: calling addImportPath() while an async
// QQmlComponent is loading must not prevent the component from becoming Ready.
void tst_QQMLTypeLoader::addImportPathDuringAsyncLoad()
{
    QQmlEngine engine;
    QQmlComponent comp(&engine, testFileUrl("A.qml"), QQmlComponent::Asynchronous);
    QCOMPARE(comp.status(), QQmlComponent::Loading);

    // Calling addImportPath() while loading must not stall the async load.
    engine.addImportPath(QDir::tempPath());

    QTRY_COMPARE(comp.status(), QQmlComponent::Ready);
}

void tst_QQMLTypeLoader::addImportPathFromStatusChanged()
{
    QQmlEngine engine;
    const QStringList originalPaths = engine.importPathList();
    const QString extraPath = QLatin1String("qrc:/extra_import_path");
    QVERIFY(!originalPaths.contains(extraPath));

    QQmlComponent comp(&engine, testFileUrl("A.qml"), QQmlComponent::Asynchronous);
    QCOMPARE(comp.status(), QQmlComponent::Loading);

    // Call addImportPath() from within the statusChanged callback.
    // This exercises the drain loop: the completion callback itself triggers
    // a new configuration change which drains again (a no-op at that point).
    bool callbackInvoked = false;
    QObject::connect(&comp, &QQmlComponent::statusChanged, &engine, [&](QQmlComponent::Status status) {
        if (status == QQmlComponent::Ready) {
            engine.addImportPath(extraPath);
            callbackInvoked = true;
        }
    });

    QTRY_VERIFY(callbackInvoked);
    QCOMPARE(comp.status(), QQmlComponent::Ready);
    QVERIFY(engine.importPathList().contains(extraPath));
}

void tst_QQMLTypeLoader::urlNotRepresentableAsLocalFile_data()
{
    QTest::addColumn<QUrl>("url");

    QTest::newRow("encoded slash") << dataDirectoryUrl().resolved(QUrl("subdir%2FSimple.qml"));
    QTest::newRow("encoded NUL at end") << dataDirectoryUrl().resolved(QUrl("Simple.qml%00"));
    QTest::newRow("encoded NUL within") << dataDirectoryUrl().resolved(QUrl("Embed%00ded.qml"));
}

void tst_QQMLTypeLoader::urlNotRepresentableAsLocalFile()
{
    QFETCH(QUrl, url);

    QQmlEngine engine;
    QQmlComponent component(&engine, url);
    QVERIFY(component.isError());
    QCOMPARE(component.errors().size(), 1);
    QCOMPARE(component.errors().first().description(),
             QLatin1String("URL cannot be represented as a local file: "
                           "unexpected NUL or percent-encoded directory separator "
                           "(%2F, or %5C on Windows)."));
}

QTEST_MAIN(tst_QQMLTypeLoader)

#include "tst_qqmltypeloader.moc"
