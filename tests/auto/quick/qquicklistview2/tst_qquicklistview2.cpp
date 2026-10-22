// Copyright (C) 2021 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include "delegatemodelkinds.h"

#include <QtTest/QTest>
#include <QtQmlModels/private/qqmlobjectmodel_p.h>
#include <QtQuick/qquickview.h>
#include <QtQuick/private/qquickitemview_p_p.h>
#include <QtQuick/private/qquicklistview_p.h>
#include <QtQuickTest/QtQuickTest>
#include <QStringListModel>
#include <QQmlApplicationEngine>
#include <QtQml/QQmlComponent>

#include <QtQuickTestUtils/private/viewtestutils_p.h>
#include <QtQuickTestUtils/private/visualtestutils_p.h>
#include <QtQuickTestUtils/private/qmlutils_p.h>

Q_LOGGING_CATEGORY(lcTests, "qt.quick.tests")

using namespace QQuickViewTestUtils;
using namespace QQuickVisualTestUtils;

static const int oneSecondInMs = 1000;

class tst_QQuickListView2 : public QQmlDataTest
{
    Q_OBJECT
public:
    tst_QQuickListView2();

private slots:
    void urlListModel();
    void dragDelegateWithMouseArea_data();
    void dragDelegateWithMouseArea();
    void delegateChooserEnumRole();
    void QTBUG_92809();
    void footerUpdate();
    void singletonModelLifetime();
    void delegateModelRefresh();
    void wheelSnap();
    void wheelSnap_data();
    void nestedWheelSnap();

    void sectionsNoOverlap();
    void metaSequenceAsModel();
    void noCrashOnIndexChange();
    void innerRequired();
    void boundDelegateComponent();
    void tapDelegateDuringFlicking_data();
    void tapDelegateDuringFlicking();
    void flickDuringFlicking_data();
    void flickDuringFlicking();
    void maxExtent_data();
    void maxExtent();
    void isCurrentItem_DelegateModel();
    void isCurrentItem_NoRegressionWithDelegateModelGroups();

    void pullbackSparseList();
    void highlightWithBound();
    void sectionIsCompatibleWithBoundComponents();
    void sectionGeometryChange();
    void areaZeroviewDoesNotNeedlesslyPopulateWholeModel();
    void viewportAvoidUndesiredMovementOnSetCurrentIndex();

    void delegateContextHandling();
    void fetchMore_data();
    void fetchMore();
    void reusedItemsAfterModelChange();

    void changingOrientationResetsPreviousAxisValues_data();
    void changingOrientationResetsPreviousAxisValues();
    void bindingDirectlyOnPositionInHeaderAndFooterDelegates_data();
    void bindingDirectlyOnPositionInHeaderAndFooterDelegates();

    void clearObjectListModel();
    void gadgetModelSections();
    void visibleBoundToCountGreaterThanZero();

    void setDelegateAfterModel();

    void delegateModelAccess_data();
    void delegateModelAccess();
    void removeAndDestroyObjectModelItem_data();
    void removeAndDestroyObjectModelItem();

    void fastMouseWheel();

    void snapOneItemResize_data();
    void snapOneItemResize();
    void snapOneItemResizeKeepsItem_data();
    void snapOneItemResizeKeepsItem();
    void snapResizeKeepsPosition_data();
    void snapResizeKeepsPosition();
    void snapResizeDuringHighlightMove_data();
    void snapResizeDuringHighlightMove();
    void snapResizeThenChangeCurrentIndex_data();
    void snapResizeThenChangeCurrentIndex();
    void snapResizeWithModelChange_data();
    void snapResizeWithModelChange();
    void snapResizeThenPositionView_data();
    void snapResizeThenPositionView();
    void resetModelDuringDelegateCreation();
    void onAddReleasedItem();

private:
    void flickWithTouch(QQuickWindow *window, const QPoint &from, const QPoint &to);
    std::unique_ptr<QPointingDevice> touchscreen{QTest::createTouchDevice()};
};

tst_QQuickListView2::tst_QQuickListView2()
    : QQmlDataTest(QT_QMLTEST_DATADIR)
{
}

void tst_QQuickListView2::urlListModel()
{
    QScopedPointer<QQuickView> window(createView());
    QVERIFY(window);

    QList<QUrl> model = { QUrl::fromLocalFile("abc"), QUrl::fromLocalFile("123") };
    window->setInitialProperties({{ "model", QVariant::fromValue(model) }});

    window->setSource(testFileUrl("urlListModel.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *view = window->rootObject()->property("view").value<QQuickListView*>();
    QVERIFY(view);
    if (QQuickTest::qIsPolishScheduled(view))
        QVERIFY(QQuickTest::qWaitForPolish(view));
    QCOMPARE(view->count(), model.size());
}

static void dragListView(QWindow *window, QPoint *startPos, const QPoint &delta)
{
    auto drag_helper = [&](QWindow *window, QPoint *startPos, const QPoint &d) {
        QPoint pos = *startPos;
        const int dragDistance = d.manhattanLength();
        const QPoint unitVector(qBound(-1, d.x(), 1), qBound(-1, d.y(), 1));
        for (int i = 0; i < dragDistance; ++i) {
            QTest::mouseMove(window, pos);
            pos += unitVector;
        }
        // Move to the final position
        pos = *startPos + d;
        QTest::mouseMove(window, pos);
        *startPos = pos;
    };

    if (delta.manhattanLength() == 0)
        return;
    const int dragThreshold = QGuiApplication::styleHints()->startDragDistance();
    const QPoint unitVector(qBound(-1, delta.x(), 1), qBound(-1, delta.y(), 1));
    // go just beyond the drag theshold
    drag_helper(window, startPos, unitVector * (dragThreshold + 1));
    drag_helper(window, startPos, unitVector);

    // next drag will actually scroll the listview
    drag_helper(window, startPos, delta);
}

void tst_QQuickListView2::dragDelegateWithMouseArea_data()
{
    QTest::addColumn<QQuickItemView::LayoutDirection>("layoutDirection");

    for (int layDir = QQuickItemView::LeftToRight; layDir <= (int)QQuickItemView::VerticalBottomToTop; layDir++) {
        const char *enumValueName = QMetaEnum::fromType<QQuickItemView::LayoutDirection>().valueToKey(layDir);
        QTest::newRow(enumValueName) << static_cast<QQuickItemView::LayoutDirection>(layDir);
    }
}

void tst_QQuickListView2::viewportAvoidUndesiredMovementOnSetCurrentIndex()
{
    QScopedPointer<QQuickView> window(createView());
    QVERIFY(window);
    window->setFlag(Qt::FramelessWindowHint);
    window->setSource(testFileUrl("viewportAvoidUndesiredMovementOnSetCurrentIndex.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));
    QVERIFY(window->rootObject());
    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "list");
    QVERIFY(listview);
    listview->setCurrentIndex(2); // change current item
    // partially obscure first item
    QCOMPARE(listview->contentY(), 0);
    listview->setContentY(50);
    QTRY_COMPARE(listview->contentY(), 50);
    listview->setCurrentIndex(0); // change current item back to first one
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    // that shouldn't have caused any movement
    QCOMPARE(listview->contentY(), 50);

    // that even applies to the case where the current item is completely out of the viewport
    listview->setCurrentIndex(25);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    QCOMPARE(listview->contentY(), 50);
}

void tst_QQuickListView2::dragDelegateWithMouseArea()
{
    QFETCH(QQuickItemView::LayoutDirection, layoutDirection);

    QScopedPointer<QQuickView> window(createView());
    QVERIFY(window);
    window->setFlag(Qt::FramelessWindowHint);
    window->setSource(testFileUrl("delegateWithMouseArea.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "list");
    QVERIFY(listview != nullptr);

    const bool horizontal = layoutDirection < QQuickItemView::VerticalTopToBottom;
    listview->setOrientation(horizontal ? QQuickListView::Horizontal : QQuickListView::Vertical);

    if (horizontal)
        listview->setLayoutDirection(static_cast<Qt::LayoutDirection>(layoutDirection));
    else
        listview->setVerticalLayoutDirection(static_cast<QQuickItemView::VerticalLayoutDirection>(layoutDirection));

    QVERIFY(QQuickTest::qWaitForPolish(listview));

    auto contentPosition = [&](QQuickListView *listview) {
        return (listview->orientation() == QQuickListView::Horizontal ? listview->contentX(): listview->contentY());
    };

    qreal expectedContentPosition = contentPosition(listview);
    QPoint startPos = (QPointF(listview->width(), listview->height())/2).toPoint();
    QTest::mousePress(window.data(), Qt::LeftButton, Qt::NoModifier, startPos, 200);

    QPoint dragDelta(0, -10);

    if (layoutDirection == QQuickItemView::RightToLeft || layoutDirection == QQuickItemView::VerticalBottomToTop)
        dragDelta = -dragDelta;
    expectedContentPosition -= dragDelta.y();
    if (horizontal)
        dragDelta = dragDelta.transposed();

    dragListView(window.data(), &startPos, dragDelta);

    QTest::mouseRelease(window.data(), Qt::LeftButton, Qt::NoModifier, startPos, 200);     // Wait 200 ms before we release to avoid trigger a flick

    // wait for the "fixup" animation to finish
    QVERIFY(QTest::qWaitFor([&]()
        { return !listview->isMoving();}
    ));

    QCOMPARE(contentPosition(listview), expectedContentPosition);
}


void tst_QQuickListView2::delegateChooserEnumRole()
{
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("delegateChooserEnumRole.qml")));
    QQuickListView *listview = qobject_cast<QQuickListView*>(window.rootObject());
    QVERIFY(listview);
    QTRY_COMPARE(listview->count(), 3);
    QCOMPARE(listview->itemAtIndex(0)->property("delegateType").toInt(), 0);
    QCOMPARE(listview->itemAtIndex(1)->property("delegateType").toInt(), 1);
    QCOMPARE(listview->itemAtIndex(2)->property("delegateType").toInt(), 2);
}

void tst_QQuickListView2::QTBUG_92809()
{
    QScopedPointer<QQuickView> window(createView());
    QTRY_VERIFY(window);
    window->setSource(testFileUrl("qtbug_92809.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "list");
    QTRY_VERIFY(listview != nullptr);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    listview->setCurrentIndex(1);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    listview->setCurrentIndex(2);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    listview->setCurrentIndex(3);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    QTest::qWait(500);
    listview->setCurrentIndex(10);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    QTest::qWait(500);
    int currentIndex = listview->currentIndex();
    QTRY_COMPARE(currentIndex, 9);
}

void tst_QQuickListView2::footerUpdate()
{
    QScopedPointer<QQuickView> window(createView());
    QTRY_VERIFY(window);
    window->setSource(testFileUrl("footerUpdate.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "list");
    QTRY_VERIFY(listview != nullptr);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    QQuickItem *footer = listview->footerItem();
    QTRY_VERIFY(footer);
    QVERIFY(QQuickTest::qWaitForPolish(footer));
    QTRY_COMPARE(footer->y(), 0);
}

void tst_QQuickListView2::sectionsNoOverlap()
{
    QScopedPointer<QQuickView> window(createView());
    QTRY_VERIFY(window);
    window->setSource(testFileUrl("sectionsNoOverlap.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "list");
    QTRY_VERIFY(listview != nullptr);

    QQuickItem *contentItem = listview->contentItem();
    QTRY_VERIFY(contentItem != nullptr);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    const unsigned int sectionCount = 2, normalDelegateCount = 2;
    const unsigned int expectedSectionHeight = 48;
    const unsigned int expectedNormalDelegateHeight = 40;

    unsigned int normalDelegateCounter = 0;
    for (unsigned int sectionIndex = 0; sectionIndex < sectionCount; ++sectionIndex) {
        QQuickItem *sectionDelegate =
                findItem<QQuickItem>(contentItem, "section" + QString::number(sectionIndex + 1));
        QVERIFY(sectionDelegate);

        QCOMPARE(sectionDelegate->height(), expectedSectionHeight);
        QVERIFY(sectionDelegate->isVisible());
        QCOMPARE(sectionDelegate->y(),
                 qreal(sectionIndex * expectedSectionHeight
                       + (sectionIndex * normalDelegateCount * expectedNormalDelegateHeight)));

        for (; normalDelegateCounter < ((sectionIndex + 1) * normalDelegateCount);
             ++normalDelegateCounter) {
            QQuickItem *normalDelegate = findItem<QQuickItem>(
                    contentItem, "element" + QString::number(normalDelegateCounter + 1));
            QVERIFY(normalDelegate);

            QCOMPARE(normalDelegate->height(), expectedNormalDelegateHeight);
            QVERIFY(normalDelegate->isVisible());
            QCOMPARE(normalDelegate->y(),
                     qreal((sectionIndex + 1) * expectedSectionHeight
                           + normalDelegateCounter * expectedNormalDelegateHeight
                           + listview->spacing() * normalDelegateCounter));
        }
    }
}

void tst_QQuickListView2::metaSequenceAsModel()
{
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("metaSequenceAsModel.qml"));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());
    QStringList strings = qvariant_cast<QStringList>(o->property("texts"));
    QCOMPARE(strings.size(), 2);
    QCOMPARE(strings[0], QStringLiteral("1/2"));
    QCOMPARE(strings[1], QStringLiteral("5/6"));
}

void tst_QQuickListView2::noCrashOnIndexChange()
{
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("noCrashOnIndexChange.qml"));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());

    QObject *delegateModel = qmlContext(o.data())->objectForName("displayDelegateModel");
    QVERIFY(delegateModel);

    QObject *items = qvariant_cast<QObject *>(delegateModel->property("items"));
    QCOMPARE(items->property("name").toString(), QStringLiteral("items"));
    QCOMPARE(items->property("count").toInt(), 4);
}

void tst_QQuickListView2::innerRequired()
{
    QQmlEngine engine;
    const QUrl url(testFileUrl("innerRequired.qml"));
    QQmlComponent component(&engine, url);
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    QScopedPointer<QObject> o(component.create());
    QVERIFY2(!o.isNull(), qPrintable(component.errorString()));

    QQuickListView *a = qobject_cast<QQuickListView *>(
            qmlContext(o.data())->objectForName(QStringLiteral("listView")));
    QVERIFY(a);

    QCOMPARE(a->count(), 2);
    QCOMPARE(a->itemAtIndex(0)->property("age").toInt(), 8);
    QCOMPARE(a->itemAtIndex(0)->property("text").toString(), u"meow");
    QCOMPARE(a->itemAtIndex(1)->property("age").toInt(), 5);
    QCOMPARE(a->itemAtIndex(1)->property("text").toString(), u"woof");
}

void tst_QQuickListView2::boundDelegateComponent()
{
    QQmlEngine engine;
    const QUrl url(testFileUrl("boundDelegateComponent.qml"));
    QQmlComponent c(&engine, url);
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));

    QTest::ignoreMessage(
            QtWarningMsg, qPrintable(QLatin1String("%1:14: ReferenceError: index is not defined")
                                             .arg(url.toString())));

    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());

    QQmlContext *context = qmlContext(o.data());

    QObject *inner = context->objectForName(QLatin1String("listView"));
    QVERIFY(inner != nullptr);
    QQuickListView *listView = qobject_cast<QQuickListView *>(inner);
    QVERIFY(listView != nullptr);
    QObject *item = listView->itemAtIndex(0);
    QVERIFY(item);
    QCOMPARE(item->objectName(), QLatin1String("fooouterundefined"));

    QObject *inner2 = context->objectForName(QLatin1String("listView2"));
    QVERIFY(inner2 != nullptr);
    QQuickListView *listView2 = qobject_cast<QQuickListView *>(inner2);
    QVERIFY(listView2 != nullptr);
    QObject *item2 = listView2->itemAtIndex(0);
    QVERIFY(item2);
    QCOMPARE(item2->objectName(), QLatin1String("fooouter0"));

    QQmlComponent *comp = qobject_cast<QQmlComponent *>(
            context->objectForName(QLatin1String("outerComponent")));
    QVERIFY(comp != nullptr);

    for (int i = 0; i < 3; ++i) {
        QTest::ignoreMessage(
                QtWarningMsg,
                qPrintable(QLatin1String("%1:51:21: ReferenceError: model is not defined")
                                   .arg(url.toString())));
    }

    QScopedPointer<QObject> outerItem(comp->create(context));
    QVERIFY(!outerItem.isNull());
    QQuickListView *innerListView = qobject_cast<QQuickListView *>(
            qmlContext(outerItem.data())->objectForName(QLatin1String("innerListView")));
    QVERIFY(innerListView != nullptr);
    QCOMPARE(innerListView->count(), 3);
    for (int i = 0; i < 3; ++i)
        QVERIFY(innerListView->itemAtIndex(i)->objectName().isEmpty());
}

void tst_QQuickListView2::tapDelegateDuringFlicking_data()
{
    QTest::addColumn<QByteArray>("qmlFile");
    QTest::addColumn<QQuickFlickable::BoundsBehavior>("boundsBehavior");
    QTest::addColumn<bool>("expectCanceled");

    QTest::newRow("Button StopAtBounds") << QByteArray("buttonDelegate.qml")
                                         << QQuickFlickable::BoundsBehavior(QQuickFlickable::StopAtBounds) << false;
    QTest::newRow("MouseArea StopAtBounds") << QByteArray("mouseAreaDelegate.qml")
                                            << QQuickFlickable::BoundsBehavior(QQuickFlickable::StopAtBounds) << true;
    QTest::newRow("Button DragOverBounds") << QByteArray("buttonDelegate.qml")
                                           << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragOverBounds) << false;
    QTest::newRow("MouseArea DragOverBounds") << QByteArray("mouseAreaDelegate.qml")
                                              << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragOverBounds) << true;
    QTest::newRow("Button OvershootBounds") << QByteArray("buttonDelegate.qml")
                                            << QQuickFlickable::BoundsBehavior(QQuickFlickable::OvershootBounds) << false;
    QTest::newRow("MouseArea OvershootBounds") << QByteArray("mouseAreaDelegate.qml")
                                               << QQuickFlickable::BoundsBehavior(QQuickFlickable::OvershootBounds) << true;
    QTest::newRow("Button DragAndOvershootBounds") << QByteArray("buttonDelegate.qml")
                                                   << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragAndOvershootBounds) << false;
    QTest::newRow("MouseArea DragAndOvershootBounds") << QByteArray("mouseAreaDelegate.qml")
                                                      << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragAndOvershootBounds) << true;
}

