// Copyright (C) 2016 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <qtest.h>

#include <QSignalSpy>
#include <QList>
#include <QByteArray>
#include <private/qquickshadereffect_p.h>
#include <QMatrix4x4>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickView>
#include <QtQuick/private/qquickitem_p.h>
#include <QtQuick/private/qquickshadereffectsource_p.h>
#include <QtQuickTestUtils/private/qmlutils_p.h>
#include <QtQuickTestUtils/private/viewtestutils_p.h>

#include <memory>

using namespace Qt::StringLiterals;

class TestShaderEffect : public QQuickShaderEffect
{
    Q_OBJECT
    Q_PROPERTY(QVariant source READ dummyRead NOTIFY sourceChanged)
    Q_PROPERTY(QVariant _0aA9zZ READ dummyRead NOTIFY dummyChanged)
    Q_PROPERTY(QVariant x86 READ dummyRead NOTIFY dummyChanged)
    Q_PROPERTY(QVariant X READ dummyRead NOTIFY dummyChanged)
    Q_PROPERTY(QMatrix4x4 mat4x4 READ mat4x4Read NOTIFY dummyChanged)

public:
    TestShaderEffect(QQuickItem* parent = nullptr) : QQuickShaderEffect(parent)
    {
    }

    QMatrix4x4 mat4x4Read() const { return QMatrix4x4(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1); }
    QVariant dummyRead() const { return QVariant(); }

    int signalsConnected = 0;

protected:
    void connectNotify(const QMetaMethod &s) override {
        if (s.name() == "sourceChanged")
            ++signalsConnected;
    }
    void disconnectNotify(const QMetaMethod &s) override
    {
        if (s.name() == "sourceChanged")
            --signalsConnected;
    }

signals:
    void dummyChanged();
    void sourceChanged();

private:
};

class tst_qquickshadereffect : public QQmlDataTest
{
    Q_OBJECT
public:
    tst_qquickshadereffect();

private slots:
    void initTestCase() override;
    void cleanupTestCase();
    void testConnection();
    void deleteSourceItem();
    void deleteShaderEffectSource();
    void twoImagesOneShaderEffect();
    void sharedSourceAfterVertexShaderReset();

    void withoutQmlEngine();
    void sourceItemSetBeforeWindow();

    void hideParent();
    void testPropertyMappings();
    void testUpdateOfInvisibleItem();
    void subRectUniformBatching_data();
    void subRectUniformBatching();

private:
    enum PresenceFlags {
        VertexPresent = 0x01,
        TexCoordPresent = 0x02,
        MatrixPresent = 0x04,
        OpacityPresent = 0x08,
        SourcePresent = 0x10
    };
};

tst_qquickshadereffect::tst_qquickshadereffect()
    : QQmlDataTest(QT_QMLTEST_DATADIR)
{
    qmlRegisterType<TestShaderEffect>("ShaderEffectTest", 1, 0, "TestShaderEffect");
}

void tst_qquickshadereffect::initTestCase()
{
    QQmlDataTest::initTestCase();
}

void tst_qquickshadereffect::cleanupTestCase()
{
}

void tst_qquickshadereffect::testConnection()
{
    // verify that the property notify signal is connected
    QQuickView view;
    QVERIFY(QQuickTest::initView(view, QUrl{u"qrc:/data/connections.qml"_s}));

    auto *shaderEffectItem = qobject_cast<TestShaderEffect*>(view.rootObject());
    QVERIFY(shaderEffectItem);
    QCOMPARE(shaderEffectItem->signalsConnected, 0);

    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    QSGRendererInterface *rif = view.rendererInterface();
    if (rif && rif->graphicsApi() != QSGRendererInterface::Software)
        QCOMPARE(shaderEffectItem->signalsConnected, 1);
}

void tst_qquickshadereffect::deleteSourceItem()
{
    // purely to ensure that deleting the sourceItem of a shader doesn't cause a crash
    QQuickView view;
    QVERIFY(QQuickTest::showView(view, QUrl{u"qrc:/data/deleteSourceItem.qml"_s}));
    QObject *obj = view.rootObject();
    QVERIFY(obj);
    QMetaObject::invokeMethod(obj, "setDeletedSourceItem");
    const auto shaderEffectSource = obj->findChild<QQuickShaderEffectSource*>();
    QVERIFY(shaderEffectSource);
    QTRY_VERIFY(!shaderEffectSource->sourceItem());
}

void tst_qquickshadereffect::deleteShaderEffectSource()
{
    // purely to ensure that deleting the ShaderEffectSource doesn't cause a crash
    QQuickView view;
    QVERIFY(QQuickTest::showView(view, QUrl{u"qrc:/data/deleteShaderEffectSource.qml"_s}));
    QObject *obj = view.rootObject();
    QVERIFY(obj);
    const QPointer<QQuickShaderEffectSource> shaderEffectSource = obj->findChild<QQuickShaderEffectSource*>();
    QVERIFY(shaderEffectSource);
    QMetaObject::invokeMethod(obj, "setDeletedShaderEffectSource");
    QTRY_VERIFY(shaderEffectSource);
}

void tst_qquickshadereffect::twoImagesOneShaderEffect()
{
    // Don't crash when having a ShaderEffect and an Image sharing the texture via supportsAtlasTextures
    QQuickView view;
    QVERIFY(QQuickTest::showView(view, QUrl{u"qrc:/data/twoImagesOneShaderEffect.qml"_s}));
    QObject *obj = view.rootObject();
    QVERIFY(obj);
}

