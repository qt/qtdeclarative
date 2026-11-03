// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtTest/QtTest>
#include <QtQuick/qquickview.h>
#include <QtQuickTest/quicktest.h>
#include <QtQuickTestUtils/private/viewtestutils_p.h>
#include <QtQuickTestUtils/private/visualtestutils_p.h>
#include <QtQuickShapesDesignHelpers/private/qquickellipseshape_p.h>

using namespace QQuickVisualTestUtils;

class tst_QQuickEllipseShape : public QQmlDataTest
{
    Q_OBJECT
public:
    tst_QQuickEllipseShape();

private slots:
    void initTestCase() override;
    void basicShape();
    void setInnerArcRatio();
    void changeSignals();
    void changeSignals_data();
    void fillItem();
    void strokeWidthChangeRendering();
    void resizeRendering();

private:
    QScopedPointer<QQuickView> window;
};

tst_QQuickEllipseShape::tst_QQuickEllipseShape() : QQmlDataTest(QT_QMLTEST_DATADIR) { }

void tst_QQuickEllipseShape::initTestCase()
{
    QQmlDataTest::initTestCase();
    window.reset(QQuickViewTestUtils::createView());
}

void tst_QQuickEllipseShape::basicShape()
{
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("ellipseshape1.qml"));
    QQuickEllipseShape *ellipseShape = qobject_cast<QQuickEllipseShape *>(c.create());
    QVERIFY(ellipseShape);

    QCOMPARE(ellipseShape->sweepAngle(), 360);
    QCOMPARE(ellipseShape->startAngle(), 0);
    QCOMPARE(ellipseShape->width(), 200);
    QCOMPARE(ellipseShape->height(), 200);
    QCOMPARE(ellipseShape->cornerRadius(), 10);
    QCOMPARE(ellipseShape->innerArcRatio(), 0);
    QCOMPARE(ellipseShape->strokeWidth(), 1);
    QCOMPARE(ellipseShape->dashOffset(), 0);
    QCOMPARE(ellipseShape->capStyle(), QQuickShapePath::SquareCap);
    QCOMPARE(ellipseShape->joinStyle(), QQuickShapePath::BevelJoin);
    QCOMPARE(ellipseShape->strokeStyle(), QQuickShapePath::SolidLine);
    QCOMPARE(ellipseShape->borderMode(), QQuickEllipseShape::BorderMode::Inside);
    QCOMPARE(ellipseShape->strokeColor(), QColor(Qt::black));
    QCOMPARE(ellipseShape->fillColor(), QColor(Qt::white));
    QCOMPARE(ellipseShape->fillItem(), nullptr);
}

void tst_QQuickEllipseShape::setInnerArcRatio()
{
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("ellipseshape1.qml"));
    QQuickEllipseShape *ellipseShape = qobject_cast<QQuickEllipseShape *>(c.create());
    QVERIFY2(ellipseShape, qPrintable(c.errorString()));

    QCOMPARE(ellipseShape->innerArcRatio(), 0);
    QCOMPARE(ellipseShape->fillColor(), QColor(Qt::white));

    ellipseShape->setFillColor(QColor(Qt::red));

    // when inner acr is 1.0 => the visible fill color is transparent
    // anyway, the ellipse maintains fill color internally
    // and restores it if the inner arc ratio changes
    ellipseShape->setInnerArcRatio(1.0);
    QCOMPARE(ellipseShape->fillColor(), QColor(Qt::red));
    ellipseShape->setInnerArcRatio(0.5);
    QCOMPARE(ellipseShape->fillColor(), QColor(Qt::red));
    ellipseShape->setInnerArcRatio(0);
    QCOMPARE(ellipseShape->fillColor(), QColor(Qt::red));
}

void tst_QQuickEllipseShape::changeSignals_data()
{
    QTest::addColumn<QVariant>("propertyValue");
    QTest::addColumn<QMetaMethod>("changeSignal");

    QTest::newRow("sweepAngle") << QVariant::fromValue(180)
                                << QMetaMethod::fromSignal(&QQuickEllipseShape::sweepAngleChanged);
    QTest::newRow("startAngle") << QVariant::fromValue(90)
                                << QMetaMethod::fromSignal(&QQuickEllipseShape::startAngleChanged);
    QTest::newRow("cornerRadius") << QVariant::fromValue(
            20) << QMetaMethod::fromSignal(&QQuickEllipseShape::cornerRadiusChanged);
    QTest::newRow("innerArcRatio")
            << QVariant::fromValue(0.5f)
            << QMetaMethod::fromSignal(&QQuickEllipseShape::innerArcRatioChanged);
    QTest::newRow("strokeColor") << QVariant::fromValue(
            QColor(Qt::blue)) << QMetaMethod::fromSignal(&QQuickEllipseShape::strokeColorChanged);
    QTest::newRow("strokeWidth") << QVariant::fromValue(
            0) << QMetaMethod::fromSignal(&QQuickEllipseShape::strokeWidthChanged);
    QTest::newRow("fillColor") << QVariant::fromValue(QColor(Qt::blue))
                               << QMetaMethod::fromSignal(&QQuickEllipseShape::fillColorChanged);
    QTest::newRow("joinStyle") << QVariant::fromValue(QQuickShapePath::RoundJoin)
                               << QMetaMethod::fromSignal(&QQuickEllipseShape::joinStyleChanged);
    QTest::newRow("capStyle") << QVariant::fromValue(QQuickShapePath::RoundCap)
                              << QMetaMethod::fromSignal(&QQuickEllipseShape::capStyleChanged);
    QTest::newRow("strokeStyle") << QVariant::fromValue(QQuickShapePath::DashLine)
                                 << QMetaMethod::fromSignal(
                                            &QQuickEllipseShape::strokeStyleChanged);
    QTest::newRow("dashOffset") << QVariant::fromValue(4)
                                << QMetaMethod::fromSignal(&QQuickEllipseShape::dashOffsetChanged);
    QTest::newRow("dashPattern") << QVariant::fromValue(QList<qreal>{
            1, 2 }) << QMetaMethod::fromSignal(&QQuickEllipseShape::dashPatternChanged);
    QTest::newRow("borderMode") << QVariant::fromValue(QQuickEllipseShape::BorderMode::Outside)
                                << QMetaMethod::fromSignal(&QQuickEllipseShape::borderModeChanged);
}