void tst_QQuickListView2::tapDelegateDuringFlicking() // QTBUG-103832
{
    QFETCH(QByteArray, qmlFile);
    QFETCH(QQuickFlickable::BoundsBehavior, boundsBehavior);
    QFETCH(bool, expectCanceled);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl(qmlFile.constData())));
    QQuickListView *listView = qobject_cast<QQuickListView*>(window.rootObject());
    QVERIFY(listView);
    listView->setBoundsBehavior(boundsBehavior);

    flickWithTouch(&window, {100, 400}, {100, 100});
    QTRY_VERIFY(listView->contentY() > 501); // let it flick some distance
    QVERIFY(listView->isFlicking()); // we want to test the case when it's still moving while we tap
    QVERIFY(listView->isMoving());
    // @y = 400 we pressed the 4th delegate; started flicking, and the press was canceled
    QCOMPARE(listView->property("pressedDelegates").toList().first(), 4);
    // At first glance one would expect MouseArea and Button would be consistent about this;
    // but in fact, before ListView takes over the grab via filtering,
    // Button.pressed transitions to false because QQuickAbstractButtonPrivate::handleMove
    // sees that the touchpoint has strayed outside its bounds, but it does NOT emit the canceled signal
    if (expectCanceled) {
        const QVariantList canceledDelegates = listView->property("canceledDelegates").toList();
        QCOMPARE(canceledDelegates.size(), 1);
        QCOMPARE(canceledDelegates.first(), 4);
    }
    QCOMPARE(listView->property("releasedDelegates").toList().size(), 0);

    // press a delegate during flicking (at y > 501 + 100, so likely delegate 6)
    QTest::touchEvent(&window, touchscreen.get()).press(0, {100, 100});
    QQuickTouchUtils::flush(&window);
    // The press will stop listView from flicking, but it will still be "moving", which
    // means that the user is still interacting with it
    QVERIFY(!listView->isFlicking());
    QVERIFY(!listView->isDragging());
    QVERIFY(listView->isMoving());
    QTest::touchEvent(&window, touchscreen.get()).release(0, {100, 100});
    QQuickTouchUtils::flush(&window);
    // Releasing while "flicking" is false will stop the flicking
    // session, and set "moving" to false
    QVERIFY(!listView->isMoving());
    QVERIFY(!listView->isFlicking());
    QVERIFY(!listView->isDragging());

    const QVariantList pressedDelegates = listView->property("pressedDelegates").toList();
    const QVariantList releasedDelegates = listView->property("releasedDelegates").toList();
    const QVariantList tappedDelegates = listView->property("tappedDelegates").toList();
    const QVariantList canceledDelegates = listView->property("canceledDelegates").toList();

    qCDebug(lcTests) << "pressed" << pressedDelegates; // usually [4, 6]
    qCDebug(lcTests) << "released" << releasedDelegates;
    qCDebug(lcTests) << "tapped" << tappedDelegates;
    qCDebug(lcTests) << "canceled" << canceledDelegates;

    // Since the flickable was already moving (that is, the user was interacting with
    // it), the second tap was only used to stop the flicking. Hence, no delegates
    // received any pointer events.
    const int lastPressed = pressedDelegates.last().toInt();
    QCOMPARE(lastPressed, 4); // Nothing changed since the beginning
    QVERIFY(releasedDelegates.isEmpty());
    QVERIFY(tappedDelegates.isEmpty());
    QCOMPARE(canceledDelegates.size(), expectCanceled ? 1 : 0); // only the first press was canceled, not the second
}

void tst_QQuickListView2::flickDuringFlicking_data()
{
    QTest::addColumn<QByteArray>("qmlFile");
    QTest::addColumn<QQuickFlickable::BoundsBehavior>("boundsBehavior");

    QTest::newRow("Button StopAtBounds") << QByteArray("buttonDelegate.qml")
                                         << QQuickFlickable::BoundsBehavior(QQuickFlickable::StopAtBounds);
    QTest::newRow("MouseArea StopAtBounds") << QByteArray("mouseAreaDelegate.qml")
                                            << QQuickFlickable::BoundsBehavior(QQuickFlickable::StopAtBounds);
    QTest::newRow("Button DragOverBounds") << QByteArray("buttonDelegate.qml")
                                           << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragOverBounds);
    QTest::newRow("MouseArea DragOverBounds") << QByteArray("mouseAreaDelegate.qml")
                                              << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragOverBounds);
    QTest::newRow("Button OvershootBounds") << QByteArray("buttonDelegate.qml")
                                            << QQuickFlickable::BoundsBehavior(QQuickFlickable::OvershootBounds);
    QTest::newRow("MouseArea OvershootBounds") << QByteArray("mouseAreaDelegate.qml")
                                               << QQuickFlickable::BoundsBehavior(QQuickFlickable::OvershootBounds);
    QTest::newRow("Button DragAndOvershootBounds") << QByteArray("buttonDelegate.qml")
                                                   << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragAndOvershootBounds);
    QTest::newRow("MouseArea DragAndOvershootBounds") << QByteArray("mouseAreaDelegate.qml")
                                                      << QQuickFlickable::BoundsBehavior(QQuickFlickable::DragAndOvershootBounds);
}

void tst_QQuickListView2::flickDuringFlicking() // QTBUG-103832
{
    QFETCH(QByteArray, qmlFile);
    QFETCH(QQuickFlickable::BoundsBehavior, boundsBehavior);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl(qmlFile.constData())));
    QQuickListView *listView = qobject_cast<QQuickListView*>(window.rootObject());
    QVERIFY(listView);
    listView->setBoundsBehavior(boundsBehavior);

    flickWithTouch(&window, {100, 400}, {100, 100});
    // let it flick some distance
    QTRY_COMPARE_GT(listView->contentY(), 500);
    QVERIFY(listView->isFlicking()); // we want to test the case when it's moving and then we flick again
    const qreal posBeforeSecondFlick = listView->contentY();

    // flick again during flicking, and make sure that it doesn't jump back to the first delegate,
    // but flicks incrementally further from the position at that time
    QTest::touchEvent(&window, touchscreen.get()).press(0, {100, 400});
    QQuickTouchUtils::flush(&window);
    qCDebug(lcTests) << "second press: contentY" << posBeforeSecondFlick << "->" << listView->contentY();
    qCDebug(lcTests) << "pressed delegates" << listView->property("pressedDelegates").toList();
    QVERIFY(listView->contentY() >= posBeforeSecondFlick);

    QTest::qWait(20);
    QTest::touchEvent(&window, touchscreen.get()).move(0, {100, 300});
    QQuickTouchUtils::flush(&window);
    qCDebug(lcTests) << "first move after second press: contentY" << posBeforeSecondFlick << "->" << listView->contentY();
    QVERIFY(listView->contentY() >= posBeforeSecondFlick);

    QTest::qWait(20);
    QTest::touchEvent(&window, touchscreen.get()).move(0, {100, 200});
    QQuickTouchUtils::flush(&window);
    qCDebug(lcTests) << "second move after second press: contentY" << posBeforeSecondFlick << "->" << listView->contentY();
    QVERIFY(listView->contentY() >= posBeforeSecondFlick + 100);

    QTest::touchEvent(&window, touchscreen.get()).release(0, {100, 100});
}

void tst_QQuickListView2::flickWithTouch(QQuickWindow *window, const QPoint &from, const QPoint &to)
{
    QTest::touchEvent(window, touchscreen.get()).press(0, from, window);
    QQuickTouchUtils::flush(window);

    QPoint diff = to - from;
    for (int i = 1; i <= 8; ++i) {
        QTest::touchEvent(window, touchscreen.get()).move(0, from + i * diff / 8, window);
        QQuickTouchUtils::flush(window);
    }
    QTest::touchEvent(window, touchscreen.get()).release(0, to, window);
    QQuickTouchUtils::flush(window);
}

