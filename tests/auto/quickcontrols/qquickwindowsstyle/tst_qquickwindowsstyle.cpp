// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <private/qmlutils_p.h>

#include <QtTest/qtest.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qpalette.h>
#include <QtGui/qstylehints.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/qqmlcomponent.h>
#include <QtQuick/qquickwindow.h>

#include <memory>

using namespace Qt::StringLiterals;

class tst_qquickwindowsstyle : public QQmlDataTest
{
    Q_OBJECT
public:
    tst_qquickwindowsstyle() : QQmlDataTest(QT_QMLTEST_DATADIR) {}

private slots:
    void cleanup();
    void lightPaletteInDarkMode();
    void explicitPaletteRolesKept();
};

static bool isLight(const QColor &color)
{
    return color.lightness() > 128;
}

// The light palette override needs the Windows platform plugin
static bool forceDarkColorScheme()
{
    if (QGuiApplication::platformName() != "windows"_L1)
        return false;

    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

void tst_qquickwindowsstyle::cleanup()
{
    QGuiApplication::styleHints()->unsetColorScheme();
    QGuiApplication::setPalette(QPalette());
}

void tst_qquickwindowsstyle::lightPaletteInDarkMode()
{
    if (!forceDarkColorScheme())
        QSKIP("Cannot force the dark color scheme");

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("applicationWindowWithButton.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.get()));

    QTRY_VERIFY(isLight(QGuiApplication::palette().color(QPalette::Window)));
    QTRY_VERIFY(isLight(window->color()));
    QTRY_VERIFY(!isLight(window->property("buttonTextColor").value<QColor>()));
}

void tst_qquickwindowsstyle::explicitPaletteRolesKept()
{
    if (!forceDarkColorScheme())
        QSKIP("Cannot force the dark color scheme");

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("applicationWindowWithButton.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.get()));

    QPalette palette;
    palette.setColor(QPalette::Highlight, Qt::red);
    QGuiApplication::setPalette(palette);

    QTRY_VERIFY(isLight(QGuiApplication::palette().color(QPalette::Window)));
    QCOMPARE(QGuiApplication::palette().color(QPalette::Highlight), QColor(Qt::red));
    QTRY_VERIFY(isLight(window->color()));
}

QTEST_MAIN(tst_qquickwindowsstyle)

#include "tst_qquickwindowsstyle.moc"