void tst_qquickshadereffect::sharedSourceAfterVertexShaderReset()
{
    QQuickView view;
    QSignalSpy frameSwapped(&view, &QQuickWindow::frameSwapped);
    QVERIFY(QQuickTest::showView(view, QUrl{u"qrc:/data/sharedSourceVertexShaderReset.qml"_s}));
    QTRY_VERIFY(frameSwapped.count() > 0);

    if (!QSGRendererInterface::isApiRhiBased(view.rendererInterface()->graphicsApi()))
        QSKIP("ShaderEffect requires an RHI-based scene graph backend");

    QQuickItem *root = view.rootObject();
    QVERIFY(root);
    QPointer<QQuickItem> effect = root->findChild<QQuickItem *>("effect");
    QVERIFY(effect);
    QCOMPARE(effect->property("vertexShader").toUrl().fileName(), u"sharedSource.vert.qsb"_s);

    root->setProperty("useVertexShader", false);
    QCOMPARE(effect->property("vertexShader").toUrl(), QUrl());

    QVERIFY(QMetaObject::invokeMethod(root, "destroyContainer"));
    QTRY_VERIFY(effect.isNull());
}

void tst_qquickshadereffect::withoutQmlEngine()
{
    // using a shader without QML engine used to crash
    const QQuickWindow window;
    auto shaderEffect = new TestShaderEffect(window.contentItem());
    shaderEffect->setVertexShader(QUrl());
    QVERIFY(shaderEffect->isComponentComplete());
}

void tst_qquickshadereffect::sourceItemSetBeforeWindow()
{
    // A ShaderEffectSource that gets its sourceItem before it has a window (for example when
    // it is created by an asynchronous Loader) must not leave a reference on the source item's
    // window, or the source item keeps pointing at the window after it is removed from it.
    QQuickWindow window;
    auto *source = new QQuickItem(window.contentItem());
    const auto refCount = [source] { return QQuickItemPrivate::get(source)->windowRefCount; };
    QCOMPARE(refCount(), 1);

    auto effectSource = std::make_unique<QQuickShaderEffectSource>();
    effectSource->setSourceItem(source);
    effectSource->setParentItem(window.contentItem());
    QCOMPARE(refCount(), 2);

    effectSource->setParentItem(nullptr);
    QCOMPARE(refCount(), 1);
    effectSource->setParentItem(window.contentItem());
    QCOMPARE(refCount(), 2);

    effectSource.reset();
    QCOMPARE(refCount(), 1);

    source->setParentItem(nullptr);
    QCOMPARE(source->window(), nullptr);
    QCOMPARE(refCount(), 0);
    delete source;
}

// QTBUG-86402: hiding the parent of an item that uses an effect should not cause a crash.
void tst_qquickshadereffect::hideParent()
{
    QQuickView view;
    view.setSource(QUrl(QStringLiteral("qrc:/data/hideParent.qml")));
    QVERIFY(QQuickTest::showView(view, QUrl{u"qrc:/data/hideParent.qml"_s}));
    // Should finish without crashing.
    QTRY_VERIFY(view.rootObject()->property("finished").toBool());
}

void tst_qquickshadereffect::testPropertyMappings()
{
    QQuickView view;
    view.setSource(QUrl(QStringLiteral("qrc:/data/testProperties.qml")));
    QTRY_VERIFY_WITH_TIMEOUT(view.rootObject()->property("finished").toBool(), 2s);
}

void tst_qquickshadereffect::testUpdateOfInvisibleItem()
{
    QQuickView view;
    view.setSource(QUrl(QStringLiteral("qrc:/data/invisibleUpdate.qml")));
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    QSignalSpy spy(&view, &QQuickWindow::afterRendering);
    spy.wait(1000);
    spy.clear();

    view.rootObject()->setProperty("mirrorImage", true);
    spy.wait(1000);
    QCOMPARE(spy.count(), 1);
}

void tst_qquickshadereffect::subRectUniformBatching_data()
{
    QTest::addColumn<bool>("supportsAtlasTextures");
    QTest::newRow("supportsAtlasTextures") << true;
    QTest::newRow("no supportsAtlasTextures") << false;
}

// QTBUG-152518: two ShaderEffects that differ only in the value of
// qt_SubRect_source must not be batched, since a batch is rendered with the
// uniform data of the first material.
void tst_qquickshadereffect::subRectUniformBatching()
{
    QFETCH(bool, supportsAtlasTextures);

    QQuickView view;
    view.setInitialProperties({ { u"supportsAtlas"_s, supportsAtlasTextures } });
    QVERIFY(QQuickTest::showView(view, QUrl{u"qrc:/data/subRectBatching.qml"_s}));

    if (!QSGRendererInterface::isApiRhiBased(view.rendererInterface()->graphicsApi()))
        QSKIP("ShaderEffect requires an RHI-based scene graph backend");

    if (QGuiApplication::platformName() == "offscreen"_L1 || QGuiApplication::platformName() == "minimal"_L1)
        QSKIP("Grabbing the window is not functional on this platform");

    const QImage img = view.grabWindow();
    QVERIFY(!img.isNull());
    const qreal dpr = img.devicePixelRatio();
    const QRgb left = img.pixel(QPoint(50, 50) * dpr);
    const QRgb right = img.pixel(QPoint(150, 50) * dpr);
    QVERIFY2(qRed(left) > 250 && qGreen(left) < 5 && qBlue(left) < 5,
             qPrintable(QStringLiteral("left is 0x%1").arg(left, 8, 16, '0'_L1)));
    QVERIFY2(qRed(right) < 5 && qGreen(right) < 5 && qBlue(right) > 250,
             qPrintable(QStringLiteral("right is 0x%1").arg(right, 8, 16, '0'_L1)));
}

QTEST_MAIN(tst_qquickshadereffect)

#include "tst_qquickshadereffect.moc"