class SingletonModel : public QStringListModel
{
    Q_OBJECT
public:
    SingletonModel(QObject* parent = nullptr) : QStringListModel(parent) { }
};

void tst_QQuickListView2::singletonModelLifetime()
{
    // this does not really test any functionality of listview, but we do not have a good way
    // to unit test QQmlAdaptorModel in isolation.
    qmlRegisterSingletonType<SingletonModel>("SingletonModelLifeTimeTest", 1, 0, "SingletonModel",
            [](QQmlEngine* , QJSEngine*) -> QObject* { return new SingletonModel; });

    QQmlApplicationEngine engine(testFile("singletonModelLifetime.qml"));
    // needs event loop iteration for callLater to execute
    QTRY_VERIFY(engine.rootObjects().first()->property("alive").toBool());
}

void tst_QQuickListView2::delegateModelRefresh()
{
    // Test case originates from QTBUG-100161
    QQmlApplicationEngine engine(testFile("delegateModelRefresh.qml"));
    QVERIFY(!engine.rootObjects().isEmpty());
    // needs event loop iteration for callLater to execute
    QTRY_VERIFY(engine.rootObjects().first()->property("done").toBool());
}

void tst_QQuickListView2::wheelSnap()
{
    QFETCH(QQuickListView::Orientation, orientation);
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QQuickItemView::VerticalLayoutDirection, verticalLayoutDirection);
    QFETCH(QQuickItemView::HighlightRangeMode, highlightRangeMode);
    QFETCH(QPoint, forwardAngleDelta);
    QFETCH(qreal, snapAlignment);
    QFETCH(qreal, endExtent);
    QFETCH(qreal, startExtent);
    QFETCH(qreal, preferredHighlightBegin);
    QFETCH(qreal, preferredHighlightEnd);

    // Helpers begin
    quint64 timestamp = 10;
    auto sendWheelEvent = [&timestamp](QQuickView *window, const QPoint &angleDelta) {
        QPoint pos(100, 100);
        QWheelEvent event(pos, window->mapToGlobal(pos), QPoint(), angleDelta, Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        event.setAccepted(false);
        event.setTimestamp(timestamp);
        QGuiApplication::sendEvent(window, &event);
        timestamp += 50;
    };

    auto atEnd = [&layoutDirection, &orientation,
                  &verticalLayoutDirection](QQuickListView *listview) {
        if (orientation == QQuickListView::Horizontal) {
            if (layoutDirection == Qt::LeftToRight)
                return listview->isAtXEnd();

            return listview->isAtXBeginning();
        } else {
            if (verticalLayoutDirection == QQuickItemView::VerticalLayoutDirection::TopToBottom)
                return listview->isAtYEnd();

            return listview->isAtYBeginning();
        }
    };

    auto atBegin = [&layoutDirection, &orientation,
                    &verticalLayoutDirection](QQuickListView *listview) {
        if (orientation == QQuickListView::Horizontal) {
            if (layoutDirection == Qt::LeftToRight)
                return listview->isAtXBeginning();

            return listview->isAtXEnd();
        } else {
            if (verticalLayoutDirection == QQuickItemView::VerticalLayoutDirection::TopToBottom)
                return listview->isAtYBeginning();

            return listview->isAtYEnd();
        }
    };
    // Helpers end

    QScopedPointer<QQuickView> window(createView());
    QTRY_VERIFY(window);
    QQuickViewTestUtils::moveMouseAway(window.data());
    window->setSource(testFileUrl("snapOneItem.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = qobject_cast<QQuickListView *>(window->rootObject());
    QTRY_VERIFY(listview);

    listview->setOrientation(orientation);
    listview->setVerticalLayoutDirection(verticalLayoutDirection);
    listview->setLayoutDirection(layoutDirection);
    listview->setHighlightRangeMode(highlightRangeMode);
    listview->setPreferredHighlightBegin(preferredHighlightBegin);
    listview->setPreferredHighlightEnd(preferredHighlightEnd);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    QQuickItem *contentItem = listview->contentItem();
    QTRY_VERIFY(contentItem);

    QSignalSpy currentIndexSpy(listview, &QQuickListView::currentIndexChanged);

    // confirm that a flick hits the next item boundary
    int indexCounter = 0;
    sendWheelEvent(window.data(), forwardAngleDelta);
    QTRY_VERIFY(listview->isMoving() == false); // wait until it stops

    if (orientation == QQuickListView::Vertical)
        QCOMPARE(listview->contentY(), snapAlignment);
    else
        QCOMPARE(listview->contentX(), snapAlignment);

    if (highlightRangeMode == QQuickItemView::StrictlyEnforceRange) {
        ++indexCounter;
        QTRY_VERIFY(listview->currentIndex() == indexCounter);
    }

    // flick to end
    do {
        sendWheelEvent(window.data(), forwardAngleDelta);
        QTRY_VERIFY(listview->isMoving() == false); // wait until it stops
        if (highlightRangeMode == QQuickItemView::StrictlyEnforceRange) {
            ++indexCounter;
            QTRY_VERIFY(listview->currentIndex() == indexCounter);
        }
    } while (!atEnd(listview));

    if (orientation == QQuickListView::Vertical)
        QCOMPARE(listview->contentY(), endExtent);
    else
        QCOMPARE(listview->contentX(), endExtent);

    if (highlightRangeMode == QQuickItemView::StrictlyEnforceRange) {
        QCOMPARE(listview->currentIndex(), listview->count() - 1);
        QCOMPARE(currentIndexSpy.count(), listview->count() - 1);
    }

    // flick to start
    const QPoint backwardAngleDelta(-forwardAngleDelta.x(), -forwardAngleDelta.y());
    do {
        sendWheelEvent(window.data(), backwardAngleDelta);
        QTRY_VERIFY(listview->isMoving() == false); // wait until it stops
        if (highlightRangeMode == QQuickItemView::StrictlyEnforceRange) {
            --indexCounter;
            QTRY_VERIFY(listview->currentIndex() == indexCounter);
        }
    } while (!atBegin(listview));

    if (orientation == QQuickListView::Vertical)
        QCOMPARE(listview->contentY(), startExtent);
    else
        QCOMPARE(listview->contentX(), startExtent);

    if (highlightRangeMode == QQuickItemView::StrictlyEnforceRange) {
        QCOMPARE(listview->currentIndex(), 0);
        QCOMPARE(currentIndexSpy.count(), (listview->count() - 1) * 2);
    }
}

void tst_QQuickListView2::wheelSnap_data()
{
    QTest::addColumn<QQuickListView::Orientation>("orientation");
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QQuickItemView::VerticalLayoutDirection>("verticalLayoutDirection");
    QTest::addColumn<QQuickItemView::HighlightRangeMode>("highlightRangeMode");
    QTest::addColumn<QPoint>("forwardAngleDelta");
    QTest::addColumn<qreal>("snapAlignment");
    QTest::addColumn<qreal>("endExtent");
    QTest::addColumn<qreal>("startExtent");
    QTest::addColumn<qreal>("preferredHighlightBegin");
    QTest::addColumn<qreal>("preferredHighlightEnd");

    QTest::newRow("vertical, top to bottom")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::NoHighlightRange << QPoint(20, -240) << 200.0 << 600.0 << 0.0 << 0.0
            << 0.0;

    QTest::newRow("vertical, bottom to top")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::BottomToTop
            << QQuickItemView::NoHighlightRange << QPoint(20, 240) << -400.0 << -800.0 << -200.0
            << 0.0 << 0.0;

    QTest::newRow("horizontal, left to right")
            << QQuickListView::Horizontal << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::NoHighlightRange << QPoint(-240, 20) << 200.0 << 600.0 << 0.0 << 0.0
            << 0.0;

    QTest::newRow("horizontal, right to left")
            << QQuickListView::Horizontal << Qt::RightToLeft << QQuickItemView::TopToBottom
            << QQuickItemView::NoHighlightRange << QPoint(240, 20) << -400.0 << -800.0 << -200.0
            << 0.0 << 0.0;

    QTest::newRow("vertical, top to bottom, enforce range")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::StrictlyEnforceRange << QPoint(20, -240) << 200.0 << 600.0 << 0.0
            << 0.0 << 0.0;

    QTest::newRow("vertical, bottom to top, enforce range")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::BottomToTop
            << QQuickItemView::StrictlyEnforceRange << QPoint(20, 240) << -400.0 << -800.0 << -200.0
            << 0.0 << 0.0;

    QTest::newRow("horizontal, left to right, enforce range")
            << QQuickListView::Horizontal << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::StrictlyEnforceRange << QPoint(-240, 20) << 200.0 << 600.0 << 0.0
            << 0.0 << 0.0;

    QTest::newRow("horizontal, right to left, enforce range")
            << QQuickListView::Horizontal << Qt::RightToLeft << QQuickItemView::TopToBottom
            << QQuickItemView::StrictlyEnforceRange << QPoint(240, 20) << -400.0 << -800.0 << -200.0
            << 0.0 << 0.0;

    QTest::newRow("vertical, top to bottom, apply range")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::ApplyRange << QPoint(20, -240) << 200.0 << 600.0 << 0.0 << 0.0
            << 0.0;

    QTest::newRow("vertical, bottom to top, apply range")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::BottomToTop
            << QQuickItemView::ApplyRange << QPoint(20, 240) << -400.0 << -800.0 << -200.0 << 0.0
            << 0.0;

    QTest::newRow("horizontal, left to right, apply range")
            << QQuickListView::Horizontal << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::ApplyRange << QPoint(-240, 20) << 200.0 << 600.0 << 0.0 << 0.0
            << 0.0;

    QTest::newRow("horizontal, right to left, apply range")
            << QQuickListView::Horizontal << Qt::RightToLeft << QQuickItemView::TopToBottom
            << QQuickItemView::ApplyRange << QPoint(240, 20) << -400.0 << -800.0 << -200.0 << 0.0
            << 0.0;

    QTest::newRow("vertical, top to bottom with highlightRange")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::NoHighlightRange << QPoint(20, -240) << 190.0 << 600.0 << 0.0 << 10.0
            << 210.0;

    QTest::newRow("vertical, bottom to top with highlightRange")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::BottomToTop
            << QQuickItemView::NoHighlightRange << QPoint(20, 240) << -390.0 << -800.0 << -200.0
            << 10.0 << 210.0;

    QTest::newRow("horizontal, left to right with highlightRange")
            << QQuickListView::Horizontal << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::NoHighlightRange << QPoint(-240, 20) << 190.0 << 600.0 << 0.0 << 10.0
            << 210.0;

    QTest::newRow("horizontal, right to left with highlightRange")
            << QQuickListView::Horizontal << Qt::RightToLeft << QQuickItemView::TopToBottom
            << QQuickItemView::NoHighlightRange << QPoint(240, 20) << -390.0 << -800.0 << -200.0
            << 10.0 << 210.0;

    QTest::newRow("vertical, top to bottom, enforce range with highlightRange")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::StrictlyEnforceRange << QPoint(20, -240) << 190.0 << 590.0 << -10.0
            << 10.0 << 210.0;

    QTest::newRow("vertical, bottom to top, enforce range with highlightRange")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::BottomToTop
            << QQuickItemView::StrictlyEnforceRange << QPoint(20, 240) << -390.0 << -790.0 << -190.0
            << 10.0 << 210.0;

    QTest::newRow("horizontal, left to right, enforce range with highlightRange")
            << QQuickListView::Horizontal << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::StrictlyEnforceRange << QPoint(-240, 20) << 190.0 << 590.0 << -10.0
            << 10.0 << 210.0;

    QTest::newRow("horizontal, right to left, enforce range with highlightRange")
            << QQuickListView::Horizontal << Qt::RightToLeft << QQuickItemView::TopToBottom
            << QQuickItemView::StrictlyEnforceRange << QPoint(240, 20) << -390.0 << -790.0 << -190.0
            << 10.0 << 210.0;

    QTest::newRow("vertical, top to bottom, apply range with highlightRange")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::ApplyRange << QPoint(20, -240) << 190.0 << 600.0 << 0.0 << 10.0
            << 210.0;

    QTest::newRow("vertical, bottom to top, apply range with highlightRange")
            << QQuickListView::Vertical << Qt::LeftToRight << QQuickItemView::BottomToTop
            << QQuickItemView::ApplyRange << QPoint(20, 240) << -390.0 << -800.0 << -200.0 << 10.0
            << 210.0;

    QTest::newRow("horizontal, left to right, apply range with highlightRange")
            << QQuickListView::Horizontal << Qt::LeftToRight << QQuickItemView::TopToBottom
            << QQuickItemView::ApplyRange << QPoint(-240, 20) << 190.0 << 600.0 << 0.0 << 10.0
            << 210.0;

    QTest::newRow("horizontal, right to left, apply range with highlightRange")
            << QQuickListView::Horizontal << Qt::RightToLeft << QQuickItemView::TopToBottom
            << QQuickItemView::ApplyRange << QPoint(240, 20) << -390.0 << -800.0 << -200.0 << 10.0
            << 210.0;
}

void tst_QQuickListView2::nestedWheelSnap()
{
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("nestedSnap.qml")));

    quint64 timestamp = 10;
    auto sendWheelEvent = [&timestamp, &window](const QPoint &pixelDelta, Qt::ScrollPhase phase) {
        const QPoint pos(100, 100);
        QWheelEvent event(pos, window.mapToGlobal(pos), pixelDelta, pixelDelta, Qt::NoButton,
                          Qt::NoModifier, phase, false, Qt::MouseEventSynthesizedBySystem);
        event.setAccepted(false);
        event.setTimestamp(timestamp);
        QGuiApplication::sendEvent(&window, &event);
        timestamp += 50;
    };

    QQuickListView *outerListView = qobject_cast<QQuickListView *>(window.rootObject());
    QTRY_VERIFY(outerListView);
    QSignalSpy outerCurrentIndexSpy(outerListView, &QQuickListView::currentIndexChanged);
    int movingAtIndex = -1;

    // send horizontal pixel-delta wheel events with phases; confirm that ListView hits the next item boundary
    sendWheelEvent({}, Qt::ScrollBegin);
    for (int i = 1; i < 4; ++i) {
        sendWheelEvent({-50, 0}, Qt::ScrollUpdate);
        if (movingAtIndex < 0 && outerListView->isMoving())
            movingAtIndex = i;
    }
    QVERIFY(outerListView->isDragging());
    sendWheelEvent({}, Qt::ScrollEnd);
    QCOMPARE(outerListView->isDragging(), false);
    QTRY_COMPARE(outerListView->isMoving(), false); // wait until it stops
    qCDebug(lcTests) << "outer got moving after" << movingAtIndex
                     << "horizontal events; stopped at" << outerListView->contentX() << outerListView->currentIndex();
    QCOMPARE_GT(movingAtIndex, 0);
    QCOMPARE(outerListView->contentX(), 300);
    QCOMPARE(outerCurrentIndexSpy.size(), 1);

    movingAtIndex = -1;
    QQuickListView *innerListView = qobject_cast<QQuickListView *>(outerListView->currentItem());
    QTRY_VERIFY(innerListView);
    QSignalSpy innerCurrentIndexSpy(innerListView, &QQuickListView::currentIndexChanged);

    // send vertical pixel-delta wheel events with phases; confirm that ListView hits the next item boundary
    sendWheelEvent({}, Qt::ScrollBegin);
    for (int i = 1; i < 4; ++i) {
        sendWheelEvent({0, -50}, Qt::ScrollUpdate);
        if (movingAtIndex < 0 && innerListView->isMoving())
            movingAtIndex = i;
    }
    QVERIFY(innerListView->isDragging());
    sendWheelEvent({}, Qt::ScrollEnd);
    QCOMPARE(innerListView->isDragging(), false);
    QTRY_COMPARE(innerListView->isMoving(), false); // wait until it stops
    qCDebug(lcTests) << "inner got moving after" << movingAtIndex
                     << "vertical events; stopped at" << innerListView->contentY() << innerListView->currentIndex();
    QCOMPARE_GT(movingAtIndex, 0);
    QCOMPARE(innerListView->contentY(), 300);
    QCOMPARE(innerCurrentIndexSpy.size(), 1);
}

