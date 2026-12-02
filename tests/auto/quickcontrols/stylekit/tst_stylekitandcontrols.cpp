// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtTest/QTest>
#include <QtQuickTest/quicktest.h>
#include <QtQuick/qquickview.h>

#include <QtQuickTestUtils/private/qmlutils_p.h>
#include <QtQuickTestUtils/private/viewtestutils_p.h>
#include <QtQuickTestUtils/private/visualtestutils_p.h>

#include <QtLabsStyleKit/private/qqstylekitstyle_p.h>
#include <QtLabsStyleKit/private/qqstylekitreader_p.h>

using namespace Qt::StringLiterals;

#define LOAD_STYLEKIT_FILE(fileName) \
    QScopedPointer<QQuickView> view(new QQuickView(nullptr)); \
    view->setSource(testFileUrl(fileName)); \
    view->show(); \
    view->requestActivate(); \
    QVERIFY(QTest::qWaitForWindowActive(view.get()));

#define GET_CONTROL(NAME) \
  QQuickItem * NAME ## Control = view->rootObject()->property(#NAME).value<QQuickItem *>(); \
  QVERIFY(NAME ## Control); \
  auto * NAME = NAME ## Control ->findChild<QQStyleKitReader *>(); \
  QVERIFY(NAME)

class tst_StyleKit : public QQmlDataTest
{
    Q_OBJECT
public:
    tst_StyleKit();

private slots:
    void propagation_variations();
    void engineRecreated();
    void popupPadding_data();
    void popupPadding();
    void controlFonts();
};

tst_StyleKit::tst_StyleKit()
    : QQmlDataTest(QT_QMLTEST_DATADIR)
{
}

void tst_StyleKit::propagation_variations()
{
    /* Test that variations respect the documented propagation order. That is,
     * anything in a Theme should override anything in a Style. From this follows that
     * properties set on a variation in the Style should be shadowed by the same
     * properties set anywhere in the Theme (e.g. Theme.control will shadow an instance
     * variation in the Style).
     * Also, with respect to propagation, it doesn't matter if a type variation is defined
     * in the Style or the Theme, what matters is from where it's used.
     * If both an instance variation and a type variation are defined in the same Style
     * or Theme, with the same properties, the instance variation takes precedence. */
    LOAD_STYLEKIT_FILE("styleVariations.qml")

    GET_CONTROL(insideFrame);
    QCOMPARE(insideFrame->background()->border()->width(), 4);
    QCOMPARE(insideFrame->background()->radius(), 4);

    GET_CONTROL(outsideFrame);
    QCOMPARE(outsideFrame->background()->border()->width(), 3);
    QCOMPARE(outsideFrame->background()->radius(), 4);

    GET_CONTROL(insideFrame_instanceVariation);
    QCOMPARE(insideFrame_instanceVariation->background()->border()->width(), 5);
    QCOMPARE(insideFrame_instanceVariation->background()->radius(), 8);

    GET_CONTROL(outsideFrame_instanceVariation);
    QCOMPARE(outsideFrame_instanceVariation->background()->border()->width(), 5);
    QCOMPARE(outsideFrame_instanceVariation->background()->radius(), 8);
}

void tst_StyleKit::engineRecreated()
{
    /* Components cached for a destroyed engine must not be reused by a new
     * engine, which may be allocated at the same address. */
    for (int i = 0; i < 3; ++i) {
        LOAD_STYLEKIT_FILE("engineRecreated.qml")

        GET_CONTROL(button);
        const QPoint center = buttonControl->mapToScene(
                QPointF(buttonControl->width() / 2, buttonControl->height() / 2)).toPoint();

        QTest::mouseMove(view.get(), QPoint(1, 1));
        QTest::mouseMove(view.get(), center);
        QTRY_COMPARE(button->background()->color(), QColor(QStringLiteral("green")));
        QTest::mousePress(view.get(), Qt::LeftButton, {}, center);
        QTRY_COMPARE(button->background()->color(), QColor(QStringLiteral("blue")));
        QTest::mouseRelease(view.get(), Qt::LeftButton, {}, center);
    }
}

void tst_StyleKit::popupPadding_data()
{
    QTest::addColumn<QByteArray>("control");
    QTest::newRow("ComboBox") << QByteArray("comboBox");
    QTest::newRow("SearchField") << QByteArray("searchField");
}

void tst_StyleKit::popupPadding()
{
    /* The popup's height includes its padding, so that its list has room
     * for all its items. */
    QFETCH(QByteArray, control);
    LOAD_STYLEKIT_FILE("popupPadding.qml")

    auto *item = view->rootObject()->property(control.constData()).value<QQuickItem *>();
    QVERIFY(item);
    auto *popup = item->property("popup").value<QObject *>();
    QVERIFY(popup);
    QCOMPARE(popup->property("topPadding").toReal(), 10);
    QVERIFY(QMetaObject::invokeMethod(popup, "open"));
    QTRY_VERIFY(popup->property("opened").toBool());

    auto *list = popup->property("contentItem").value<QQuickItem *>();
    QVERIFY(list);
    QVERIFY(list->property("contentHeight").toReal() > 0);
    QCOMPARE(list->height(), list->property("contentHeight").toReal());
}

void tst_StyleKit::controlFonts()
{
    /* A font set on a control wins over the style, attribute by attribute. The style
     * wins over a font inherited from an ancestor, and is not inherited by children. */
    LOAD_STYLEKIT_FILE("controlFonts.qml")

    const auto control = [&view](const char *name) {
        return view->rootObject()->property(name).value<QQuickItem *>();
    };
    const auto textFont = [](QQuickItem *control) {
        auto *contentItem = control->property("contentItem").value<QQuickItem *>();
        return contentItem ? contentItem->property("font").value<QFont>() : QFont();
    };

    QQuickItem *plainButton = control("plainButton");
    QVERIFY(plainButton);
    QTest::mouseMove(view.get(), QPoint(390, 490));
    QTRY_VERIFY(!plainButton->property("hovered").toBool());
    QFont font = textFont(plainButton);
    QCOMPARE(font.family(), u"Inter"_s);
    QCOMPARE(font.pixelSize(), 11);
    QVERIFY(!font.bold());
    // The style font is not written to the control's own font
    QCOMPARE(plainButton->property("font").value<QFont>().resolveMask(), 0u);

    QQuickItem *instanceButton = control("instanceButton");
    QVERIFY(instanceButton);
    font = textFont(instanceButton);
    QCOMPARE(font.pixelSize(), 40);
    QCOMPARE(font.family(), u"Inter"_s);

    QQuickItem *paneButton = control("paneButton");
    QVERIFY(paneButton);
    font = textFont(paneButton);
    QCOMPARE(font.pixelSize(), 11);
    QVERIFY(font.italic());
    QVERIFY(!font.bold());

    QQuickItem *textField = control("textField");
    QVERIFY(textField);
    font = textField->property("font").value<QFont>();
    QCOMPARE(font.pixelSize(), 15);
    QCOMPARE(font.family(), u"Inter"_s);

    const QPoint center = plainButton->mapToScene(
            QPointF(plainButton->width() / 2, plainButton->height() / 2)).toPoint();
    QTest::mouseMove(view.get(), center);
    QTRY_VERIFY(plainButton->property("hovered").toBool());
    QTRY_VERIFY(textFont(plainButton).bold());
    QCOMPARE(textFont(plainButton).family(), u"Inter"_s);
}

QTEST_MAIN(tst_StyleKit)

#include "tst_stylekitandcontrols.moc"