void tst_QQuickEllipseShape::changeSignals()
{
    window->setSource(testFileUrl("default.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.get()));
    QVERIFY(window->status() == QQuickView::Ready);

    QFETCH(const QVariant, propertyValue);
    QFETCH(const QMetaMethod, changeSignal);

    QQuickEllipseShape *ellipseShape = QQuickVisualTestUtils::findItem<QQuickEllipseShape>(
            window->rootObject(), "ellipseShape");
    QVERIFY(ellipseShape);
    const QSignalSpy signalSpy(ellipseShape, changeSignal);
    QVERIFY(signalSpy.isValid());
    QVERIFY(ellipseShape->setProperty(QTest::currentDataTag(), propertyValue));
    QCOMPARE(signalSpy.count(), 1);
}

void tst_QQuickEllipseShape::fillItem()
{
    QQuickApplicationHelper helper(this, "fillitem.qml");
    QVERIFY2(helper.ready, helper.failureMessage());
    QQuickWindow *window = helper.window;
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));

    auto *theShape = window->property("theShape").value<QQuickEllipseShape *>();
    QVERIFY(theShape);

    auto *fillItem = window->findChild<QQuickItem *>("fillItem");
    QVERIFY(fillItem);
}

static bool isStroke(const QImage &image, QPointF logicalPos)
{
    const QPoint p = (logicalPos * image.devicePixelRatio()).toPoint();
    const QColor c = image.pixelColor(p);
    return c.red() > 200 && c.green() < 80 && c.blue() < 80;
}

static bool isBackground(const QImage &image, QPointF logicalPos)
{
    const QPoint p = (logicalPos * image.devicePixelRatio()).toPoint();
    const QColor c = image.pixelColor(p);
    return c.red() > 230 && c.green() > 230 && c.blue() > 230;
}

void tst_QQuickEllipseShape::strokeWidthChangeRendering()
{
    if (QGuiApplication::platformName() == QLatin1String("offscreen")
        || QGuiApplication::platformName() == QLatin1String("minimal"))
        QSKIP("Grabbing the window is not supported on this platform");

    QQuickView view;
    QVERIFY(QQuickTest::showView(view, testFileUrl("rendering.qml")));
    auto *shape = view.rootObject()->findChild<QQuickEllipseShape *>("ellipseShape");
    QVERIFY(shape);

    // The shape spans x = 60..160, y = 60..160. With BorderMode.Inside
    // a 20px stroke must cover x = 60..80 and nothing left of x = 60.
    shape->setStrokeWidth(20);
    QImage image;
    QTRY_VERIFY((image = view.grabWindow(), isStroke(image, {65, 110})));
    QVERIFY2(isBackground(image, {55, 110}),
             "Stroke paints outside the item: path not rebuilt after strokeWidth change");
    QVERIFY(isStroke(image, {78, 110}));
}

void tst_QQuickEllipseShape::resizeRendering()
{
    if (QGuiApplication::platformName() == QLatin1String("offscreen")
        || QGuiApplication::platformName() == QLatin1String("minimal"))
        QSKIP("Grabbing the window is not supported on this platform");

    QQuickView view;
    QVERIFY(QQuickTest::showView(view, testFileUrl("rendering.qml")));
    auto *shape = view.rootObject()->findChild<QQuickEllipseShape *>("ellipseShape");
    QVERIFY(shape);

    QImage image;
    QTRY_VERIFY((image = view.grabWindow(), isStroke(image, {159, 110})));

    // Grow from x = 60..160 to x = 60..260: the border must move to the new edge.
    shape->setWidth(200);
    QTRY_VERIFY((image = view.grabWindow(), isBackground(image, {159, 110})));
    QVERIFY2(isStroke(image, {259, 110}),
             "Stroke not at the new right edge: path not rebuilt after resize");
}

QTEST_MAIN(tst_QQuickEllipseShape)

#include "tst_qquickellipseshape.moc"