class FriendlyItemView : public QQuickItemView
{
    friend class ItemViewAccessor;
};

class ItemViewAccessor
{
public:
    ItemViewAccessor(QQuickItemView *itemView) :
        mItemView(reinterpret_cast<FriendlyItemView*>(itemView))
    {
    }

    qreal maxXExtent() const
    {
        return mItemView->maxXExtent();
    }

    qreal maxYExtent() const
    {
        return mItemView->maxYExtent();
    }

private:
    FriendlyItemView *mItemView = nullptr;
};

void tst_QQuickListView2::maxExtent_data()
{
    QTest::addColumn<QString>("qmlFilePath");
    QTest::addRow("maxXExtent") << "maxXExtent.qml";
    QTest::addRow("maxYExtent") << "maxYExtent.qml";
}

void tst_QQuickListView2::maxExtent()
{
    QFETCH(QString, qmlFilePath);

    QScopedPointer<QQuickView> window(createView());
    QVERIFY(window);
    window->setSource(testFileUrl(qmlFilePath));
    QVERIFY2(window->status() == QQuickView::Ready, qPrintable(QDebug::toString(window->errors())));
    window->resize(640, 480);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *view = window->rootObject()->property("view").value<QQuickListView*>();
    QVERIFY(view);
    ItemViewAccessor viewAccessor(view);
    if (view->orientation() == QQuickListView::Vertical)
        QCOMPARE(viewAccessor.maxXExtent(), 0);
    else if (view->orientation() == QQuickListView::Horizontal)
        QCOMPARE(viewAccessor.maxYExtent(), 0);
}

void tst_QQuickListView2::isCurrentItem_DelegateModel()
{
    QScopedPointer<QQuickView> window(createView());
    window->setSource(testFileUrl("qtbug86744.qml"));
    window->resize(640, 480);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));
    QQuickListView* listView = window->rootObject()->findChild<QQuickListView*>("listView");
    QVERIFY(listView);
    QVariant value = listView->itemAtIndex(1)->property("isCurrent");
    QVERIFY(value.toBool() == true);
}

void tst_QQuickListView2::isCurrentItem_NoRegressionWithDelegateModelGroups()
{
    QScopedPointer<QQuickView> window(createView());
    window->setSource(testFileUrl("qtbug98315.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));
    QQuickListView* listView = window->rootObject()->findChild<QQuickListView*>("listView");
    QVERIFY(listView);

    QQuickItem *item3 = listView->itemAtIndex(1);
    QVERIFY(item3);
    QCOMPARE(item3->property("isCurrent").toBool(), true);

    QObject *item0 = listView->itemAtIndex(0);
    QVERIFY(item0);
    QCOMPARE(item0->property("isCurrent").toBool(), false);

    // Press left arrow key -> Item 1 should become current, Item 3 should not
    // be current anymore. After a previous fix of QTBUG-86744 it was working
    // incorrectly - see QTBUG-98315
    QVERIFY(QTest::qWaitForWindowActive(window.get()));
    QTest::keyPress(window.get(), Qt::Key_Left);

    QTRY_COMPARE(item0->property("isCurrent").toBool(), true);
    QCOMPARE(item3->property("isCurrent").toBool(), false);
}

void tst_QQuickListView2::pullbackSparseList() // QTBUG_104679
{
    // check if PullbackHeader crashes
    QScopedPointer<QQuickView> window(createView());
    QVERIFY(window);
    window->setSource(testFileUrl("qtbug104679_header.qml"));
    QVERIFY2(window->status() == QQuickView::Ready, qPrintable(QDebug::toString(window->errors())));
    window->resize(640, 480);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    // check if PullbackFooter crashes
    window.reset(createView());
    QVERIFY(window);
    window->setSource(testFileUrl("qtbug104679_footer.qml"));
    QVERIFY2(window->status() == QQuickView::Ready, qPrintable(QDebug::toString(window->errors())));
    window->resize(640, 480);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));
}

void tst_QQuickListView2::highlightWithBound()
{
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("highlightWithBound.qml"));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());
    QQuickListView *listView = qobject_cast<QQuickListView *>(o.data());
    QVERIFY(listView);
    QQuickItem *highlight = listView->highlightItem();
    QVERIFY(highlight);
    QCOMPARE(highlight->objectName(), QStringLiteral("highlight"));
}

void tst_QQuickListView2::sectionIsCompatibleWithBoundComponents()
{
    QTest::failOnWarning(".?");
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("sectionBoundComponent.qml"));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> o(c.create());
    QVERIFY(!o.isNull());
    QQuickListView *listView = qobject_cast<QQuickListView *>(o.data());
    QVERIFY(listView);
    QTRY_COMPARE(listView->currentSection(), "42");
}

void tst_QQuickListView2::sectionGeometryChange()
{
    QScopedPointer<QQuickView> window(createView());
    QTRY_VERIFY(window);
    window->setSource(testFileUrl("sectionGeometryChange.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "list");
    QTRY_VERIFY(listview);

    QQuickItem *contentItem = listview->contentItem();
    QTRY_VERIFY(contentItem);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    QQuickItem *section1 = findItem<QQuickItem>(contentItem, "Section1");
    QVERIFY(section1);
    QQuickItem *element1 = findItem<QQuickItem>(contentItem, "Element1");
    QVERIFY(element1);

    QCOMPARE(element1->y(), section1->y() + section1->height());

    // Update the height of the section delegate and verify that the next element is not overlapping
    section1->setHeight(section1->height() + 10);
    QTRY_COMPARE(element1->y(), section1->y() + section1->height());
}

void tst_QQuickListView2::areaZeroviewDoesNotNeedlesslyPopulateWholeModel()
{
    QTest::failOnWarning(QRegularExpression(".*"));
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("areaZeroView.qml"));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    std::unique_ptr<QObject> root(c.create());
    QVERIFY(root);
    auto delegateCreationCounter = [&]() {
        return root->property("delegateCreationCounter").toInt();
    };
    // wait for onComplete to be settled
    QTRY_VERIFY(delegateCreationCounter() != 0);
    auto view = qobject_cast<QQuickListView *>(qmlContext(root.get())->objectForName("lv"));
    QVERIFY(view);
    QCOMPARE(view->count(), 6'000);
    // we use 100, which is < 6000, but larger than the actual expected value
    // that's to give the test some leniency in case the ListView implementation
    // changes in the future to instantiate a few more items outside of the viewport
    QVERIFY(delegateCreationCounter() < 100);
}

void tst_QQuickListView2::delegateContextHandling()
{
    QQmlEngine engine;
    QQmlComponent c(&engine, testFileUrl("delegateContextHandling.qml"));
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    std::unique_ptr<QObject> o(c.create());
    QVERIFY(o);

    for (int i = 0; i < 10; ++i) {
        QQuickItem *delegate = nullptr;
        QMetaObject::invokeMethod(o.get(), "toggle", Q_RETURN_ARG(QQuickItem *, delegate));
        QVERIFY(delegate);
    }

}

class TestFetchMoreModel : public QAbstractListModel
{
    Q_OBJECT

public:
    QVariant data(const QModelIndex& index, int role) const override
    {
        if (role == Qt::DisplayRole)
            return QString::number(index.row());
        return {};
    }

    int columnCount(const QModelIndex&) const override { return 1; }

    int rowCount(const QModelIndex& parent) const override
    {
        return parent.isValid() ? 0 : m_lines;
    }

    QModelIndex parent(const QModelIndex&) const override { return {}; }

    bool canFetchMore(const QModelIndex &) const override { return true; }

    void fetchMore(const QModelIndex & parent) override
    {
        if (Q_UNLIKELY(parent.isValid()))
            return;
        beginInsertRows(parent, m_lines, m_lines);
        m_lines++;
        endInsertRows();
    }

    int m_lines = 3;
};

void tst_QQuickListView2::fetchMore_data()
{
    QTest::addColumn<bool>("reuseItems");
    QTest::addColumn<int>("cacheBuffer");

    QTest::newRow("no reuseItems, default buffer") << false << -1;
    QTest::newRow("reuseItems, default buffer") << true << -1;
    QTest::newRow("no reuseItems, no buffer") << false << 0;
    QTest::newRow("reuseItems, no buffer") << true << 0;
    QTest::newRow("no reuseItems, buffer 100 px") << false << 100;
    QTest::newRow("reuseItems, buffer 100 px") << true << 100;
}

void tst_QQuickListView2::fetchMore() // QTBUG-95107
{
    QFETCH(bool, reuseItems);
    QFETCH(int, cacheBuffer);

    TestFetchMoreModel model;
    qmlRegisterSingletonInstance("org.qtproject.Test", 1, 0, "FetchMoreModel", &model);
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("fetchMore.qml")));
    auto *listView = qobject_cast<QQuickListView*>(window.rootObject());
    QVERIFY(listView);
    listView->setReuseItems(reuseItems);
    if (cacheBuffer >= 0)
        listView->setCacheBuffer(cacheBuffer);

    for (int i = 0; i < 3; ++i) {
        const int rowCount = listView->count();
        if (lcTests().isDebugEnabled()) QTest::qWait(1000);
        listView->flick(0, -5000);
        QTRY_VERIFY(!listView->isMoving());
        qCDebug(lcTests) << "after flick: contentY" << listView->contentY()
                         << "rows" << rowCount << "->" << listView->count();
        QCOMPARE_GT(listView->count(), rowCount);
        QCOMPARE_GE(model.m_lines, listView->count()); // fetchMore() was called
    }
}

