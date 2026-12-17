// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtTest/QTest>
#include <QtCore/qregularexpression.h>
#include <QtGui/qimage.h>
#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlcontext.h>
#include <QtQml/qqmlengine.h>
#include <QtQuick/qquickitem.h>
#include <QtQuick/qquickwindow.h>
#include <QtQuickVectorImage/private/qquickvectorimage_p.h>
#include <QtQuickVectorImageGenerator/private/qquickitemgenerator_p.h>
#include <QtQuickVectorImageGenerator/private/qquickqmlgenerator_p.h>
#include <QtQuickVectorImageGenerator/private/qquickvectorimagesource_p.h>

#include <QtQuickTestUtils/private/qmlutils_p.h>

using namespace Qt::StringLiterals;

class tst_QQuickVectorImageSoftware : public QQmlDataTest
{
    Q_OBJECT
public:
    tst_QQuickVectorImageSoftware();

private slots:
    void initTestCase() override;

    void plainHasNoFallback_data();
    void plainHasNoFallback();
    void filterDrawsSource_data();
    void filterDrawsSource();
    void maskSkipsElement_data();
    void maskSkipsElement();
    void patternFillIsEmpty_data();
    void patternFillIsEmpty();
    void animatedPatternFillIsEmpty_data();
    void animatedPatternFillIsEmpty();

private:
    void addGeneratorRows();
    std::unique_ptr<QQuickItem> load(QQmlEngine *engine, const QString &generator,
                                     const QString &fileName);
    void show(QQuickWindow *window, QQuickItem *item);
    QColor pixel(QQuickWindow *window, const QPoint &pos);
    void expectFallbackWarning();
};

static const QColor backgroundColor(0, 0, 255);

static bool fuzzyEqual(const QColor &a, const QColor &b)
{
    constexpr int tolerance = 8;
    return qAbs(a.red() - b.red()) <= tolerance && qAbs(a.green() - b.green()) <= tolerance
            && qAbs(a.blue() - b.blue()) <= tolerance;
}

tst_QQuickVectorImageSoftware::tst_QQuickVectorImageSoftware()
    : QQmlDataTest(QT_QMLTEST_DATADIR, FailOnWarningsPolicy::FailOnWarnings)
{
}

void tst_QQuickVectorImageSoftware::initTestCase()
{
    QQmlDataTest::initTestCase();
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
}

void tst_QQuickVectorImageSoftware::addGeneratorRows()
{
    QTest::addColumn<QString>("generator");
    QTest::newRow("item") << u"item"_s;
    QTest::newRow("item-asynchronous") << u"item-asynchronous"_s;
    QTest::newRow("qml") << u"qml"_s;
}

std::unique_ptr<QQuickItem> tst_QQuickVectorImageSoftware::load(QQmlEngine *engine,
                                                                const QString &generator,
                                                                const QString &fileName)
{
    const QString path = testFile(u"software/"_s + fileName);

    if (generator == "item"_L1) {
        QQuickItemGenerator gen(QQuickVectorImageSource(path), {}, engine->rootContext());
        if (!gen.generate())
            return nullptr;
        return std::unique_ptr<QQuickItem>(gen.takeRootItem());
    }

    if (generator == "item-asynchronous"_L1) {
        engine->rootContext()->setContextProperty(u"fileName"_s, QUrl::fromLocalFile(path));
        QQmlComponent component(engine, testFileUrl("vectorimage-asynchronous.qml"));
        std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
        auto *image = qobject_cast<QQuickVectorImage *>(item.get());
        if (image == nullptr)
            return nullptr;
        if (!QTest::qWaitFor(
                    [image] { return image->status() == QQuickVectorImage::Status::Ready; })) {
            return nullptr;
        }
        return item;
    }

    QQuickQmlGenerator gen(QQuickVectorImageSource(path), {}, QString{});
    if (!gen.generate())
        return nullptr;
    QQmlComponent component(engine);
    component.setData(gen.result(), QUrl{});
    if (!component.isReady()) {
        qWarning() << component.errorString();
        return nullptr;
    }
    return std::unique_ptr<QQuickItem>(qobject_cast<QQuickItem *>(component.create()));
}