void tst_QQuickListView2::reusedItemsAfterModelChange()
{
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("reuseItemsModelChange.qml")));
    auto *listView = qobject_cast<QQuickListView *>(window.rootObject());
    QVERIFY(listView);
    QVERIFY(listView->reuseItems());

    // Scroll away and back, so that the rows that left the view are in the reuse pool.
    listView->positionViewAtIndex(50, QQuickListView::Beginning);
    listView->positionViewAtIndex(0, QQuickListView::Beginning);
    QCOMPARE_GT(QQuickItemViewPrivate::get(listView)->model->poolSize(), 0);

    // Each row must show the new model's data at its index, not the old model's.
    listView->setModel(listView->property("modelB"));
    QVERIFY(QQuickTest::qWaitForPolish(listView));
    for (int i = 0; i < listView->count(); ++i) {
        QQuickItem *item = listView->itemAtIndex(i);
        if (!item)
            continue;
        QCOMPARE(item->property("index").toInt(), i);
        QCOMPARE(item->property("name").toString(), QStringLiteral("B%1").arg(i));
    }
}

void tst_QQuickListView2::changingOrientationResetsPreviousAxisValues_data()
{
    QTest::addColumn<QByteArray>("sourceFile");
    QTest::newRow("ObjectModel") << QByteArray("changingOrientationWithObjectModel.qml");
    QTest::newRow("ListModel") << QByteArray("changingOrientationWithListModel.qml");
}

void tst_QQuickListView2::changingOrientationResetsPreviousAxisValues() // QTBUG-115696
{
    QFETCH(QByteArray, sourceFile);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl(QString::fromLatin1(sourceFile))));
    auto *listView = qobject_cast<QQuickListView *>(window.rootObject());
    QVERIFY(listView);

    // Starts of with vertical orientation. X should be 0 for all delegates, but not Y.
    QVERIFY(listView->property("isXReset").toBool());
    QVERIFY(!listView->property("isYReset").toBool());

    listView->setOrientation(QQuickListView::Orientation::Horizontal);

    // Y should be 0 for all delegates, but not X.
    QVERIFY(!listView->property("isXReset").toBool());
    QVERIFY(listView->property("isYReset").toBool());

    listView->setOrientation(QQuickListView::Orientation::Vertical);

    // X should be 0 for all delegates, but not Y.
    QVERIFY(listView->property("isXReset").toBool());
    QVERIFY(!listView->property("isYReset").toBool());
}

void tst_QQuickListView2::bindingDirectlyOnPositionInHeaderAndFooterDelegates_data()
{
    QTest::addColumn<QByteArray>("sourceFile");
    QTest::addColumn<qreal(QQuickItem::*)()const>("pos");
    QTest::addColumn<qreal(QQuickItem::*)()const>("size");
    QTest::newRow("XPosition") << QByteArray("bindOnHeaderAndFooterXPosition.qml") << &QQuickItem::x << &QQuickItem::width;
    QTest::newRow("YPosition") << QByteArray("bindOnHeaderAndFooterYPosition.qml") << &QQuickItem::y << &QQuickItem::height;
}
void tst_QQuickListView2::bindingDirectlyOnPositionInHeaderAndFooterDelegates()
{

    typedef qreal (QQuickItem::*position_func_t)() const;
    QFETCH(QByteArray, sourceFile);
    QFETCH(position_func_t, pos);
    QFETCH(position_func_t, size);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl(QString::fromLatin1(sourceFile))));
    auto *listView = qobject_cast<QQuickListView *>(window.rootObject());
    QVERIFY(listView);

    const qreal widthOrHeight = (listView->*size)();

    QCOMPARE((listView->headerItem()->*pos)(), (widthOrHeight - 50) / 2);
    QCOMPARE((listView->footerItem()->*pos)(), (widthOrHeight - 50) / 2);

    // Verify that the "regular" delegate items, don't honor x and y bindings.
    // This should only be allowed for header and footer delegates.
    for (int i = 0; i < listView->count(); ++i)
        QCOMPARE((listView->itemAtIndex(i)->*pos)(), 0);
}

void tst_QQuickListView2::clearObjectListModel()
{
    QQmlEngine engine;
    QQmlComponent delegate(&engine);

    // Need one required property to trigger the incremental rebuilding of metaobjects.
    delegate.setData("import QtQuick\nItem { required property int index }", QUrl());

    QQuickListView list;
    engine.setContextForObject(&list, engine.rootContext());
    list.setDelegate(&delegate);
    list.setWidth(640);
    list.setHeight(480);

    QScopedPointer modelObject(new QObject);

    // Use a list that might also carry something non-QObject

    list.setModel(QVariantList {
        QVariant::fromValue(modelObject.data()),
        QVariant::fromValue(modelObject.data())
    });

    QVERIFY(list.itemAtIndex(0));

    modelObject.reset();

    // list should not access dangling pointer from old model data anymore.
    list.setModel(QVariantList());

    QVERIFY(!list.itemAtIndex(0));
}

void tst_QQuickListView2::gadgetModelSections()
{
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("gadgetlist.qml")));
    QQuickListView *listview = qobject_cast<QQuickListView*>(window.rootObject());
    QTRY_VERIFY(listview);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    QCOMPARE(listview->count(), 4);
    QCOMPARE(listview->currentSection(), "small");
}

void tst_QQuickListView2::visibleBoundToCountGreaterThanZero()
{
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("visibleBoundToCountGreaterThanZero.qml")));

    auto *listView = window.rootObject()->property("listView").value<QQuickListView *>();
    QVERIFY(listView);

    QSignalSpy countChangedSpy(listView, SIGNAL(countChanged()));
    QVERIFY(countChangedSpy.isValid());

    QTRY_COMPARE_GT_WITH_TIMEOUT(listView->count(), 1, oneSecondInMs);
    // Using the TRY variant here as well is necessary.
    QTRY_COMPARE_GT_WITH_TIMEOUT(countChangedSpy.count(), 1, oneSecondInMs);
    QVERIFY(listView->isVisible());
}

void tst_QQuickListView2::setDelegateAfterModel()
{
    QQmlEngine engine;
    const QUrl url = testFileUrl("setDelegateAfterModel.qml");
    QQmlComponent component(&engine, url);
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    // If the model was lost by setting the delegate, the count would be 0.
    QCOMPARE(object->property("count").toInt(), 3);

    QTest::ignoreMessage(
            QtWarningMsg,
            qPrintable(url.toString() + ":17:5: QML ListView: Cannot retain explicitly set "
                                        "delegate on non-DelegateModel"));
    object->setProperty("useObjectModel", QVariant::fromValue<bool>(true));
    QCOMPARE(object->property("count").toInt(), 2);

    // The old model must not mess with the view anymore.
    QTest::failOnWarning(qPrintable(url.toString() + ":17:5: QML ListView: Explicitly set delegate "
                                                     "is externally overridden"));
    QMetaObject::invokeMethod(object.data(), "plantDelegate");
    QCOMPARE(object->property("count").toInt(), 4);
}

template<typename Enum>
const char *enumKey(Enum value) {
    const QMetaObject *mo = qt_getEnumMetaObject(value);
    const QMetaEnum metaEnum = mo->enumerator(mo->indexOfEnumerator(qt_getEnumName(value)));
    return metaEnum.valueToKey(value);
}

void tst_QQuickListView2::delegateModelAccess_data()
{
    QTest::addColumn<QQmlDelegateModel::DelegateModelAccess>("access");
    QTest::addColumn<Model::Kind>("modelKind");
    QTest::addColumn<Delegate::Kind>("delegateKind");

    using Access = QQmlDelegateModel::DelegateModelAccess;
    for (auto access : { Access::Qt5ReadWrite, Access::ReadOnly, Access::ReadWrite }) {
        for (auto model : { Model::Singular, Model::List, Model::Array, Model::Object }) {
            for (auto delegate : { Delegate::Untyped, Delegate::Typed }) {
                QTest::addRow("%s-%s-%s", enumKey(access), enumKey(model), enumKey(delegate))
                    << access << model << delegate;
            }
        }
    }
}

void tst_QQuickListView2::delegateModelAccess()
{
    QFETCH(QQmlDelegateModel::DelegateModelAccess, access);
    QFETCH(Model::Kind, modelKind);
    QFETCH(Delegate::Kind, delegateKind);

    QQmlEngine engine;
    const QUrl url = testFileUrl("delegateModelAccess.qml");
    QQmlComponent c(&engine, url);
    QVERIFY2(c.isReady(), qPrintable(c.errorString()));
    QScopedPointer<QObject> object(c.create());

    QQuickListView *listView = qobject_cast<QQuickListView *>(object.data());
    QVERIFY(listView);

    QSignalSpy modelChangedSpy(listView, &QQuickItemView::modelChanged);

    if (delegateKind == Delegate::Untyped && modelKind == Model::Array)
        QSKIP("Properties of objects in arrays are not exposed as context properties");

    if (access == QQmlDelegateModel::ReadOnly) {
        const QRegularExpression message(
                url.toString() + ":[0-9]+: TypeError: Cannot assign to read-only property \"a\"");

        QTest::ignoreMessage(QtWarningMsg, message);
        if (delegateKind == Delegate::Untyped)
            QTest::ignoreMessage(QtWarningMsg, message);
    }
    object->setProperty("delegateModelAccess", access);
    object->setProperty("modelIndex", modelKind);
    object->setProperty("delegateIndex", delegateKind);

    listView->setCurrentIndex(0);
    QObject *delegate = listView->itemAtIndex(0);
    QVERIFY(delegate);

    const bool modelWritable = access != QQmlDelegateModel::ReadOnly;
    const bool immediateWritable = (delegateKind == Delegate::Untyped)
            ? access != QQmlDelegateModel::ReadOnly
            : access == QQmlDelegateModel::ReadWrite;

    // Only the array is actually updated itself. The other models are pointers
    const bool writeShouldSignal = modelKind == Model::Kind::Array;

    double expected = 11;

    // Initial setting of the model, signals one update
    int expectedModelUpdates = 1;
    QCOMPARE(modelChangedSpy.count(), expectedModelUpdates);

    QCOMPARE(delegate->property("immediateX").toDouble(), expected);
    QCOMPARE(delegate->property("modelX").toDouble(), expected);

    if (modelWritable) {
        expected = 3;
        if (writeShouldSignal)
            ++expectedModelUpdates;
    }

    QMetaObject::invokeMethod(delegate, "writeThroughModel");
    QCOMPARE(delegate->property("immediateX").toDouble(), expected);
    QCOMPARE(delegate->property("modelX").toDouble(), expected);
    QCOMPARE(modelChangedSpy.count(), expectedModelUpdates);

    if (immediateWritable) {
        expected = 1;
        if (writeShouldSignal)
            ++expectedModelUpdates;
    }

    QMetaObject::invokeMethod(delegate, "writeImmediate");

    // Writes to required properties always succeed, but might not be propagated to the model
    QCOMPARE(delegate->property("immediateX").toDouble(),
             delegateKind == Delegate::Untyped ? expected : 1);

    QCOMPARE(delegate->property("modelX").toDouble(), expected);
    QCOMPARE(modelChangedSpy.count(), expectedModelUpdates);
}

enum RemovalPolicy {
    RemoveAndDestroy,
    OnlyDestroy
};

void tst_QQuickListView2::removeAndDestroyObjectModelItem_data()
{
    QTest::addColumn<QString>("qmlFilePath");
    QTest::addColumn<RemovalPolicy>("removalPolicy");

    QTest::addRow("remove and destroy, no transitions")
        << "removeAndDestroyObjectModelItem.qml" << RemoveAndDestroy;
    QTest::addRow("destroy, no transitions")
        << "removeAndDestroyObjectModelItem.qml" << OnlyDestroy;
    QTest::addRow("remove and destroy, transitions")
        << "removeAndDestroyObjectModelItemWithTransitions.qml" << RemoveAndDestroy;
    QTest::addRow("destroy, transitions")
        << "removeAndDestroyObjectModelItemWithTransitions.qml" << OnlyDestroy;
}

// QTBUG-46798, QTBUG-133256
void tst_QQuickListView2::removeAndDestroyObjectModelItem()
{
    QFETCH(QString, qmlFilePath);
    QFETCH(RemovalPolicy, removalPolicy);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl(qmlFilePath)));

    QQuickListView *listView = qobject_cast<QQuickListView*>(window.rootObject());
    QVERIFY(listView);

    auto *objectModel = listView->model().value<QQmlObjectModel *>();
    QVERIFY(objectModel);
    QPointer<QObject> firstItem = objectModel->get(0);
    QVERIFY(firstItem);
    // Shouldn't crash.
    if (removalPolicy == RemoveAndDestroy)
        objectModel->remove(0);
    firstItem->deleteLater();
    QTRY_VERIFY(!firstItem);

    // Now try moving the view. It also shouldn't crash.
    if (removalPolicy == RemoveAndDestroy) {
        if (QQuickTest::qIsPolishScheduled(listView))
            QVERIFY(QQuickTest::qWaitForPolish(listView));
    }
    listView->positionViewAtEnd();
}

void tst_QQuickListView2::fastMouseWheel()
{
    QScopedPointer<QQuickView> window(createView());
    QTRY_VERIFY(window);
    window->setSource(testFileUrl("qtbug134502.qml"));
    window->resize(640, 480);
    window->show();
    QQuickViewTestUtils::moveMouseAway(window.data());
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));
    auto sendWheelEvent = [](QQuickView *window, const QPoint &angleDelta, quint64 timestamp) {
        QPoint pos(100, 100);
        QWheelEvent event(pos, window->mapToGlobal(pos), QPoint(), angleDelta, Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        event.setAccepted(false);
        event.setTimestamp(timestamp);
        QGuiApplication::sendEvent(window, &event);
    };

    QQuickListView *listview = findItem<QQuickListView>(window->rootObject(), "objects");
    QTRY_VERIFY(listview != nullptr);

    QGuiApplication::styleHints()->setWheelScrollLines(60);
    sendWheelEvent(window.data(), QPoint(0, -120), 100);
    QTRY_VERIFY(listview->isMoving() == false);
    sendWheelEvent(window.data(), QPoint(0, -120), 132);
    QTRY_VERIFY(listview->isMoving() == false);
    sendWheelEvent(window.data(), QPoint(0, -240), 194);
    QTRY_VERIFY(listview->isMoving() == false);
}

void tst_QQuickListView2::snapOneItemResize_data()
{
    QTest::addColumn<int>("orientation");
    QTest::addColumn<int>("layoutDirection");
    QTest::addColumn<int>("verticalLayoutDirection");
    QTest::addColumn<int>("initialIndex");
    QTest::addColumn<QSize>("initialSize");
    QTest::addColumn<QSize>("resizedSize");
    QTest::addColumn<bool>("restoreSize");

    // Vertical, top-to-bottom
    QTest::newRow("vertical-index-0")
            << int(QQuickListView::Vertical) << int(Qt::LeftToRight)
            << int(QQuickItemView::TopToBottom) << 0 << QSize(320, 200) << QSize(320, 400) << false;
    QTest::newRow("vertical") << int(QQuickListView::Vertical) << int(Qt::LeftToRight)
                              << int(QQuickItemView::TopToBottom) << 1 << QSize(320, 200)
                              << QSize(320, 400) << false;
    QTest::newRow("vertical-index-3-restore")
            << int(QQuickListView::Vertical) << int(Qt::LeftToRight)
            << int(QQuickItemView::TopToBottom) << 3 << QSize(320, 100) << QSize(320, 400) << true;

    // Vertical, bottom-to-top
    QTest::newRow("vertical-bottom-to-top")
            << int(QQuickListView::Vertical) << int(Qt::LeftToRight)
            << int(QQuickItemView::BottomToTop) << 1 << QSize(320, 200) << QSize(320, 400) << false;

    // Horizontal, left-to-right
    QTest::newRow("horizontal") << int(QQuickListView::Horizontal) << int(Qt::LeftToRight)
                                << int(QQuickItemView::TopToBottom) << 1 << QSize(200, 320)
                                << QSize(400, 320) << false;
    QTest::newRow("horizontal-index-5")
            << int(QQuickListView::Horizontal) << int(Qt::LeftToRight)
            << int(QQuickItemView::TopToBottom) << 5 << QSize(320, 320) << QSize(640, 320) << false;

    // Horizontal, right-to-left
    QTest::newRow("horizontal-rtl")
            << int(QQuickListView::Horizontal) << int(Qt::RightToLeft)
            << int(QQuickItemView::TopToBottom) << 1 << QSize(200, 320) << QSize(400, 320) << false;
    QTest::newRow("horizontal-rtl-restore")
            << int(QQuickListView::Horizontal) << int(Qt::RightToLeft)
            << int(QQuickItemView::TopToBottom) << 2 << QSize(200, 320) << QSize(400, 320) << true;
}