void tst_QQuickVectorImageSoftware::show(QQuickWindow *window, QQuickItem *item)
{
    window->setColor(backgroundColor);
    window->resize(100, 100);
    item->setParentItem(window->contentItem());
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QCOMPARE(window->rendererInterface()->graphicsApi(), QSGRendererInterface::Software);
}

QColor tst_QQuickVectorImageSoftware::pixel(QQuickWindow *window, const QPoint &pos)
{
    const QImage image = window->grabWindow();
    const qreal dpr = image.devicePixelRatio();
    return image.pixelColor(QPoint(qRound(pos.x() * dpr), qRound(pos.y() * dpr)));
}

void tst_QQuickVectorImageSoftware::expectFallbackWarning()
{
    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(u"Filters, masks and patterns are not supported by "
                                            "the software renderer"_s));
}

void tst_QQuickVectorImageSoftware::plainHasNoFallback_data()
{
    addGeneratorRows();
}

void tst_QQuickVectorImageSoftware::plainHasNoFallback()
{
    QFETCH(QString, generator);

    QQmlEngine engine;
    QQuickWindow window;
    std::unique_ptr<QQuickItem> item = load(&engine, generator, u"plain.svg"_s);
    QVERIFY(item);

    show(&window, item.get());
    QTRY_VERIFY(fuzzyEqual(pixel(&window, QPoint(50, 50)), Qt::red));
}

void tst_QQuickVectorImageSoftware::filterDrawsSource_data()
{
    addGeneratorRows();
}

void tst_QQuickVectorImageSoftware::filterDrawsSource()
{
    QFETCH(QString, generator);

    QQmlEngine engine;
    QQuickWindow window;
    std::unique_ptr<QQuickItem> item = load(&engine, generator, u"filter.svg"_s);
    QVERIFY(item);

    expectFallbackWarning();
    show(&window, item.get());
    QTRY_VERIFY(fuzzyEqual(pixel(&window, QPoint(50, 50)), Qt::red));
}

void tst_QQuickVectorImageSoftware::maskSkipsElement_data()
{
    addGeneratorRows();
}

void tst_QQuickVectorImageSoftware::maskSkipsElement()
{
    QFETCH(QString, generator);

    QQmlEngine engine;
    QQuickWindow window;
    std::unique_ptr<QQuickItem> item = load(&engine, generator, u"mask.svg"_s);
    QVERIFY(item);

    expectFallbackWarning();
    show(&window, item.get());
    QVERIFY(fuzzyEqual(pixel(&window, QPoint(50, 50)), backgroundColor));
}

void tst_QQuickVectorImageSoftware::patternFillIsEmpty_data()
{
    addGeneratorRows();
}

void tst_QQuickVectorImageSoftware::patternFillIsEmpty()
{
    QFETCH(QString, generator);

    QQmlEngine engine;
    QQuickWindow window;
    std::unique_ptr<QQuickItem> item = load(&engine, generator, u"pattern.svg"_s);
    QVERIFY(item);

    expectFallbackWarning();
    show(&window, item.get());
    QTRY_VERIFY(fuzzyEqual(pixel(&window, QPoint(20, 50)), Qt::black));
    QVERIFY(fuzzyEqual(pixel(&window, QPoint(50, 50)), backgroundColor));
}

void tst_QQuickVectorImageSoftware::animatedPatternFillIsEmpty_data()
{
    addGeneratorRows();
}

void tst_QQuickVectorImageSoftware::animatedPatternFillIsEmpty()
{
    QFETCH(QString, generator);

    QQmlEngine engine;
    QQuickWindow window;
    std::unique_ptr<QQuickItem> item = load(&engine, generator, u"pattern_animated.svg"_s);
    QVERIFY(item);

    expectFallbackWarning();
    show(&window, item.get());
    QTRY_VERIFY(fuzzyEqual(pixel(&window, QPoint(20, 50)), Qt::black));
    for (int i = 0; i < 5; ++i) {
        QTest::qWait(50);
        QVERIFY(fuzzyEqual(pixel(&window, QPoint(50, 50)), backgroundColor));
    }
}

QTEST_MAIN(tst_QQuickVectorImageSoftware)

#include "tst_qquickvectorimagesoftware.moc"