void tst_QQuickListView2::snapOneItemResize()
{
    QFETCH(int, orientation);
    QFETCH(int, layoutDirection);
    QFETCH(int, verticalLayoutDirection);
    QFETCH(int, initialIndex);
    QFETCH(QSize, initialSize);
    QFETCH(QSize, resizedSize);
    QFETCH(bool, restoreSize);

    QScopedPointer<QQuickView> window(createView());
    window->resize(initialSize);
    window->setResizeMode(QQuickView::SizeRootObjectToView);
    QQuickVisualTestUtils::moveMouseAway(window.data());

    window->setSource(testFileUrl("snapPositioningOnResize.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = qobject_cast<QQuickListView *>(window->rootObject());
    QTRY_VERIFY(listview != nullptr);
    QCOMPARE(listview->snapMode(), QQuickListView::SnapOneItem);

    listview->setOrientation(static_cast<QQuickListView::Orientation>(orientation));
    listview->setLayoutDirection(static_cast<Qt::LayoutDirection>(layoutDirection));
    listview->setVerticalLayoutDirection(
            static_cast<QQuickItemView::VerticalLayoutDirection>(verticalLayoutDirection));
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    const bool isHorizontal = orientation == QQuickListView::Horizontal;

    listview->positionViewAtIndex(initialIndex, QQuickListView::Beginning);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    const qreal contentBefore = isHorizontal ? listview->contentX() : listview->contentY();

    // --- Resize ---
    window->resize(resizedSize);
    if (isHorizontal)
        QTRY_COMPARE(qRound(listview->width()), resizedSize.width());
    else
        QTRY_COMPARE(qRound(listview->height()), resizedSize.height());
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    {
        const qreal contentAfter = isHorizontal ? listview->contentX() : listview->contentY();
        if (initialIndex > 0) {
            // The visible item must not jump back to origin
            QVERIFY2(qAbs(contentAfter) > 1,
                     qPrintable(QString("content position jumped to %1 after resize (was %2)")
                                        .arg(contentAfter)
                                        .arg(contentBefore)));
        } else {
            QVERIFY2(qAbs(contentAfter) < 1,
                     qPrintable(QString("index-0 content position drifted to %1 after resize")
                                        .arg(contentAfter)));
        }
    }

    // --- Restore ---
    if (restoreSize) {
        window->resize(initialSize);
        if (isHorizontal)
            QTRY_COMPARE(qRound(listview->width()), initialSize.width());
        else
            QTRY_COMPARE(qRound(listview->height()), initialSize.height());
        QVERIFY(QQuickTest::qWaitForPolish(listview));

        const qreal contentRestored = isHorizontal ? listview->contentX() : listview->contentY();
        if (initialIndex > 0) {
            QVERIFY2(qAbs(contentRestored) > 1,
                     qPrintable(QString("content position jumped to %1 after restore (was %2)")
                                        .arg(contentRestored)
                                        .arg(contentBefore)));
        }
    }
}

// Animations and polish wait for frames, which can be delayed for a while:
// wait for their end state rather than for the view to stop changing.
static bool viewSettled(QQuickListView *listview)
{
    if (listview->isMoving() || QQuickItemPrivate::get(listview)->polishScheduled
        || QQuickItemViewPrivate::get(listview)->timeline.isActive()) {
        return false;
    }
    QQuickItem *highlight = listview->highlightItem();
    QQuickItem *current = listview->currentItem();
    return !highlight || !current
            || (highlight->position() == current->position()
                && highlight->size() == current->size());
}

static QString snapOneItemCheck(QQuickListView *listview, int index)
{
    const bool horizontal = listview->orientation() == QQuickListView::Horizontal;
    QQuickItem *item = listview->itemAtIndex(index);
    if (!item)
        return QStringLiteral("no item at index %1").arg(index);

    const qreal viewSize = horizontal ? listview->width() : listview->height();
    const qreal itemSize = horizontal ? item->width() : item->height();
    if (!qFuzzyCompare(viewSize, itemSize))
        return QStringLiteral("delegate %1 size %2 != view size %3")
                .arg(index).arg(itemSize).arg(viewSize);

    const qreal itemPos = horizontal ? item->x() : item->y();
    const qreal contentPos = horizontal ? listview->contentX() : listview->contentY();
    if (qAbs(itemPos - contentPos) > 0.5) {
        return QStringLiteral("delegate %1 at %2, but content position is %3 (currentIndex %4)")
                .arg(index).arg(itemPos).arg(contentPos).arg(listview->currentIndex());
    }

    if (listview->highlightRangeMode() != QQuickListView::NoHighlightRange
            && listview->currentIndex() != index) {
        return QStringLiteral("currentIndex is %1, expected %2")
                .arg(listview->currentIndex()).arg(index);
    }
    return {};
}

void tst_QQuickListView2::snapOneItemResizeKeepsItem_data()
{
    QTest::addColumn<QQuickListView::Orientation>("orientation");
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QQuickItemView::VerticalLayoutDirection>("verticalLayoutDirection");
    QTest::addColumn<QQuickListView::HighlightRangeMode>("rangeMode");
    QTest::addColumn<int>("index");
    QTest::addColumn<QSize>("initialSize");
    QTest::addColumn<QSize>("resizedSize");

    const struct {
        const char *name;
        QQuickListView::Orientation orientation;
        Qt::LayoutDirection layoutDirection;
        QQuickItemView::VerticalLayoutDirection verticalLayoutDirection;
    } layouts[] = {
        { "ltr", QQuickListView::Horizontal, Qt::LeftToRight, QQuickItemView::TopToBottom },
        { "rtl", QQuickListView::Horizontal, Qt::RightToLeft, QQuickItemView::TopToBottom },
        { "ttb", QQuickListView::Vertical, Qt::LeftToRight, QQuickItemView::TopToBottom },
        { "btt", QQuickListView::Vertical, Qt::LeftToRight, QQuickItemView::BottomToTop },
    };
    const struct {
        const char *name;
        QQuickListView::HighlightRangeMode mode;
    } ranges[] = {
        { "noRange", QQuickListView::NoHighlightRange },
        { "applyRange", QQuickListView::ApplyRange },
        { "strictRange", QQuickListView::StrictlyEnforceRange },
    };

    for (const auto &layout : layouts) {
        const bool horizontal = layout.orientation == QQuickListView::Horizontal;
        for (const auto &range : ranges) {
            QTest::addRow("%s-%s-grow", layout.name, range.name)
                    << layout.orientation << layout.layoutDirection
                    << layout.verticalLayoutDirection << range.mode << 2
                    << (horizontal ? QSize(400, 300) : QSize(300, 300))
                    << (horizontal ? QSize(800, 300) : QSize(300, 600));
            QTest::addRow("%s-%s-shrink", layout.name, range.name)
                    << layout.orientation << layout.layoutDirection
                    << layout.verticalLayoutDirection << range.mode << 3
                    << (horizontal ? QSize(800, 300) : QSize(300, 600))
                    << (horizontal ? QSize(500, 300) : QSize(300, 350));
        }
    }
}

// QTBUG-146973
void tst_QQuickListView2::snapOneItemResizeKeepsItem()
{
    QFETCH(QQuickListView::Orientation, orientation);
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QQuickItemView::VerticalLayoutDirection, verticalLayoutDirection);
    QFETCH(QQuickListView::HighlightRangeMode, rangeMode);
    QFETCH(int, index);
    QFETCH(QSize, initialSize);
    QFETCH(QSize, resizedSize);

    QScopedPointer<QQuickView> window(createView());
    window->setResizeMode(QQuickView::SizeRootObjectToView);
    window->resize(initialSize);
    QQuickVisualTestUtils::moveMouseAway(window.data());
    window->setSource(testFileUrl("snapOneItemResizeReversed.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = qobject_cast<QQuickListView *>(window->rootObject());
    QVERIFY(listview);
    listview->setOrientation(orientation);
    listview->setLayoutDirection(layoutDirection);
    listview->setVerticalLayoutDirection(verticalLayoutDirection);
    listview->setHighlightRangeMode(rangeMode);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    const bool horizontal = orientation == QQuickListView::Horizontal;
    auto resizeTo = [&](const QSize &size) {
        window->resize(size);
        QTRY_COMPARE(listview->size().toSize(), size);
        QVERIFY(QTest::qWaitForWindowExposed(window.data()));
        QVERIFY(QQuickTest::qWaitForPolish(listview));
        QTRY_VERIFY_WITH_TIMEOUT(viewSettled(listview), 5000);
    };
    auto viewSize = [&]() { return horizontal ? listview->width() : listview->height(); };

    listview->setCurrentIndex(index - 1);
    QTRY_VERIFY_WITH_TIMEOUT(viewSettled(listview), 5000);
    listview->incrementCurrentIndex();
    if (rangeMode == QQuickListView::NoHighlightRange)
        listview->positionViewAtIndex(index, QQuickListView::Beginning);
    QTRY_VERIFY_WITH_TIMEOUT(viewSettled(listview), 5000);
    QCOMPARE(snapOneItemCheck(listview, index), QString());
    QCOMPARE(viewSize(), horizontal ? initialSize.width() : initialSize.height());

    resizeTo(resizedSize);
    if (QTest::currentTestFailed())
        return;
    QCOMPARE(snapOneItemCheck(listview, index), QString());

    resizeTo(initialSize);
    if (QTest::currentTestFailed())
        return;
    QCOMPARE(snapOneItemCheck(listview, index), QString());

    listview->incrementCurrentIndex();
    if (rangeMode == QQuickListView::NoHighlightRange)
        listview->positionViewAtIndex(index + 1, QQuickListView::Beginning);
    QTRY_VERIFY_WITH_TIMEOUT(viewSettled(listview), 5000);
    QCOMPARE(snapOneItemCheck(listview, index + 1), QString());
    resizeTo(resizedSize);
    if (QTest::currentTestFailed())
        return;
    QCOMPARE(snapOneItemCheck(listview, index + 1), QString());
    resizeTo(initialSize);
    if (QTest::currentTestFailed())
        return;
    QCOMPARE(snapOneItemCheck(listview, index + 1), QString());

    {
        QQuickItem *item = listview->itemAtIndex(index + 1);
        QVERIFY(item);
        const qreal size = viewSize();
        const qreal expected = (index + 1) * size;
        const bool reversed = horizontal ? layoutDirection == Qt::RightToLeft
                                         : verticalLayoutDirection == QQuickItemView::BottomToTop;
        const qreal actual = horizontal ? item->x() : item->y();
        QCOMPARE(actual, reversed ? -expected - size : expected);
    }

    listview->setCurrentIndex(0);
    if (rangeMode == QQuickListView::NoHighlightRange)
        listview->positionViewAtBeginning();
    QTRY_VERIFY_WITH_TIMEOUT(viewSettled(listview), 5000);
    QCOMPARE(snapOneItemCheck(listview, 0), QString());
    const bool reversed = horizontal ? layoutDirection == Qt::RightToLeft
                                     : verticalLayoutDirection == QQuickItemView::BottomToTop;
    if (horizontal)
        QTRY_VERIFY(reversed ? listview->isAtXEnd() : listview->isAtXBeginning());
    else
        QTRY_VERIFY(reversed ? listview->isAtYEnd() : listview->isAtYBeginning());
}

enum class ResizeFeature {
    None, Spacing, InlineHeader, OverlayHeader, PullBackHeader, Footer, AnimatedHighlight,
    RangeOffset, ViewRelativeSizes, FixedSizes
};

void tst_QQuickListView2::snapResizeKeepsPosition_data()
{
    QTest::addColumn<QQuickListView::SnapMode>("snapMode");
    QTest::addColumn<QQuickListView::HighlightRangeMode>("rangeMode");
    QTest::addColumn<QQuickListView::Orientation>("orientation");
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QQuickItemView::VerticalLayoutDirection>("verticalLayoutDirection");
    QTest::addColumn<ResizeFeature>("feature");
    QTest::addColumn<int>("index");

    const struct {
        const char *name;
        QQuickListView::Orientation orientation;
        Qt::LayoutDirection layoutDirection;
        QQuickItemView::VerticalLayoutDirection verticalLayoutDirection;
    } layouts[] = {
        { "ltr", QQuickListView::Horizontal, Qt::LeftToRight, QQuickItemView::TopToBottom },
        { "rtl", QQuickListView::Horizontal, Qt::RightToLeft, QQuickItemView::TopToBottom },
        { "ttb", QQuickListView::Vertical, Qt::LeftToRight, QQuickItemView::TopToBottom },
        { "btt", QQuickListView::Vertical, Qt::LeftToRight, QQuickItemView::BottomToTop },
    };
    const struct {
        const char *name;
        QQuickListView::SnapMode snapMode;
        QQuickListView::HighlightRangeMode rangeMode;
    } modes[] = {
        { "snapOne", QQuickListView::SnapOneItem, QQuickListView::NoHighlightRange },
        { "snapOne-strict", QQuickListView::SnapOneItem, QQuickListView::StrictlyEnforceRange },
        { "snapToItem", QQuickListView::SnapToItem, QQuickListView::NoHighlightRange },
        { "snapToItem-apply", QQuickListView::SnapToItem, QQuickListView::ApplyRange },
        { "noSnap-strict", QQuickListView::NoSnap, QQuickListView::StrictlyEnforceRange },
    };
    const struct {
        const char *name;
        ResizeFeature feature;
        QList<int> indexes;
    } features[] = {
        { "plain", ResizeFeature::None, { 0, 5 } },
        { "spacing", ResizeFeature::Spacing, { 5 } },
        { "inlineHeader", ResizeFeature::InlineHeader, { 0 } },
        { "overlayHeader", ResizeFeature::OverlayHeader, { 5 } },
        { "pullBackHeader", ResizeFeature::PullBackHeader, { 5 } },
        { "footer", ResizeFeature::Footer, { 29 } },
        { "animatedHighlight", ResizeFeature::AnimatedHighlight, { 5 } },
        { "rangeOffset", ResizeFeature::RangeOffset, { 5 } },
        { "viewRelativeSizes", ResizeFeature::ViewRelativeSizes, { 13 } },
        { "fixedSizes", ResizeFeature::FixedSizes, { 5 } },
    };

    for (const auto &layout : layouts) {
        for (const auto &mode : modes) {
            for (const auto &feature : features) {
                for (int index : feature.indexes) {
                    QTest::addRow("%s-%s-%s-%d", layout.name, mode.name, feature.name, index)
                            << mode.snapMode << mode.rangeMode << layout.orientation
                            << layout.layoutDirection << layout.verticalLayoutDirection
                            << feature.feature << index;
                }
            }
        }
    }
}

// QTBUG-146973
void tst_QQuickListView2::snapResizeKeepsPosition()
{
    QFETCH(QQuickListView::SnapMode, snapMode);
    QFETCH(QQuickListView::HighlightRangeMode, rangeMode);
    QFETCH(QQuickListView::Orientation, orientation);
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QQuickItemView::VerticalLayoutDirection, verticalLayoutDirection);
    QFETCH(ResizeFeature, feature);
    QFETCH(int, index);

    const bool horizontal = orientation == QQuickListView::Horizontal;
    const bool reversed = horizontal ? layoutDirection == Qt::RightToLeft
                                     : verticalLayoutDirection == QQuickItemView::BottomToTop;
    const QSize small = horizontal ? QSize(400, 300) : QSize(300, 400);
    const QSize big = horizontal ? QSize(640, 300) : QSize(300, 640);

    QScopedPointer<QQuickView> window(createView());
    window->setResizeMode(QQuickView::SizeRootObjectToView);
    window->resize(small);
    QQuickVisualTestUtils::moveMouseAway(window.data());
    window->setSource(testFileUrl("snapResizeKeepsPosition.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = qobject_cast<QQuickListView *>(window->rootObject());
    QVERIFY(listview);
    listview->setOrientation(orientation);
    listview->setLayoutDirection(layoutDirection);
    listview->setVerticalLayoutDirection(verticalLayoutDirection);
    listview->setSnapMode(snapMode);
    listview->setHighlightRangeMode(rangeMode);
    switch (feature) {
    case ResizeFeature::Spacing:
        listview->setSpacing(10);
        break;
    case ResizeFeature::InlineHeader:
        listview->setProperty("headerMode", int(QQuickListView::InlineHeader));
        break;
    case ResizeFeature::OverlayHeader:
        listview->setProperty("headerMode", int(QQuickListView::OverlayHeader));
        break;
    case ResizeFeature::PullBackHeader:
        listview->setProperty("headerMode", int(QQuickListView::PullBackHeader));
        break;
    case ResizeFeature::Footer:
        listview->setProperty("hasFooter", true);
        break;
    case ResizeFeature::AnimatedHighlight:
        listview->setHighlightMoveDuration(200);
        break;
    case ResizeFeature::RangeOffset:
        listview->setProperty("inset", 100);
        listview->setProperty("rangeBegin", 50);
        break;
    case ResizeFeature::ViewRelativeSizes:
        listview->setProperty("sizeMode", 1);
        break;
    case ResizeFeature::FixedSizes:
        listview->setProperty("sizeMode", 2);
        break;
    case ResizeFeature::None:
        break;
    }
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    auto settle = [&]() {
        // The window may get unexposed after a resize.
        QVERIFY(QTest::qWaitForWindowExposed(window.data()));
        QTRY_VERIFY_WITH_TIMEOUT(viewSettled(listview), 5000);
    };
    auto offset = [&](int anchorIndex) -> std::optional<qreal> {
        QQuickItem *item = listview->itemAtIndex(anchorIndex);
        if (!item)
            return std::nullopt;
        const qreal content = horizontal ? listview->contentX() : listview->contentY();
        const qreal viewSize = horizontal ? listview->width() : listview->height();
        const qreal itemPos = horizontal ? item->x() : item->y();
        const qreal itemSize = horizontal ? item->width() : item->height();
        return reversed ? (-content - viewSize) - (-itemPos - itemSize) : content - itemPos;
    };

    listview->setCurrentIndex(index);
    if (rangeMode == QQuickListView::NoHighlightRange)
        listview->positionViewAtIndex(index, QQuickListView::Beginning);
    settle();
    if (QTest::currentTestFailed())
        return;
    // Navigation may leave the view where a fixup would not.
    if (rangeMode != QQuickListView::StrictlyEnforceRange) {
        if (horizontal)
            listview->setContentX(listview->contentX());
        else
            listview->setContentY(listview->contentY());
        listview->returnToBounds();
        settle();
        if (QTest::currentTestFailed())
            return;
    }
    QCOMPARE(listview->currentIndex(), index);
    // StrictlyEnforceRange keeps the current item in place, otherwise the item
    // at the snap point stays there: below a header covering the content, and
    // at preferredHighlightBegin.
    int anchorIndex = index;
    if (rangeMode != QQuickListView::StrictlyEnforceRange) {
        qreal snapOffset = listview->preferredHighlightBegin();
        QQuickItem *header = listview->headerItem();
        if (header && listview->headerPositioning() != QQuickListView::InlineHeader) {
            const qreal content = horizontal ? listview->contentX() : listview->contentY();
            const qreal viewSize = horizontal ? listview->width() : listview->height();
            const qreal viewStart = reversed ? -content - viewSize : content;
            const qreal headerPos = horizontal ? header->x() : header->y();
            const qreal headerSize = horizontal ? header->width() : header->height();
            const qreal headerEnd = reversed ? -headerPos : headerPos + headerSize;
            snapOffset += qMax(qreal(0), headerEnd - viewStart);
        }
        for (int i = 0; i < listview->count(); ++i) {
            const auto itemOffset = offset(i);
            if (itemOffset && *itemOffset >= -snapOffset - 0.5)
                anchorIndex = i;
        }
    }
    const auto expected = offset(anchorIndex);
    QVERIFY2(expected,
             qPrintable(QStringLiteral("item %1 not created; content %2, %3, current %4")
                                .arg(anchorIndex).arg(listview->contentX())
                                .arg(listview->contentY()).arg(listview->currentIndex())));

    for (const QSize &size : { big, small }) {
        window->resize(size);
        QTRY_COMPARE(listview->size().toSize(), size);
        QVERIFY(QTest::qWaitForWindowExposed(window.data()));
        QVERIFY(QQuickTest::qWaitForPolish(listview));
        // The highlight must not animate to the moved current item, the view would follow it.
        QQuickItem *highlight = listview->highlightItem();
        QQuickItem *current = listview->currentItem();
        QVERIFY(highlight && current);
        QCOMPARE(horizontal ? highlight->x() : highlight->y(),
                 horizontal ? current->x() : current->y());
        settle();
        if (QTest::currentTestFailed())
            return;
        const auto actual = offset(anchorIndex);
        QVERIFY2(actual, qPrintable(QStringLiteral("item %1 not created after resize to %2x%3")
                                            .arg(anchorIndex).arg(size.width())
                                            .arg(size.height())));
        // Positions may be rounded to whole pixels.
        QVERIFY2(qAbs(*actual - *expected) <= 1,
                 qPrintable(QStringLiteral("offset %1, expected %2 after resize to %3x%4")
                                    .arg(*actual).arg(*expected)
                                    .arg(size.width()).arg(size.height())));
        QCOMPARE(listview->currentIndex(), index);
    }

    // Items must stay contiguous, and going back must not reveal a gap or an overlap.
    const qreal spacing = listview->spacing();
    auto start = [&](QQuickItem *item) {
        const qreal pos = horizontal ? item->x() : item->y();
        return reversed ? -pos - (horizontal ? item->width() : item->height()) : pos;
    };
    auto checkContiguous = [&]() {
        QQuickItem *prev = nullptr;
        for (int i = 0; i < listview->count(); ++i) {
            QQuickItem *item = listview->itemAtIndex(i);
            if (item && prev) {
                const qreal prevEnd = start(prev) + (horizontal ? prev->width() : prev->height());
                QVERIFY2(qAbs(start(item) - prevEnd - spacing) < 0.5,
                         qPrintable(QStringLiteral("item %1 at %2, previous ends at %3")
                                            .arg(i).arg(start(item)).arg(prevEnd)));
            }
            prev = item;
        }
    };
    checkContiguous();
    if (QTest::currentTestFailed())
        return;
    // With StrictlyEnforceRange, the first item may stay anywhere in the range.
    if ((feature == ResizeFeature::ViewRelativeSizes || feature == ResizeFeature::FixedSizes)
        && rangeMode != QQuickListView::StrictlyEnforceRange) {
        listview->setCurrentIndex(0);
        listview->positionViewAtBeginning();
        settle();
        if (QTest::currentTestFailed())
            return;
        checkContiguous();
        if (QTest::currentTestFailed())
            return;
        QQuickItem *first = listview->itemAtIndex(0);
        QVERIFY(first);
        const qreal content = horizontal ? listview->contentX() : listview->contentY();
        const qreal viewSize = horizontal ? listview->width() : listview->height();
        QCOMPARE(start(first), reversed ? -content - viewSize : content);
        if (horizontal)
            QVERIFY(reversed ? listview->isAtXEnd() : listview->isAtXBeginning());
        else
            QVERIFY(reversed ? listview->isAtYEnd() : listview->isAtYBeginning());
    }
}

void tst_QQuickListView2::snapResizeDuringHighlightMove_data()
{
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QQuickListView::HighlightRangeMode>("rangeMode");
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<int>("newWidth");

    for (auto range : { QQuickListView::StrictlyEnforceRange, QQuickListView::ApplyRange }) {
        const char *rangeName = range == QQuickListView::ApplyRange ? "apply" : "strict";
        for (auto dir : { Qt::LeftToRight, Qt::RightToLeft }) {
            const char *name = dir == Qt::LeftToRight ? "ltr" : "rtl";
            for (qreal progress : { 0.5, 0.7 }) {
                for (int width : { 300, 500 }) {
                    QTest::addRow("%s-%s-%d%%-%s", rangeName, name, int(progress * 100),
                                  width < 400 ? "shrink" : "grow")
                            << dir << range << progress << width;
                }
            }
        }
    }
}

// QTBUG-146973: a resize while the highlight still moves to the new current
// item must not stop the view halfway.
void tst_QQuickListView2::snapResizeDuringHighlightMove()
{
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QQuickListView::HighlightRangeMode, rangeMode);
    QFETCH(qreal, progress);
    QFETCH(int, newWidth);

    QScopedPointer<QQuickView> window(createView());
    window->setResizeMode(QQuickView::SizeRootObjectToView);
    window->resize(400, 300);
    QQuickVisualTestUtils::moveMouseAway(window.data());
    window->setSource(testFileUrl("snapResizeDuringHighlightMove.qml"));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.data()));

    QQuickListView *listview = qobject_cast<QQuickListView *>(window->rootObject());
    QVERIFY(listview);
    listview->setLayoutDirection(layoutDirection);
    listview->setHighlightRangeMode(rangeMode);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    QQuickItem *highlight = listview->highlightItem();
    QVERIFY(highlight);

    const int index = 5;
    const bool rtl = layoutDirection == Qt::RightToLeft;
    const qreal start = highlight->x();
    const qreal target = rtl ? -(index + 1) * 400 : index * 400;
    listview->setCurrentIndex(index);
    QTRY_VERIFY(qAbs(highlight->x() - start) >= qAbs(target - start) * progress);
    QVERIFY(qAbs(highlight->x() - target) > 1);

    // Resize the view itself: a window resize may take longer than the rest of the move.
    listview->setWidth(newWidth);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    // The resize must not stop the highlight on its way.
    QVERIFY(qAbs(highlight->x() - listview->currentItem()->x()) > 1);

    QQuickItem *item = nullptr;
    QTRY_VERIFY((item = listview->itemAtIndex(index)));
    QTRY_COMPARE(listview->contentX(), item->x());
    QCOMPARE(listview->currentIndex(), index);
    QTRY_COMPARE(highlight->x(), item->x());
}

void tst_QQuickListView2::snapResizeThenChangeCurrentIndex_data()
{
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QQuickListView::HighlightRangeMode>("rangeMode");
    QTest::addColumn<int>("duration");
    QTest::addColumn<bool>("fromWidthChanged");

    for (bool fromWidthChanged : { false, true }) {
        const char *when = fromWidthChanged ? "-inHandler" : "";
        for (int duration : { 600, 0 }) {
            const char *speed = duration ? "animated" : "instant";
            QTest::addRow("strict-ltr-%s%s", speed, when)
                    << Qt::LeftToRight << QQuickListView::StrictlyEnforceRange << duration
                    << fromWidthChanged;
            QTest::addRow("strict-rtl-%s%s", speed, when)
                    << Qt::RightToLeft << QQuickListView::StrictlyEnforceRange << duration
                    << fromWidthChanged;
            QTest::addRow("apply-ltr-%s%s", speed, when)
                    << Qt::LeftToRight << QQuickListView::ApplyRange << duration
                    << fromWidthChanged;
            QTest::addRow("apply-rtl-%s%s", speed, when)
                    << Qt::RightToLeft << QQuickListView::ApplyRange << duration
                    << fromWidthChanged;
        }
    }
}

// The current index changes after a resize, before the next layout().
void tst_QQuickListView2::snapResizeThenChangeCurrentIndex()
{
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QQuickListView::HighlightRangeMode, rangeMode);
    QFETCH(int, duration);
    QFETCH(bool, fromWidthChanged);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("snapResizeThenChangeCurrentIndex.qml")));
    auto *listview = window.rootObject()->findChild<QQuickListView *>("list");
    QVERIFY(listview);
    listview->setLayoutDirection(layoutDirection);
    listview->setHighlightRangeMode(rangeMode);
    listview->setHighlightMoveDuration(duration);
    listview->setCurrentIndex(3);
    QQuickItem *highlight = listview->highlightItem();
    QVERIFY(highlight);
    QTRY_VERIFY(listview->currentItem() && highlight->x() == listview->currentItem()->x());
    QTRY_COMPARE(listview->contentX(), listview->currentItem()->x());
    // The view must still follow the highlight after it was positioned directly.
    listview->setContentX(listview->contentX());

    // Change the current item before the view gets laid out for the new size,
    // either right after the resize or from a handler during it.
    QMetaObject::Connection connection;
    if (fromWidthChanged) {
        connection = QObject::connect(listview, &QQuickItem::widthChanged, listview,
                                      [listview] { listview->setCurrentIndex(7); });
    }
    listview->setWidth(300);
    QObject::disconnect(connection);
    if (!fromWidthChanged)
        listview->setCurrentIndex(7);
    QVERIFY(QQuickTest::qWaitForPolish(listview));
    // The highlight moves on from where the resize left it.
    if (duration > 0)
        QVERIFY(highlight->x() != listview->currentItem()->x());

    QTRY_VERIFY(highlight->x() == listview->currentItem()->x());
    QQuickItem *item = listview->itemAtIndex(7);
    QVERIFY(item);
    QCOMPARE(item->width(), 300.);
    QTRY_COMPARE(listview->contentX(), item->x());
    QCOMPARE(listview->currentIndex(), 7);
}

void tst_QQuickListView2::snapResizeWithModelChange_data()
{
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QString>("change");
    QTest::addColumn<bool>("changeFirst");
    QTest::addColumn<QString>("expected");

    const struct
    {
        const char *name;
        const char *expected;
    } changes[] = {
        { "insertBefore", "item13" },
        { "removeBefore", "item13" },
        // The next item takes the place of the shown one.
        { "removeShown", "item14" },
        { "moveShown", "item14" },
    };
    for (auto dir : { Qt::LeftToRight, Qt::RightToLeft }) {
        for (const auto &change : changes) {
            for (bool changeFirst : { false, true }) {
                QTest::addRow("%s-%s-%s", dir == Qt::LeftToRight ? "ltr" : "rtl", change.name,
                              changeFirst ? "changeFirst" : "resizeFirst")
                        << dir << QString::fromLatin1(change.name) << changeFirst
                        << QString::fromLatin1(change.expected);
            }
        }
    }
}

// The model changes after a resize, or before it, but before the next layout().
void tst_QQuickListView2::snapResizeWithModelChange()
{
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QString, change);
    QFETCH(bool, changeFirst);
    QFETCH(QString, expected);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("snapResizeWithModelChange.qml")));
    auto *listview = qobject_cast<QQuickListView *>(window.rootObject());
    QVERIFY(listview);
    listview->setLayoutDirection(layoutDirection);
    listview->positionViewAtIndex(13, QQuickListView::Beginning);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    auto changeModel = [&] {
        QVERIFY(QMetaObject::invokeMethod(listview, "changeModel", Q_ARG(QString, change)));
    };
    if (changeFirst)
        changeModel();
    listview->setWidth(300);
    if (!changeFirst)
        changeModel();
    if (QTest::currentTestFailed())
        return;
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    QQuickItem *shown = listview->itemAt(listview->contentX() + 1, 1);
    QVERIFY(shown);
    QCOMPARE(shown->objectName(), expected);
    QTRY_COMPARE(listview->contentX(), shown->x());
}

void tst_QQuickListView2::snapResizeThenPositionView_data()
{
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");
    QTest::addColumn<QString>("action");
    QTest::addColumn<bool>("fromWidthChanged");
    QTest::addColumn<QString>("expected");

    const struct
    {
        const char *name;
        const char *expected;
    } actions[] = {
        { "positionViewAtIndex", "item7" },
        { "positionViewAtEnd", "item29" },
        { "setContentX", "item7" },
        // The later request wins.
        { "positionViewAtIndexThenSetContentX", "item7" },
    };
    for (auto dir : { Qt::LeftToRight, Qt::RightToLeft }) {
        for (const auto &action : actions) {
            for (bool fromWidthChanged : { false, true }) {
                QTest::addRow("%s-%s%s", dir == Qt::LeftToRight ? "ltr" : "rtl", action.name,
                              fromWidthChanged ? "-inHandler" : "")
                        << dir << QString::fromLatin1(action.name) << fromWidthChanged
                        << QString::fromLatin1(action.expected);
            }
        }
    }
}

// Positioning the view explicitly after a resize, but before the next layout(),
// wins over the position kept for the resize.
void tst_QQuickListView2::snapResizeThenPositionView()
{
    QFETCH(Qt::LayoutDirection, layoutDirection);
    QFETCH(QString, action);
    QFETCH(bool, fromWidthChanged);
    QFETCH(QString, expected);

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("snapResizeWithModelChange.qml")));
    auto *listview = qobject_cast<QQuickListView *>(window.rootObject());
    QVERIFY(listview);
    listview->setLayoutDirection(layoutDirection);
    listview->positionViewAtIndex(5, QQuickListView::Beginning);
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    const qreal newWidth = 300;
    auto position = [&] {
        if (action == "positionViewAtIndex") {
            listview->positionViewAtIndex(7, QQuickListView::Beginning);
        } else if (action == "positionViewAtEnd") {
            listview->positionViewAtEnd();
        } else {
            if (action == "positionViewAtIndexThenSetContentX")
                listview->positionViewAtIndex(3, QQuickListView::Beginning);
            const qreal x = 7 * newWidth;
            listview->setContentX(layoutDirection == Qt::RightToLeft ? -x - newWidth : x);
        }
    };
    QMetaObject::Connection connection;
    if (fromWidthChanged)
        connection = QObject::connect(listview, &QQuickItem::widthChanged, listview, position);
    listview->setWidth(newWidth);
    QObject::disconnect(connection);
    if (!fromWidthChanged)
        position();
    QVERIFY(QQuickTest::qWaitForPolish(listview));

    QQuickItem *shown = listview->itemAt(listview->contentX() + 1, 1);
    QVERIFY(shown);
    QCOMPARE(shown->objectName(), expected);
    QTRY_COMPARE(listview->contentX(), shown->x());
}

void tst_QQuickListView2::resetModelDuringDelegateCreation()
{
    // Resetting the model from a delegate's Component.onCompleted re-enters
    // MutableModelIterator while it is iterating the insertion range. The
    // iterator used to subtract the whole removed count from its index, even
    // when the removed range covered that index, so it walked to a negative
    // model index and asked the model for an item that cannot exist.
    QTest::failOnWarning(QRegularExpression("index out range"));

    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("resetModelDuringDelegateCreation.qml")));

    QQuickListView *listView = window.rootObject()->findChild<QQuickListView *>("view");
    QVERIFY(listView);

    QTRY_COMPARE(listView->count(), 15);
    QVERIFY(window.rootObject()->property("didReset").toBool());

    // Every delegate that survived the reset must carry a valid model index.
    const auto delegates = listView->contentItem()->childItems();
    for (const QQuickItem *delegate : delegates) {
        const QVariant value = delegate->property("value");
        if (!value.isValid())
            continue;
        const int index = value.toInt();
        QVERIFY(index >= 0);
        QVERIFY(index < 15);
    }
}

void tst_QQuickListView2::onAddReleasedItem()
{
    // positionViewAtEnd() releases the delegates created so far while the
    // insertion is still being applied. Released delegates must not get
    // ListView.onAdd, and no delegate may get it twice.
    QQuickView window;
    QVERIFY(QQuickTest::showView(window, testFileUrl("onAddReleasedItem.qml")));
    QQuickListView *listView = qobject_cast<QQuickListView *>(window.rootObject());
    QVERIFY(listView);

    QVERIFY(QMetaObject::invokeMethod(listView, "populate"));
    listView->forceLayout();
    QCOMPARE(listView->count(), 50);

    QList<int> added;
    const QVariantList addedDelegates = listView->property("addedDelegates").toList();
    for (const QVariant &value : addedDelegates)
        added << value.toInt();
    QCOMPARE(QSet<int>(added.cbegin(), added.cend()).size(), added.size());
}

QTEST_MAIN(tst_QQuickListView2)

#include "tst_qquicklistview2.moc"
