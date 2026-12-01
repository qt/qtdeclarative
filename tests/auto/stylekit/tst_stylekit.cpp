// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtTest/QTest>
#include <QtTest/QSignalSpy>
#include <QtCore/qcoreapplication.h>
#include <QtCore/qscopeguard.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qstylehints.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlparserstatus.h>
#include <QtQuick/private/qquickrectangle_p.h>
#include <QtQuick/private/qquicktransition_p.h>
#include <QtQuick/private/qquickimage_p.h>

#include <QtLabsStyleKit/private/qqstylekit_p.h>
#include <QtLabsStyleKit/private/qqstylekitstyle_p.h>
#include <QtLabsStyleKit/private/qqstylekitreader_p.h>
#include <QtLabsStyleKit/private/qqstylekitcontrol_p.h>

using namespace Qt::StringLiterals;

#define LOAD_STYLE(fileName) \
    QQmlEngine engine; \
    QQmlComponent component(&engine, QUrl::fromLocalFile( \
            QStringLiteral(QT_QMLTEST_DATADIR) \
            + QLatin1Char('/') + QStringLiteral(#fileName))); \
    QVERIFY2(component.isReady(), qPrintable(component.errorString())); \
    QScopedPointer<QQStyleKitStyle> style(qobject_cast<QQStyleKitStyle *>(component.create())); \
    QVERIFY(style);

static QString objectNameOf(const QObject *obj)
{
    return obj ? obj->objectName() : QString();
}

static QString objectNameOfCreated(QQmlComponent *component)
{
    if (!component)
        return QString();
    QScopedPointer<QObject> obj(component->create());
    return objectNameOf(obj.data());
}

/* Requests the opposite of the current color scheme, so that we know that it will
 * actually change. Returns false if the color scheme didn't change, since not all
 * platforms support it (e.g. offscreen). On some platforms (e.g. macOS) the change
 * is delivered asynchronously, so we wait for it. The caller is responsible for
 * calling QStyleHints::unsetColorScheme() afterwards, to not affect other tests. */
[[nodiscard]] static bool toggleColorScheme()
{
    QStyleHints *styleHints = QGuiApplication::styleHints();
    QSignalSpy colorSchemeChangedSpy(styleHints, &QStyleHints::colorSchemeChanged);
    if (!colorSchemeChangedSpy.isValid())
        return false;

    const Qt::ColorScheme newColorScheme =
        styleHints->colorScheme() == Qt::ColorScheme::Dark
        ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark;

    styleHints->setColorScheme(newColorScheme);

    if (!colorSchemeChangedSpy.wait(1000) && colorSchemeChangedSpy.isEmpty())
        return false;

    return styleHints->colorScheme() == newColorScheme;
}

class tst_StyleKit : public QObject
{
    Q_OBJECT

private slots:
    void setNullptrStyle();
    void changeFallbackStyleAtRunTime();
    void setCustomFallbackStyle_data();
    void setCustomFallbackStyle();
    void nullFallbackStyle();
    void readFallbackStyleDuringCreation();
    void changeFallbackStyleInFallbackHierarchy();
    void changeFallbackStyleInFallbackHierarchyUpdatesFont();
    void fallbackStyleLoop();
    void changeFallbackStyleWithNoReaders();
    void changeThemeInFallbackStyle();
    void addOrRemoveStyleReaderWhileChangingTheme_data();
    void addOrRemoveStyleReaderWhileChangingTheme();
    void changeThemeWhileChangingTheme();
    void addOrRemoveStyleWhileIteratingStyles();
    void emitStyleResetWhenStyleIsReapplied();
    void colorSchemeChanged_data();
    void colorSchemeChanged();
    void emitControlPropertyChangedInAllRelevantStyleReaders();
    void emitDelegatePropertyChangedInAllRelevantStyleReaders();
    void emitControlPropertyChangedInFallbackStyle();
    void emitDelegatePropertyChangedInFallbackStyle();
    void emitPropertyChangedInSharedFallbackStyle();
    void dontEmitPropertyChangedInUnrelatedStyleReaders();
    void onlyLoadTheCurrentStyle();
    void loadExplicitStyleEvenIfNotCurrent();
    void dontLoadAStyleThatIsNeitherCurrentNorExplicit();
    void propagationStyleAndFallback();
    void propagationThemeAndStyle();
    void propagationThemeStyleFallbackStyle_data();
    void propagationThemeStyleFallbackStyle();
    void controlProperties_data();
    void controlProperties();
    void textFontPropagation();
    void textFontChanged();
    void textFontWithControlFont();
    void textFontStateChange();
};

void tst_StyleKit::setNullptrStyle()
{
    // Setting a nullptr style must not crash, neither when no style is set
    // nor when a style is set and then cleared.
    QQStyleKitAttached *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    QSignalSpy styleChangedSpy(attached, &QQStyleKitAttached::styleChanged);

    QCOMPARE(attached->style(), nullptr);
    attached->setStyle(nullptr);
    QCOMPARE(attached->style(), nullptr);
    QCOMPARE(styleChangedSpy.count(), 0);

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    QCOMPARE(reader.spacing(), 0);

    LOAD_STYLE(propagationThemeAndStyle.qml)
    attached->setStyle(style.data());
    QCOMPARE(attached->style(), style.data());
    QCOMPARE(styleChangedSpy.count(), 1);
    QCOMPARE(reader.spacing(), 6);

    attached->setStyle(nullptr);
    QCOMPARE(attached->style(), nullptr);
    QCOMPARE(styleChangedSpy.count(), 2);
    QCOMPARE(reader.spacing(), 0);
}

void tst_StyleKit::changeFallbackStyleAtRunTime()
{
    // A fallback style that is set (or cleared) after the style has been loaded
    // must cause the style to be reapplied, so that readers see the new values.
    QQStyleKitStyle style;
    QQStyleKitStyle fallbackStyle;
    style.componentComplete();
    fallbackStyle.componentComplete();

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);

    QSignalSpy fallbackChangedSpy(&style, &QQStyleKitStyle::fallbackStyleChanged);

    fallbackStyle.button()->setSpacing(3);
    style.setFallbackStyle(&fallbackStyle);
    QCOMPARE(fallbackChangedSpy.count(), 1);
    QCOMPARE(reader.spacing(), 3);

    style.setFallbackStyle(nullptr);
    QCOMPARE(fallbackChangedSpy.count(), 2);
    QCOMPARE(reader.spacing(), 0);

    style.setFallbackStyle(&fallbackStyle);
    QCOMPARE(fallbackChangedSpy.count(), 3);
    QCOMPARE(reader.spacing(), 3);
}

void tst_StyleKit::setCustomFallbackStyle_data()
{
    QTest::addColumn<bool>("setBeforeCompleted");
    QTest::newRow("before completed") << true;
    QTest::newRow("after completed") << false;
}

void tst_StyleKit::setCustomFallbackStyle()
{
    /* Style assigns a default fallback style to itself. A custom fallback style
     * that is assigned to the style should replace it, regardless if it was
     * assigned before or after the style was completed. */
    QFETCH(bool, setBeforeCompleted);

    QQStyleKitStyle customFallbackStyle;
    static_cast<QQmlParserStatus *>(&customFallbackStyle)->componentComplete();

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl::fromLocalFile(
            QStringLiteral(QT_QMLTEST_DATADIR) + "/customFallbackStyle.qml"_L1));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    QScopedPointer<QQStyleKitStyle> style(
            qobject_cast<QQStyleKitStyle *>(component.beginCreate(engine.rootContext())));
    QVERIFY(style);

    if (setBeforeCompleted)
        style->setFallbackStyle(&customFallbackStyle);

    component.completeCreate();

    if (!setBeforeCompleted) {
        // The style should get the default fallback style from Style
        QVERIFY(style->fallbackStyle());
        QCOMPARE_NE(style->fallbackStyle(), &customFallbackStyle);
        style->setFallbackStyle(&customFallbackStyle);
    }

    QCOMPARE(style->fallbackStyle(), &customFallbackStyle);
}

void tst_StyleKit::nullFallbackStyle()
{
    /* A Style declared in QML gets a default fallback style from Style.qml. Setting
     * fallbackStyle to null overrides it, and should leave the style without a fallback
     * style, also when the property is read while the style is being created. The style
     * should still be fully usable: properties assigned in the style or its theme should
     * be read as usual, while unassigned properties should resolve to their default
     * values, rather than to the values from the default fallback style. */
    LOAD_STYLE(nullFallbackStyle.qml)
    QVERIFY(style->loaded());
    QCOMPARE(style->fallbackStyle(), nullptr);
    QCOMPARE(style->property("fallbackChainLength").toInt(), 1);
    QVERIFY(style->dependsOn(style.data()));

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);
    reader.setExplicitStyle(style.data());

    QCOMPARE(reader.spacing(), 3);       // from the style
    QCOMPARE(reader.topPadding(), 4);    // from the theme
    QCOMPARE(reader.bottomPadding(), 0); // unassigned, the default fallback style would give 5

    /* Fonts and palettes are resolved through the fallback chain as well. Since
     * none are assigned, they should end up the same as for a style created from
     * c++, which never had a fallback style to begin with. */
    QQStyleKitStyle styleWithoutFallback;
    styleWithoutFallback.componentComplete();
    QVERIFY(styleWithoutFallback.loaded());
    QCOMPARE(styleWithoutFallback.fallbackStyle(), nullptr);

    QQStyleKitReader readerWithoutFallback;
    readerWithoutFallback.setControlType(QQStyleKitReader::ControlType::Button);
    readerWithoutFallback.setCompleted(true);
    readerWithoutFallback.setExplicitStyle(&styleWithoutFallback);
    QCOMPARE(reader.font(), readerWithoutFallback.font());
    QCOMPARE(reader.effectivePalette(), readerWithoutFallback.effectivePalette());

    // Recreating the theme should work without a fallback style. There is no dark
    // theme, so the value assigned in the light theme should go away.
    style->setThemeName("Dark"_L1);
    QCOMPARE(reader.spacing(), 3);
    QCOMPARE(reader.topPadding(), 0);
    style->setThemeName("Light"_L1);
    QCOMPARE(reader.topPadding(), 4);

    // Assigning a fallback style at run-time should make its values visible
    QQStyleKitStyle fallbackStyle;
    fallbackStyle.componentComplete();
    QVERIFY(fallbackStyle.loaded());
    fallbackStyle.button()->setSpacing(7);
    fallbackStyle.button()->setBottomPadding(8);

    style->setFallbackStyle(&fallbackStyle);
    QCOMPARE(style->fallbackStyle(), &fallbackStyle);
    QCOMPARE(style->property("fallbackChainLength").toInt(), 2);
    QVERIFY(style->dependsOn(&fallbackStyle));
    QCOMPARE(reader.spacing(), 3);
    QCOMPARE(reader.bottomPadding(), 8);

    // And setting it back to null should remove them again
    style->setFallbackStyle(nullptr);
    QCOMPARE(style->fallbackStyle(), nullptr);
    QCOMPARE(style->property("fallbackChainLength").toInt(), 1);
    QVERIFY(!style->dependsOn(&fallbackStyle));
    QCOMPARE(reader.spacing(), 3);
    QCOMPARE(reader.bottomPadding(), 0);
}

void tst_StyleKit::readFallbackStyleDuringCreation()
{
    /* Reading fallbackStyle while the style is being created should not instantiate
     * the deferred default fallback style prematurely. Instead it should be created,
     * and completed, as a part of completing the style, so that it ends up fully
     * loaded, and the style can read values from it. */
    LOAD_STYLE(readFallbackStyleDuringCreation.qml)
    QVERIFY(style->loaded());

    QQStyleKitStyle *fallbackStyle = style->fallbackStyle();
    QVERIFY(fallbackStyle);
    QVERIFY(fallbackStyle->loaded());
    QCOMPARE(style->property("fallbackChainLength").toInt(), 2);

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);
    reader.setExplicitStyle(style.data());

    // The default fallback style assigns a padding of 5 to all controls
    QCOMPARE(reader.bottomPadding(), 5);
}

void tst_StyleKit::changeFallbackStyleInFallbackHierarchy()
{
    /* A style can fall back to a style that falls back to yet another style, and so on.
     * Check that a fallback style that is set (or cleared) anywhere in that hierarchy,
     * after the styles have been loaded, notifies the StyleReaders that read from the
     * current style, and that they then read the new values. This includes values that
     * are only assigned in the deepest style in the hierarchy. */
    QQStyleKitStyle style;
    QQStyleKitStyle fallbackStyle;
    QQStyleKitStyle fallbackFallbackStyle;
    style.componentComplete();
    fallbackStyle.componentComplete();
    fallbackFallbackStyle.componentComplete();

    QVERIFY(style.loaded());
    QVERIFY(fallbackStyle.loaded());
    QVERIFY(fallbackFallbackStyle.loaded());

    /* 'spacing' is only assigned in the deepest style in the hierarchy, so that it can
     * be used to detect that a reader resolves it through the whole fallback chain.
     * 'padding' is not assigned at all, as a sanity check that the readers don't read
     * a bogus value for the properties that remain unassigned. */
    fallbackFallbackStyle.button()->setSpacing(20);

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    attached->setStyle(&style);
    QCOMPARE(QQStyleKitStyle::current(), &style);

    // The reader reads from the current style, without an explicit style
    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);
    QCOMPARE(reader.spacing(), 0);
    QCOMPARE(reader.padding(), 0);

    QSignalSpy spacingChangedSpy(&reader, &QQStyleKitReader::spacingChanged);
    QSignalSpy paddingChangedSpy(&reader, &QQStyleKitReader::paddingChanged);
    QVERIFY(spacingChangedSpy.isValid());
    QVERIFY(paddingChangedSpy.isValid());

    // Setting the fallback style of the current style should notify the reader.
    // The new fallback style assigns no values, so 'spacing' is still unset.
    style.setFallbackStyle(&fallbackStyle);
    QVERIFY(style.dependsOn(&fallbackStyle));
    QCOMPARE(spacingChangedSpy.count(), 1);
    QCOMPARE(reader.spacing(), 0);

    /* Setting the fallback style of the fallback style should notify the reader as
     * well, even though the style that changed is neither the current style, nor set
     * as an explicit style on any reader. And since the current style and its direct
     * fallback style leave 'spacing' unassigned, the reader should now resolve it all
     * the way down to the deepest style in the hierarchy. */
    fallbackStyle.setFallbackStyle(&fallbackFallbackStyle);
    QVERIFY(style.dependsOn(&fallbackFallbackStyle));
    QCOMPARE(spacingChangedSpy.count(), 2);
    QCOMPARE(reader.spacing(), 20);

    // Clearing the fallback style of the fallback style should notify the reader
    // as well, which should then no longer see the value from the deepest style.
    fallbackStyle.setFallbackStyle(nullptr);
    QVERIFY(!style.dependsOn(&fallbackFallbackStyle));
    QCOMPARE(spacingChangedSpy.count(), 3);
    QCOMPARE(reader.spacing(), 0);

    // Setting it back again should restore the value from the deepest style
    fallbackStyle.setFallbackStyle(&fallbackFallbackStyle);
    QCOMPARE(spacingChangedSpy.count(), 4);
    QCOMPARE(reader.spacing(), 20);

    // Unlinking the whole hierarchy from the current style should notify the
    // reader, which should then not see any of the values in it.
    style.setFallbackStyle(nullptr);
    QVERIFY(!style.dependsOn(&fallbackStyle));
    QVERIFY(!style.dependsOn(&fallbackFallbackStyle));
    QCOMPARE(spacingChangedSpy.count(), 5);
    QCOMPARE(reader.spacing(), 0);

    /* Changing the fallback style of a style that the current style no longer
     * depends on should not notify the reader. */
    fallbackStyle.setFallbackStyle(nullptr);
    QCOMPARE(spacingChangedSpy.count(), 5);
    QCOMPARE(reader.spacing(), 0);

    // 'padding' was never assigned anywhere in the hierarchy
    QCOMPARE(reader.padding(), 0);
}

void tst_StyleKit::changeFallbackStyleInFallbackHierarchyUpdatesFont()
{
    /* Unlike the control properties, which a StyleReader resolves on demand, the
     * fonts are resolved up-front into the theme of the style the reader reads
     * from, by walking the whole fallback chain. That resolve therefore needs to be
     * redone whenever a fallback style changes anywhere in the hierarchy, and not only
     * in the style that the reader reads from. */
    QQStyleKitStyle style;
    QQStyleKitStyle fallbackStyle;
    QQStyleKitStyle fallbackFallbackStyle;
    style.componentComplete();
    fallbackStyle.componentComplete();
    fallbackFallbackStyle.componentComplete();

    QVERIFY(style.loaded());
    QVERIFY(fallbackStyle.loaded());
    QVERIFY(fallbackFallbackStyle.loaded());

    // The font is only assigned in the deepest style in the hierarchy
    constexpr int deepPixelSize = 33;
    QFont deepFont;
    deepFont.setPixelSize(deepPixelSize);
    fallbackFallbackStyle.button()->text()->setFont(deepFont);

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    attached->setStyle(&style);
    QCOMPARE(QQStyleKitStyle::current(), &style);

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy fontChangedSpy(reader.text(), &QQStyleKitTextProperties::fontChanged);
    QVERIFY(fontChangedSpy.isValid());
    QVERIFY(reader.text()->font().pixelSize() != deepPixelSize);

    // The direct fallback style assigns no font, so the reader's font is unchanged
    style.setFallbackStyle(&fallbackStyle);
    QVERIFY(reader.text()->font().pixelSize() != deepPixelSize);

    /* Setting the fallback style of the fallback style brings the deepest style into
     * the hierarchy. The reader's font must then be resolved through the whole chain,
     * even though the style that changed is not the one the reader reads from. */
    fallbackStyle.setFallbackStyle(&fallbackFallbackStyle);
    QCOMPARE(reader.text()->font().pixelSize(), deepPixelSize);
    QVERIFY(fontChangedSpy.count() > 0);

    // Unlinking the deepest style again should drop its font
    fontChangedSpy.clear();
    fallbackStyle.setFallbackStyle(nullptr);
    QVERIFY(reader.text()->font().pixelSize() != deepPixelSize);
    QVERIFY(fontChangedSpy.count() > 0);

    /* The same must hold for a reader with an explicit style, which can read from a
     * style that is not the current one, and that may therefore have been modified
     * while no reader was reading from it. */
    QQStyleKitStyle explicitStyle;
    QQStyleKitStyle explicitFallbackStyle;
    explicitStyle.componentComplete();
    explicitFallbackStyle.componentComplete();
    explicitStyle.setFallbackStyle(&explicitFallbackStyle);
    explicitFallbackStyle.setFallbackStyle(&fallbackFallbackStyle);

    QQStyleKitReader explicitReader;
    explicitReader.setControlType(QQStyleKitReader::ControlType::Button);
    explicitReader.setCompleted(true);
    explicitReader.setExplicitStyle(&explicitStyle);
    QCOMPARE(explicitReader.text()->font().pixelSize(), deepPixelSize);

    // And a change deep in the explicit style's hierarchy must reach it as well
    explicitFallbackStyle.setFallbackStyle(nullptr);
    QVERIFY(explicitReader.text()->font().pixelSize() != deepPixelSize);
    explicitFallbackStyle.setFallbackStyle(&fallbackFallbackStyle);
    QCOMPARE(explicitReader.text()->font().pixelSize(), deepPixelSize);

    // The reader on the current style must not be affected by any of that
    QVERIFY(reader.text()->font().pixelSize() != deepPixelSize);

    explicitReader.setExplicitStyle(nullptr);
}

void tst_StyleKit::fallbackStyleLoop()
{
    /* A Style refuses to set a fallback style that already depends on it,
     * since that would create a loop in the fallback chain. Test that we
     * print a warning message when a loop is detected. */
    QQStyleKitStyle style;
    QQStyleKitStyle fallbackStyle;
    QQStyleKitStyle fallbackFallbackStyle;
    QQStyleKitStyle unrelatedStyle;

    style.setObjectName("style"_L1);
    fallbackStyle.setObjectName("fallbackStyle"_L1);
    fallbackFallbackStyle.setObjectName("fallbackFallbackStyle"_L1);

    style.componentComplete();
    fallbackStyle.componentComplete();
    fallbackFallbackStyle.componentComplete();
    unrelatedStyle.componentComplete();

    style.setFallbackStyle(&fallbackStyle);
    fallbackStyle.setFallbackStyle(&fallbackFallbackStyle);
    QVERIFY(style.dependsOn(&fallbackFallbackStyle));

    QSignalSpy fallbackStyleChangedSpy(&fallbackFallbackStyle, &QQStyleKitStyle::fallbackStyleChanged);
    QSignalSpy styleFallbackStyleChangedSpy(&style, &QQStyleKitStyle::fallbackStyleChanged);
    QVERIFY(fallbackStyleChangedSpy.isValid());
    QVERIFY(styleFallbackStyleChangedSpy.isValid());

    // Closing the loop at the end of the chain should be refused
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(
        "Cannot set fallbackStyle to style with objectName 'style', "
        "since that would create a loop in the fallback chain!"_L1));

    fallbackFallbackStyle.setFallbackStyle(&style);
    QVERIFY(!fallbackFallbackStyle.dependsOn(&style));
    QCOMPARE(fallbackStyleChangedSpy.count(), 0);

    // So should a style that falls back to itself, which should keep its fallback style
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(
        "Cannot set fallbackStyle to style with objectName 'style', "
        "since that would create a loop in the fallback chain!"_L1));

    style.setFallbackStyle(&style);
    QVERIFY(style.dependsOn(&fallbackStyle));
    QCOMPARE(styleFallbackStyleChangedSpy.count(), 0);

    // Extending the chain with a style that is not already in it is fine
    fallbackFallbackStyle.setFallbackStyle(&unrelatedStyle);
    QVERIFY(style.dependsOn(&unrelatedStyle));
    QCOMPARE(fallbackStyleChangedSpy.count(), 1);
}

void tst_StyleKit::changeFallbackStyleWithNoReaders()
{
    /* A style's resolved fonts must be kept up-to-date even while no StyleReader
     * is reading from it, since a reader that starts reading from it later takes
     * them as they are, without resolving them again. */
    QQStyleKitStyle style;
    QQStyleKitStyle fallbackStyle;
    style.componentComplete();
    fallbackStyle.componentComplete();

    QVERIFY(style.loaded());
    QVERIFY(fallbackStyle.loaded());

    constexpr int fallbackPixelSize = 33;
    QFont fallbackFont;
    fallbackFont.setPixelSize(fallbackPixelSize);
    fallbackStyle.button()->text()->setFont(fallbackFont);

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    attached->setStyle(&style);
    QCOMPARE(QQStyleKitStyle::current(), &style);

    // Change the fallback style while no StyleReader exists
    style.setFallbackStyle(&fallbackStyle);

    // A reader created afterwards must still see the font from the fallback style
    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);
    QCOMPARE(reader.text()->font().pixelSize(), fallbackPixelSize);

    // The same must hold for a style that is only ever read through an explicit style
    QQStyleKitStyle explicitStyle;
    explicitStyle.componentComplete();
    QVERIFY(explicitStyle.loaded());
    explicitStyle.setFallbackStyle(&fallbackStyle);

    QQStyleKitReader explicitReader;
    explicitReader.setControlType(QQStyleKitReader::ControlType::Button);
    explicitReader.setCompleted(true);
    explicitReader.setExplicitStyle(&explicitStyle);
    QCOMPARE(explicitReader.text()->font().pixelSize(), fallbackPixelSize);

    explicitReader.setExplicitStyle(nullptr);
}

void tst_StyleKit::changeThemeInFallbackStyle()
{
    /* A property lookup searches the theme of every style in the fallback hierarchy,
     * and not just the theme of the style being read from. So when the theme of a
     * fallback style changes, the readers of the styles that fall back to it must be
     * notified, even though the style that changed is neither the current style nor
     * set as an explicit style on any reader. */
    LOAD_STYLE(fallbackStyleWithThemes.qml)
    QQStyleKitStyle *fallbackStyle = style.data();
    QVERIFY(fallbackStyle->loaded());

    QQStyleKitStyle currentStyle;
    currentStyle.componentComplete();
    QVERIFY(currentStyle.loaded());

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    attached->setStyle(&currentStyle);
    QCOMPARE(QQStyleKitStyle::current(), &currentStyle);

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    // 'spacing' is only assigned in the themes of the fallback style
    currentStyle.setFallbackStyle(fallbackStyle);
    QCOMPARE(reader.spacing(), 11);

    QSignalSpy spacingChangedSpy(&reader, &QQStyleKitReader::spacingChanged);
    QVERIFY(spacingChangedSpy.isValid());

    // Switching the theme of the fallback style must reach the reader
    fallbackStyle->setThemeName("Dark");
    QCOMPARE(reader.spacing(), 22);
    QCOMPARE(spacingChangedSpy.count(), 1);

    fallbackStyle->setThemeName("Light");
    QCOMPARE(reader.spacing(), 11);
    QCOMPARE(spacingChangedSpy.count(), 2);

    // Once unlinked, a theme change in that style must no longer notify the reader
    currentStyle.setFallbackStyle(nullptr);
    const int spacingChangedCount = spacingChangedSpy.count();
    fallbackStyle->setThemeName("Dark");
    QCOMPARE(spacingChangedSpy.count(), spacingChangedCount);
}

void tst_StyleKit::addOrRemoveStyleWhileIteratingStyles()
{
    /* QQStyleKitStyle::forEachStyle() iterates over all styles. Check that it's
     * robust enough to handle both removing and adding styles (from signal handlers)
     * while the iteration is ongoing. */
    constexpr int styleCount = 3;
    constexpr int styleToDelete = 0;
    constexpr int emittingStyle = 1;
    QList<QPointer<QQStyleKitStyle>> styles;
    QList<QPointer<QQStyleKitStyle>> addedStyles;

    QQStyleKitStyle fallbackFallbackStyle;
    fallbackFallbackStyle.componentComplete();
    QVERIFY(fallbackFallbackStyle.loaded());

    QQStyleKitStyle sharedFallbackStyle;
    sharedFallbackStyle.componentComplete();
    QVERIFY(sharedFallbackStyle.loaded());

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    auto cleanup = qScopeGuard([&] {
        attached->setStyle(nullptr);
        qDeleteAll(styles);
        qDeleteAll(addedStyles);
    });

    for (int i = 0; i < styleCount; ++i) {
        auto *s = new QQStyleKitStyle;
        s->componentComplete();
        s->setFallbackStyle(&sharedFallbackStyle);
        styles.append(s);
    }

    // Set the last style as the current one
    attached->setStyle(styles.last());
    QCOMPARE(QQStyleKitStyle::current(), styles.last());

    QQStyleKitReader currentReader;
    currentReader.setControlType(QQStyleKitReader::ControlType::Button);
    currentReader.setCompleted(true);

    QQStyleKitReader middleReader;
    middleReader.setControlType(QQStyleKitReader::ControlType::Button);
    middleReader.setCompleted(true);
    middleReader.setExplicitStyle(styles[emittingStyle]);

    QSignalSpy currentSpy(&currentReader, &QQStyleKitReader::spacingChanged);
    QSignalSpy middleSpy(&middleReader, &QQStyleKitReader::spacingChanged);
    QVERIFY(currentSpy.isValid());
    QVERIFY(middleSpy.isValid());

    /* Change the fallback style of the sharedFallbackStyle. This will cause
     * QQStyleKitStyle::forEachStyle() to iterate and reapply the styles, since they all
     * depend on a change to the fallback style.
     * The styles are reapplied in the order they were created, so when the reader of the middle
     * style is notified about the style change, the iteration has already passed the first style,
     * but has not yet reached the current style. Ensure that deleting the first style at that
     * point is safe, and that it doesn't cause the iteration to fail. Also ensure that adding a lot
     * of new styles at this point, which typically cause the list that forEachStyle() iterates to
     * reallocate, works as well. */
    bool stylesChangedFromHandler = false;
    connect(&middleReader, &QQStyleKitReader::spacingChanged, this, [&] {
        stylesChangedFromHandler = true;
        delete styles[styleToDelete].data();
        for (int i = 0; i < 100; ++i) {
            auto *s = new QQStyleKitStyle;
            s->componentComplete();
            addedStyles.append(s);
        }
    });

    sharedFallbackStyle.setFallbackStyle(&fallbackFallbackStyle);

    // Verify that the spacingChanged connection above ran
    QVERIFY(stylesChangedFromHandler);
    QVERIFY(!styles[styleToDelete]);

    // The deleted style should not have made forEachStyle() skip the other styles
    QCOMPARE(currentSpy.count(), 1);
    QCOMPARE(middleSpy.count(), 1);
}

void tst_StyleKit::addOrRemoveStyleReaderWhileChangingTheme_data()
{
    QTest::addColumn<int>("readerToDelete");

    QTest::newRow("delete first reader") << 0;
    QTest::newRow("delete reader before") << 1;
    QTest::newRow("delete reader after") << 3;
    QTest::newRow("delete last reader") << 4;
    QTest::newRow("add reader") << -1;
}

void tst_StyleKit::addOrRemoveStyleReaderWhileChangingTheme()
{
    /* When the theme changes, all the StyleReaders are reset and emit changed signals.
     * A signal handler can then add or remove StyleReaders, while we're still iterating
     * over them with QQStyleKitReader::forEachStyleReader(). Check that it's robust enough
     * to handle this, and that every reader is still notified exactly once. */
    QFETCH(int, readerToDelete);

    LOAD_STYLE(fallbackStyleWithThemes.qml)
    QVERIFY(style->loaded());
    QCOMPARE(style->themeName(), "Light"_L1);

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    constexpr int readerCount = 5;
    constexpr int emittingReader = 2;
    constexpr int addedReaderCount = 100;
    QList<QPointer<QQStyleKitReader>> readers;
    QList<QPointer<QQStyleKitReader>> addedReaders;

    auto cleanup = qScopeGuard([&] {
        qDeleteAll(readers);
        qDeleteAll(addedReaders);
        attached->setStyle(nullptr);
    });

    attached->setStyle(style.data());
    QCOMPARE(QQStyleKitStyle::current(), style.data());

    // Create a lot of StyleReaders, and listen for changed signals
    std::vector<std::unique_ptr<QSignalSpy>> spies;
    for (int i = 0; i < readerCount; ++i) {
        auto *reader = new QQStyleKitReader;
        reader->setControlType(QQStyleKitReader::ControlType::Button);
        reader->setCompleted(true);
        QCOMPARE(reader->spacing(), 11);
        readers.append(reader);
        spies.push_back(std::make_unique<QSignalSpy>(reader, &QQStyleKitReader::spacingChanged));
        QVERIFY(spies.back()->isValid());
    }

    // Upon reciving a changed signal from the theme change below, add or remove StyleReaders
    connect(readers[emittingReader], &QQStyleKitReader::spacingChanged, this, [&] {
        if (readerToDelete >= 0) {
            // If readerToDelete is non-negative, it means "remove the reader"
            delete readers[readerToDelete].data();
        } else {
            /* If readerToDelete == -1, it means "add a lot of readers to trigger a
             * reallocation of the list that forEachStyleReader() iterates." */
            for (int i = 0; i < addedReaderCount; ++i) {
                auto *reader = new QQStyleKitReader;
                reader->setControlType(QQStyleKitReader::ControlType::Button);
                reader->setCompleted(true);
                addedReaders.append(reader);
            }
        }
    });

    style->setThemeName("Dark");

    // Check that connection above was called
    if (readerToDelete >= 0) {
        QVERIFY(!readers[readerToDelete]);
    } else {
        QCOMPARE(addedReaders.size(), addedReaderCount);
        for (const auto &reader : std::as_const(addedReaders))
            QCOMPARE(reader->spacing(), 22);
    }

    /* Check that each reader was visited once from forEachStyleReader(), and
     * that spacing has the correct value, as set by the Dark theme. */
    for (int i = 0; i < readerCount; ++i) {
        if (i == readerToDelete)
            continue;
        QVERIFY2(readers[i], qPrintable(QStringLiteral("reader %1").arg(i)));
        QCOMPARE(readers[i]->spacing(), 22);
        QVERIFY2(spies[i]->count() == 1,
                 qPrintable(QStringLiteral("reader %1 got %2 changed signals")
                            .arg(i).arg(spies[i]->count())));
    }
}

void tst_StyleKit::changeThemeWhileChangingTheme()
{
    /* When the theme changes, all the StyleReaders that reads from the affected
     * style are reset and emit changed signals. A signal handler can then change
     * the theme once more, while we're still iterating over the readers. This will
     * lead to a nested call to QQStyleKitReader::forEachStyleReader().
     * Check that forEachStyleReader() is robust enough to handle nested calls (and
     * nested theme changes), and that the affected StyleReaders end up reporting the
     * correct style property values in the end. */
    LOAD_STYLE(fallbackStyleWithThemes.qml)
    QVERIFY(style->loaded());
    QCOMPARE(style->themeName(), "Light"_L1);

    auto *attached = QQStyleKit::qmlAttachedProperties();
    QVERIFY(attached);

    constexpr int readerCount = 5;
    constexpr int emittingReader = 2;
    QList<QQStyleKitReader *> readers;

    auto cleanup = qScopeGuard([&] {
        qDeleteAll(readers);
        attached->setStyle(nullptr);
    });

    attached->setStyle(style.data());
    QCOMPARE(QQStyleKitStyle::current(), style.data());

    QList<qreal> lastNotifiedSpacing(readerCount, -1);
    QList<int> notifyCount(readerCount, 0);

    for (int i = 0; i < readerCount; ++i) {
        auto *reader = new QQStyleKitReader;
        reader->setControlType(QQStyleKitReader::ControlType::Button);
        reader->setCompleted(true);
        QCOMPARE(reader->spacing(), 11);
        readers.append(reader);

        /* Record each emitted spacingChanged signal for each reader (which will happen
         * each time we change theme), so that we can verify in the end that the correct
         * value was emitted last. */
       connect(reader, &QQStyleKitReader::spacingChanged, this, [&, reader, i] {
            lastNotifiedSpacing[i] = reader->spacing();
            ++notifyCount[i];
        });
    }

    /* Add a connection that changes the theme once more, while we're already
     * in the middle of changing a theme. */
    bool themeChangedFromHandler = false;
    connect(readers[emittingReader], &QQStyleKitReader::spacingChanged, this, [&] {
        if (themeChangedFromHandler)
            return;
        themeChangedFromHandler = true;
        style->setThemeName("Light");
    });

    style->setThemeName("Dark");
    QVERIFY(themeChangedFromHandler);
    QCOMPARE(style->themeName(), "Light"_L1);

    // Check that the readers report values from the last set theme (Light)
    for (int i = 0; i < readerCount; ++i) {
        QCOMPARE(readers[i]->spacing(), 11);
        QVERIFY2(lastNotifiedSpacing[i] == 11,
                 qPrintable(QStringLiteral("reader %1 was last notified with spacing %2")
                            .arg(i).arg(lastNotifiedSpacing[i])));
        QVERIFY2(notifyCount[i] > 0,
                 qPrintable(QStringLiteral("reader %1 got no changed signals").arg(i)));
    }
}

void tst_StyleKit::emitStyleResetWhenStyleIsReapplied()
{
    /* __styleReset is emitted whenever a style has been reapplied, that is, whenever
     * something that can change the properties it resolves has changed, like its
     * theme or its fallback style. Since a style also resolves properties from the
     * styles it falls back to, a change in a fallback style emits __styleReset in
     * every style that depends on it as well. */
    LOAD_STYLE(fallbackStyleWithThemes.qml)
    QQStyleKitStyle *fallbackStyle = style.data();
    QVERIFY(fallbackStyle->loaded());
    QCOMPARE(fallbackStyle->themeName(), "Light"_L1);

    QQStyleKitStyle topLevelStyle;
    topLevelStyle.setThemeName("Light");
    topLevelStyle.componentComplete();
    QVERIFY(topLevelStyle.loaded());

    QSignalSpy topLevelStyleResetSpy(&topLevelStyle, &QQStyleKitStyle::__styleReset);
    QSignalSpy fallbackTopLevelStyleResetSpy(fallbackStyle, &QQStyleKitStyle::__styleReset);
    QVERIFY(topLevelStyleResetSpy.isValid());
    QVERIFY(fallbackTopLevelStyleResetSpy.isValid());

    // Changing the fallback style changes the top-level
    topLevelStyle.setFallbackStyle(fallbackStyle);
    QCOMPARE(topLevelStyleResetSpy.count(), 1);
    QCOMPARE(fallbackTopLevelStyleResetSpy.count(), 0);

    // A theme change in the fallback affects the top-level
    fallbackStyle->setThemeName("Dark");
    QCOMPARE(topLevelStyleResetSpy.count(), 2);
    QCOMPARE(fallbackTopLevelStyleResetSpy.count(), 1);

    // Removing the fallback affects only the top-level
    topLevelStyle.setFallbackStyle(nullptr);
    QCOMPARE(topLevelStyleResetSpy.count(), 3);
    QCOMPARE(fallbackTopLevelStyleResetSpy.count(), 1);

    // Once removed, a theme change in the fallback no longer affects the top-level
    fallbackStyle->setThemeName("Light");
    QCOMPARE(topLevelStyleResetSpy.count(), 3);
    QCOMPARE(fallbackTopLevelStyleResetSpy.count(), 2);
}

void tst_StyleKit::colorSchemeChanged_data()
{
    QTest::addColumn<bool>("topLevelUsesSystemTheme");
    QTest::addColumn<bool>("fallbackUsesSystemTheme");
    QTest::addColumn<int>("expectedTopLevelStyleResetCount");
    QTest::addColumn<int>("expectedFallbackStyleResetCount");

    QTest::newRow("no system theme") << false << false << 0 << 0;
    QTest::newRow("system theme in top-level") << true << false << 1 << 0;
    QTest::newRow("system theme in fallback") << false << true << 1 << 1;
    QTest::newRow("system theme in both") << true << true << 1 << 1;
}

void tst_StyleKit::colorSchemeChanged()
{
    /* When the color scheme changes, only the styles that use the "System" theme
     * need to recreate their theme and emit __styleReset. In addition, a style that
     * has such a style in its fallback chain resolves properties from it, so it should
     * emit __styleReset as well. But a fallback style doesn't depend on the styles
     * that fall back to it, so it should not be affected by them. */
    QFETCH(bool, topLevelUsesSystemTheme);
    QFETCH(bool, fallbackUsesSystemTheme);
    QFETCH(int, expectedTopLevelStyleResetCount);
    QFETCH(int, expectedFallbackStyleResetCount);

    LOAD_STYLE(fallbackStyleWithThemes.qml)
    QQStyleKitStyle *fallbackStyle = style.data();
    QVERIFY(fallbackStyle->loaded());

    /* The top-level style needs a light and a dark theme for its theme to actually
     * change with the color scheme, so we create it from the same file as LOAD_STYLE
     * used (fallbackStyleWithThemes.qml). */
    QScopedPointer<QQStyleKitStyle> topLevelStyle(
            qobject_cast<QQStyleKitStyle *>(component.create()));
    QVERIFY(topLevelStyle);
    QVERIFY(topLevelStyle->loaded());
    topLevelStyle->setFallbackStyle(fallbackStyle);

    // Set the themes before creating the spies, since setting them emits __styleReset
    topLevelStyle->setThemeName(topLevelUsesSystemTheme ? "System" : "Light");
    fallbackStyle->setThemeName(fallbackUsesSystemTheme ? "System" : "Light");

    QSignalSpy topLevelStyleResetSpy(topLevelStyle.data(), &QQStyleKitStyle::__styleReset);
    QSignalSpy fallbackStyleResetSpy(fallbackStyle, &QQStyleKitStyle::__styleReset);
    QVERIFY(topLevelStyleResetSpy.isValid());
    QVERIFY(fallbackStyleResetSpy.isValid());

    auto restoreColorScheme = qScopeGuard([] { QGuiApplication::styleHints()->unsetColorScheme(); });
    if (!toggleColorScheme())
        QSKIP("This platform does not support changing the color scheme");

    QCOMPARE(topLevelStyleResetSpy.count(), expectedTopLevelStyleResetCount);
    QCOMPARE(fallbackStyleResetSpy.count(), expectedFallbackStyleResetCount);
}

void tst_StyleKit::emitControlPropertyChangedInAllRelevantStyleReaders()
{
    // Check that if a property in the Style is changed at run-time, all
    // relevant StyleReaders are notified. This also includes writing to a base
    // type, which should notify all readers for derived types as well.
    // Also do a sanity check that we don't emit changed signals for unrelated
    // properties at the same time.
    QQStyleKitStyle style;
    style.componentComplete();
    QVERIFY(style.loaded());

    QQStyleKit::qmlAttachedProperties()->setStyle(&style);
    QCOMPARE(QQStyleKitStyle::current(), &style);

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy spacingChangedSpy(&reader, &QQStyleKitReader::spacingChanged);
    QSignalSpy paddingChangedSpy(&reader, &QQStyleKitReader::paddingChanged);
    QVERIFY(spacingChangedSpy.isValid());
    QVERIFY(paddingChangedSpy.isValid());

    style.control()->setSpacing(3);
    QCOMPARE(reader.spacing(), 3);
    QCOMPARE(spacingChangedSpy.count(), 1);
    QCOMPARE(paddingChangedSpy.count(), 0);

    style.abstractButton()->setSpacing(6);
    QCOMPARE(reader.spacing(), 6);
    QCOMPARE(spacingChangedSpy.count(), 2);
    QCOMPARE(paddingChangedSpy.count(), 0);

    style.button()->setSpacing(9);
    QCOMPARE(reader.spacing(), 9);
    QCOMPARE(spacingChangedSpy.count(), 3);
    QCOMPARE(paddingChangedSpy.count(), 0);

    // Setting the same value again should not emit a changed signal
    style.control()->setSpacing(3);
    style.abstractButton()->setSpacing(6);
    style.button()->setSpacing(9);
    QCOMPARE(reader.spacing(), 9);
    QCOMPARE(spacingChangedSpy.count(), 3);
    QCOMPARE(paddingChangedSpy.count(), 0);
}

void tst_StyleKit::emitDelegatePropertyChangedInAllRelevantStyleReaders()
{
    // Same as emitControlPropertyChangedInAllRelevantStyleReaders(), but for a
    // property in a delegate (here: background.radius). Check that if the property
    // is changed at run-time, all relevant StyleReaders are notified. This also
    // includes writing to a base type, which should notify all readers for derived
    // types as well. Also do a sanity check that we don't emit changed signals for
    // unrelated properties at the same time.
    QQStyleKitStyle style;
    style.componentComplete();
    QVERIFY(style.loaded());

    QQStyleKit::qmlAttachedProperties()->setStyle(&style);
    QCOMPARE(QQStyleKitStyle::current(), &style);

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    const QQStyleKitDelegateProperties *background = reader.background();
    QVERIFY(background);

    QSignalSpy radiusChangedSpy(background, &QQStyleKitDelegateProperties::radiusChanged);
    QSignalSpy widthChangedSpy(background, &QQStyleKitDelegateProperties::widthChanged);
    QVERIFY(radiusChangedSpy.isValid());
    QVERIFY(widthChangedSpy.isValid());

    style.control()->background()->setRadius(3);
    QCOMPARE(background->radius(), 3);
    QCOMPARE(radiusChangedSpy.count(), 1);
    QCOMPARE(widthChangedSpy.count(), 0);

    style.abstractButton()->background()->setRadius(6);
    QCOMPARE(background->radius(), 6);
    QCOMPARE(radiusChangedSpy.count(), 2);
    QCOMPARE(widthChangedSpy.count(), 0);

    style.button()->background()->setRadius(9);
    QCOMPARE(background->radius(), 9);
    QCOMPARE(radiusChangedSpy.count(), 3);
    QCOMPARE(widthChangedSpy.count(), 0);

    // Setting the same value again should not emit a changed signal
    style.control()->background()->setRadius(3);
    style.abstractButton()->background()->setRadius(6);
    style.button()->background()->setRadius(9);
    QCOMPARE(background->radius(), 9);
    QCOMPARE(radiusChangedSpy.count(), 3);
    QCOMPARE(widthChangedSpy.count(), 0);
}

void tst_StyleKit::emitControlPropertyChangedInFallbackStyle()
{
    // Check that if a property in a fallback style is changed at run-time, all
    // StyleReaders that use the style that owns the fallback style are notified.
    // This should also work for a fallback style of a fallback style.
    // The fallback styles are children of the style that uses them, as when they
    // are declared inline in QML ("fallbackStyle: Style { ... }").
    QQStyleKitStyle style;
    auto *fallbackStyle = new QQStyleKitStyle(&style);
    auto *fallbackFallbackStyle = new QQStyleKitStyle(fallbackStyle);
    style.setFallbackStyle(fallbackStyle);
    fallbackStyle->setFallbackStyle(fallbackFallbackStyle);
    fallbackFallbackStyle->componentComplete();
    fallbackStyle->componentComplete();
    style.componentComplete();

    QVERIFY(style.loaded());
    QVERIFY(style.dependsOn(fallbackStyle));
    QVERIFY(style.dependsOn(fallbackFallbackStyle));
    QVERIFY(fallbackStyle->dependsOn(fallbackFallbackStyle));

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy spacingChangedSpy(&reader, &QQStyleKitReader::spacingChanged);
    QSignalSpy paddingChangedSpy(&reader, &QQStyleKitReader::paddingChanged);
    QVERIFY(spacingChangedSpy.isValid());
    QVERIFY(paddingChangedSpy.isValid());

    fallbackFallbackStyle->button()->setSpacing(3);
    QCOMPARE(reader.spacing(), 3);
    QCOMPARE(spacingChangedSpy.count(), 1);
    QCOMPARE(paddingChangedSpy.count(), 0);

    fallbackStyle->control()->setSpacing(6);
    QCOMPARE(reader.spacing(), 6);
    QCOMPARE(spacingChangedSpy.count(), 2);
    QCOMPARE(paddingChangedSpy.count(), 0);

    fallbackStyle->abstractButton()->setSpacing(9);
    QCOMPARE(reader.spacing(), 9);
    QCOMPARE(spacingChangedSpy.count(), 3);
    QCOMPARE(paddingChangedSpy.count(), 0);

    fallbackStyle->button()->setSpacing(12);
    QCOMPARE(reader.spacing(), 12);
    QCOMPARE(spacingChangedSpy.count(), 4);
    QCOMPARE(paddingChangedSpy.count(), 0);

    // Setting the same value again should not emit a changed signal
    fallbackFallbackStyle->button()->setSpacing(3);
    fallbackStyle->control()->setSpacing(6);
    fallbackStyle->abstractButton()->setSpacing(9);
    fallbackStyle->button()->setSpacing(12);
    QCOMPARE(reader.spacing(), 12);
    QCOMPARE(spacingChangedSpy.count(), 4);
    QCOMPARE(paddingChangedSpy.count(), 0);
}

void tst_StyleKit::emitDelegatePropertyChangedInFallbackStyle()
{
    // Same as emitControlPropertyChangedInFallbackStyle(), but for a property
    // in a delegate (here: background.radius).
    QQStyleKitStyle style;
    auto *fallbackStyle = new QQStyleKitStyle(&style);
    style.setFallbackStyle(fallbackStyle);
    fallbackStyle->componentComplete();
    style.componentComplete();

    QVERIFY(style.loaded());
    QVERIFY(style.dependsOn(fallbackStyle));

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    const QQStyleKitDelegateProperties *background = reader.background();
    QVERIFY(background);

    QSignalSpy radiusChangedSpy(background, &QQStyleKitDelegateProperties::radiusChanged);
    QSignalSpy widthChangedSpy(background, &QQStyleKitDelegateProperties::widthChanged);
    QVERIFY(radiusChangedSpy.isValid());
    QVERIFY(widthChangedSpy.isValid());

    fallbackStyle->control()->background()->setRadius(3);
    QCOMPARE(background->radius(), 3);
    QCOMPARE(radiusChangedSpy.count(), 1);
    QCOMPARE(widthChangedSpy.count(), 0);

    fallbackStyle->abstractButton()->background()->setRadius(6);
    QCOMPARE(background->radius(), 6);
    QCOMPARE(radiusChangedSpy.count(), 2);
    QCOMPARE(widthChangedSpy.count(), 0);

    fallbackStyle->button()->background()->setRadius(9);
    QCOMPARE(background->radius(), 9);
    QCOMPARE(radiusChangedSpy.count(), 3);
    QCOMPARE(widthChangedSpy.count(), 0);

    // Setting the same value again should not emit a changed signal
    fallbackStyle->control()->background()->setRadius(3);
    fallbackStyle->abstractButton()->background()->setRadius(6);
    fallbackStyle->button()->background()->setRadius(9);
    QCOMPARE(background->radius(), 9);
    QCOMPARE(radiusChangedSpy.count(), 3);
    QCOMPARE(widthChangedSpy.count(), 0);
}

void tst_StyleKit::emitPropertyChangedInSharedFallbackStyle()
{
    // A fallback style doesn't have to be a child of the style that uses it. It can
    // be declared anywhere in the application, and assigned by id
    // ("fallbackStyle: styleDeclaredSomewhereElse"). This also means that the same
    // fallback style can be shared between several styles. Check that writing to a
    // property in such a shared fallback style notifies the StyleReaders of _all_
    // the styles that fall back to it, and that the styles otherwise remain
    // independent of each other.
    QQStyleKitStyle sharedFallbackStyle;
    QQStyleKitStyle style1;
    QQStyleKitStyle style2;

    style1.setFallbackStyle(&sharedFallbackStyle);
    style2.setFallbackStyle(&sharedFallbackStyle);
    sharedFallbackStyle.componentComplete();
    style1.componentComplete();
    style2.componentComplete();

    // The fallback style is a sibling of the styles that use it, not a child
    QCOMPARE(sharedFallbackStyle.parent(), nullptr);
    QVERIFY(style1.loaded());
    QVERIFY(style2.loaded());
    QVERIFY(style1.dependsOn(&sharedFallbackStyle));
    QVERIFY(style2.dependsOn(&sharedFallbackStyle));
    QVERIFY(!style1.dependsOn(&style2));
    QVERIFY(!style2.dependsOn(&style1));

    QQStyleKitReader reader1;
    reader1.setExplicitStyle(&style1);
    reader1.setControlType(QQStyleKitReader::ControlType::Button);
    reader1.setCompleted(true);

    QQStyleKitReader reader2;
    reader2.setExplicitStyle(&style2);
    reader2.setControlType(QQStyleKitReader::ControlType::Button);
    reader2.setCompleted(true);

    QSignalSpy spacingChangedSpy1(&reader1, &QQStyleKitReader::spacingChanged);
    QSignalSpy spacingChangedSpy2(&reader2, &QQStyleKitReader::spacingChanged);
    QSignalSpy paddingChangedSpy1(&reader1, &QQStyleKitReader::paddingChanged);
    QSignalSpy paddingChangedSpy2(&reader2, &QQStyleKitReader::paddingChanged);
    QVERIFY(spacingChangedSpy1.isValid());
    QVERIFY(spacingChangedSpy2.isValid());
    QVERIFY(paddingChangedSpy1.isValid());
    QVERIFY(paddingChangedSpy2.isValid());

    // A control property written to in the shared fallback style should be seen,
    // and notified, by the readers of both styles. This also includes base types.
    sharedFallbackStyle.control()->setSpacing(3);
    QCOMPARE(reader1.spacing(), 3);
    QCOMPARE(reader2.spacing(), 3);
    QCOMPARE(spacingChangedSpy1.count(), 1);
    QCOMPARE(spacingChangedSpy2.count(), 1);

    sharedFallbackStyle.abstractButton()->setSpacing(6);
    QCOMPARE(reader1.spacing(), 6);
    QCOMPARE(reader2.spacing(), 6);
    QCOMPARE(spacingChangedSpy1.count(), 2);
    QCOMPARE(spacingChangedSpy2.count(), 2);

    sharedFallbackStyle.button()->setSpacing(9);
    QCOMPARE(reader1.spacing(), 9);
    QCOMPARE(reader2.spacing(), 9);
    QCOMPARE(spacingChangedSpy1.count(), 3);
    QCOMPARE(spacingChangedSpy2.count(), 3);

    // Setting the same value again should not emit a changed signal
    sharedFallbackStyle.control()->setSpacing(3);
    sharedFallbackStyle.abstractButton()->setSpacing(6);
    sharedFallbackStyle.button()->setSpacing(9);
    QCOMPARE(reader1.spacing(), 9);
    QCOMPARE(reader2.spacing(), 9);
    QCOMPARE(spacingChangedSpy1.count(), 3);
    QCOMPARE(spacingChangedSpy2.count(), 3);

    // The same should be true for a property in a delegate (here: background.radius)
    const QQStyleKitDelegateProperties *background1 = reader1.background();
    const QQStyleKitDelegateProperties *background2 = reader2.background();
    QVERIFY(background1);
    QVERIFY(background2);

    QSignalSpy radiusChangedSpy1(background1, &QQStyleKitDelegateProperties::radiusChanged);
    QSignalSpy radiusChangedSpy2(background2, &QQStyleKitDelegateProperties::radiusChanged);
    QSignalSpy widthChangedSpy1(background1, &QQStyleKitDelegateProperties::widthChanged);
    QSignalSpy widthChangedSpy2(background2, &QQStyleKitDelegateProperties::widthChanged);

    sharedFallbackStyle.control()->background()->setRadius(3);
    QCOMPARE(background1->radius(), 3);
    QCOMPARE(background2->radius(), 3);
    QCOMPARE(radiusChangedSpy1.count(), 1);
    QCOMPARE(radiusChangedSpy2.count(), 1);

    sharedFallbackStyle.button()->background()->setRadius(6);
    QCOMPARE(background1->radius(), 6);
    QCOMPARE(background2->radius(), 6);
    QCOMPARE(radiusChangedSpy1.count(), 2);
    QCOMPARE(radiusChangedSpy2.count(), 2);

    // Sharing a fallback style should not make the two styles share anything else.
    // A property written to in one of them should only affect its own readers.
    style1.button()->setSpacing(12);
    QCOMPARE(reader1.spacing(), 12);
    QCOMPARE(reader2.spacing(), 9);
    QCOMPARE(spacingChangedSpy1.count(), 4);
    QCOMPARE(spacingChangedSpy2.count(), 3);

    style2.button()->background()->setRadius(15);
    QCOMPARE(background1->radius(), 6);
    QCOMPARE(background2->radius(), 15);
    QCOMPARE(radiusChangedSpy1.count(), 2);
    QCOMPARE(radiusChangedSpy2.count(), 3);

    // Sanity check that we didn't emit changed signals for unrelated properties
    QCOMPARE(paddingChangedSpy1.count(), 0);
    QCOMPARE(paddingChangedSpy2.count(), 0);
    QCOMPARE(widthChangedSpy1.count(), 0);
    QCOMPARE(widthChangedSpy2.count(), 0);
}

void tst_StyleKit::dontEmitPropertyChangedInUnrelatedStyleReaders()
{
    // Check that when a property in a style (or in its fallback style) is changed
    // at run-time, only the StyleReaders that can be affected by it are notified.
    // Readers that use a different style, or that have a control type that is
    // neither the same as, nor derived from, the control type that was written
    // to, should not be notified.
    QQStyleKitStyle style;
    auto *fallbackStyle = new QQStyleKitStyle(&style);
    style.setFallbackStyle(fallbackStyle);
    fallbackStyle->componentComplete();
    style.componentComplete();
    QVERIFY(style.loaded());

    QQStyleKitStyle otherStyle;
    otherStyle.componentComplete();
    QVERIFY(otherStyle.loaded());

    QQStyleKit::qmlAttachedProperties()->setStyle(&style);
    QCOMPARE(QQStyleKitStyle::current(), &style);

    auto initReader = [](QQStyleKitReader &reader, QQStyleKitStyle *explicitStyle,
                         QQStyleKitReader::ControlType type) {
        reader.setExplicitStyle(explicitStyle);
        reader.setControlType(type);
        reader.setCompleted(true);
    };

    // Button reader that uses the style explicitly
    QQStyleKitReader buttonReader;
    initReader(buttonReader, &style, QQStyleKitReader::ControlType::Button);
    // Button reader that uses the current style (which is the same style)
    QQStyleKitReader implicitButtonReader;
    initReader(implicitButtonReader, nullptr, QQStyleKitReader::ControlType::Button);
    // CheckBox shares AbstractButton as base type with Button, but is not a Button
    QQStyleKitReader checkBoxReader;
    initReader(checkBoxReader, &style, QQStyleKitReader::ControlType::CheckBox);
    // Slider only has Control as a base type
    QQStyleKitReader sliderReader;
    initReader(sliderReader, &style, QQStyleKitReader::ControlType::Slider);
    // Button reader that uses a completely different style
    QQStyleKitReader otherStyleButtonReader;
    initReader(otherStyleButtonReader, &otherStyle, QQStyleKitReader::ControlType::Button);

    QSignalSpy buttonSpy(&buttonReader, &QQStyleKitReader::spacingChanged);
    QSignalSpy implicitButtonSpy(&implicitButtonReader, &QQStyleKitReader::spacingChanged);
    QSignalSpy checkBoxSpy(&checkBoxReader, &QQStyleKitReader::spacingChanged);
    QSignalSpy sliderSpy(&sliderReader, &QQStyleKitReader::spacingChanged);
    QSignalSpy otherStyleButtonSpy(&otherStyleButtonReader, &QQStyleKitReader::spacingChanged);

    // Returns the number of spacingChanged signals for each reader, in the order:
    // { button, implicitButton, checkBox, slider, otherStyleButton }
    auto emitCounts = [&] {
        return QList<qsizetype>{ buttonSpy.count(), implicitButtonSpy.count(),
                                 checkBoxSpy.count(), sliderSpy.count(),
                                 otherStyleButtonSpy.count() };
    };

    style.button()->setSpacing(3);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 1, 1, 0, 0, 0 }));

    style.abstractButton()->setSpacing(6);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 2, 2, 1, 0, 0 }));

    style.control()->setSpacing(9);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 3, 3, 2, 1, 0 }));

    style.checkBox()->setSpacing(12);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 3, 3, 3, 1, 0 }));

    // Changes to the fallback style should follow the same rules
    fallbackStyle->button()->setSpacing(15);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 4, 4, 3, 1, 0 }));

    fallbackStyle->slider()->setSpacing(18);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 4, 4, 3, 2, 0 }));

    // Changes to the other style should only affect the reader using it
    otherStyle.button()->setSpacing(21);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 4, 4, 3, 2, 1 }));

    otherStyle.control()->setSpacing(24);
    QCOMPARE(emitCounts(), QList<qsizetype>({ 4, 4, 3, 2, 2 }));

    // Sanity check that each reader ended up with the expected value
    QCOMPARE(buttonReader.spacing(), 3);
    QCOMPARE(implicitButtonReader.spacing(), 3);
    QCOMPARE(checkBoxReader.spacing(), 12);
    QCOMPARE(sliderReader.spacing(), 9);
    QCOMPARE(otherStyleButtonReader.spacing(), 21);
}

void tst_StyleKit::onlyLoadTheCurrentStyle()
{
    // An application can contain several top-level styles, but only one of them can be
    // current (StyleKit.style). All StyleReaders that don't have an explicit style read
    // from the current style, so when a style finishes loading, it should only reset the
    // StyleReaders if it's the current one. The other styles are, at that point, just
    // inert objects in the application that nothing reads from.
    QQStyleKitStyle style1;
    QQStyleKitStyle style2;
    QQStyleKitStyle style3;

    style1.button()->setSpacing(3);
    style2.button()->setSpacing(6);
    style3.button()->setSpacing(9);

    QFont font3;
    font3.setPointSize(39);
    style3.button()->text()->setFont(font3);

    QQStyleKit::qmlAttachedProperties()->setStyle(&style2);
    QCOMPARE(QQStyleKitStyle::current(), &style2);

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy spacingChangedSpy(&reader, &QQStyleKitReader::spacingChanged);
    QVERIFY(spacingChangedSpy.isValid());

    // Completing a style will load it, and reapply it. But since neither style1 nor
    // style3 is current, no StyleReader should be reset because of them.
    style1.componentComplete();
    QVERIFY(style1.loaded());
    QCOMPARE(spacingChangedSpy.count(), 0);

    style3.componentComplete();
    QVERIFY(style3.loaded());
    QCOMPARE(spacingChangedSpy.count(), 0);

    // Completing the current style should reset the reader exactly once.
    style2.componentComplete();
    QVERIFY(style2.loaded());
    QCOMPARE(spacingChangedSpy.count(), 1);
    QCOMPARE(reader.spacing(), 6);

    /* A style that was skipped above should still have resolved the palettes and fonts
     * into its own theme, since a StyleReader that starts using it later on will read
     * them from there, without resolving them a second time. */
    QQStyleKitReader lateReader;
    lateReader.setControlType(QQStyleKitReader::ControlType::Button);
    lateReader.setCompleted(true);
    lateReader.setExplicitStyle(&style3);
    QCOMPARE(lateReader.spacing(), 9);
    QCOMPARE(lateReader.text()->font().pointSize(), 39);
}

void tst_StyleKit::loadExplicitStyleEvenIfNotCurrent()
{
    // A StyleReader can be told to read from a specific style, rather than from the
    // current one. Such a style therefore needs to reset its StyleReaders when it
    // finishes loading, even if it's not the current style. Readers that use the
    // current style should not be affected by it.
    QQStyleKitStyle currentStyle;
    QQStyleKitStyle explicitStyle;

    currentStyle.button()->setSpacing(3);
    explicitStyle.button()->setSpacing(6);

    /* The effective palettes and fonts are resolved into the style's own theme, so
     * they need to be resolved for an explicit style as well, even though that style
     * is not the current one. */
    QFont currentFont;
    currentFont.setPointSize(13);
    QFont explicitFont;
    explicitFont.setPointSize(26);
    currentStyle.button()->text()->setFont(currentFont);
    explicitStyle.button()->text()->setFont(explicitFont);

    QQStyleKit::qmlAttachedProperties()->setStyle(&currentStyle);
    currentStyle.componentComplete();
    QCOMPARE(QQStyleKitStyle::current(), &currentStyle);
    QVERIFY(currentStyle.loaded());

    QQStyleKitReader explicitReader;
    explicitReader.setExplicitStyle(&explicitStyle);
    explicitReader.setControlType(QQStyleKitReader::ControlType::Button);
    explicitReader.setCompleted(true);

    QQStyleKitReader currentReader;
    currentReader.setControlType(QQStyleKitReader::ControlType::Button);
    currentReader.setCompleted(true);
    QCOMPARE(currentReader.spacing(), 3);

    QSignalSpy explicitSpacingChangedSpy(&explicitReader, &QQStyleKitReader::spacingChanged);
    QSignalSpy currentSpacingChangedSpy(&currentReader, &QQStyleKitReader::spacingChanged);
    QVERIFY(explicitSpacingChangedSpy.isValid());
    QVERIFY(currentSpacingChangedSpy.isValid());

    explicitStyle.componentComplete();
    QVERIFY(explicitStyle.loaded());
    QCOMPARE(QQStyleKitStyle::current(), &currentStyle);
    QCOMPARE(explicitSpacingChangedSpy.count(), 1);
    QCOMPARE(currentSpacingChangedSpy.count(), 0);
    QCOMPARE(explicitReader.spacing(), 6);
    QCOMPARE(currentReader.spacing(), 3);
    QCOMPARE(explicitReader.text()->font().pointSize(), 26);
    QCOMPARE(currentReader.text()->font().pointSize(), 13);

    // Once the reader stops using the style explicitly, it should read from the
    // current style again, and the style should no longer reset any readers.
    explicitReader.setExplicitStyle(nullptr);
    QCOMPARE(explicitReader.spacing(), 3);
    explicitSpacingChangedSpy.clear();
    currentSpacingChangedSpy.clear();
}

void tst_StyleKit::dontLoadAStyleThatIsNeitherCurrentNorExplicit()
{
    // A style that is neither current, nor set explicitly on a StyleReader, has no
    // readers that read from it. So it should never reset any of them, neither when
    // it finishes loading, nor when a property in it is changed afterwards.
    QQStyleKit::qmlAttachedProperties()->setStyle(nullptr);
    QCOMPARE(QQStyleKitStyle::current(), nullptr);

    QQStyleKitStyle style;
    style.button()->setSpacing(3);

    QQStyleKitReader reader;
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy spacingChangedSpy(&reader, &QQStyleKitReader::spacingChanged);
    QVERIFY(spacingChangedSpy.isValid());

    style.componentComplete();
    QVERIFY(style.loaded());
    QCOMPARE(spacingChangedSpy.count(), 0);
    QCOMPARE(reader.spacing(), 0);

    style.button()->setSpacing(6);
    QCOMPARE(spacingChangedSpy.count(), 0);
    QCOMPARE(reader.spacing(), 0);
}

void tst_StyleKit::propagationStyleAndFallback()
{
    LOAD_STYLE(propagationStyleAndFallback.qml)
    QQStyleKitReader reader;
    reader.setExplicitStyle(style.data());
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    QCOMPARE(reader.background()->leftMargin(), 1);
    QCOMPARE(reader.leftPadding(), 2);
    QCOMPARE(reader.rightPadding(), 3);
    QCOMPARE(reader.topPadding(), 4);
    QCOMPARE(reader.bottomPadding(), 5);
    QCOMPARE(reader.spacing(), 6);

    reader.setControlType(QQStyleKitReader::ControlType::RadioButton);
    QCOMPARE(reader.background()->leftMargin(), 1);
    QCOMPARE(reader.leftPadding(), 2);
    QCOMPARE(reader.rightPadding(), 2);
    QCOMPARE(reader.topPadding(), 4);
    QCOMPARE(reader.bottomPadding(), 5);
    QCOMPARE(reader.spacing(), 5);

    reader.setControlType(QQStyleKitReader::ControlType::Slider);
    QCOMPARE(reader.background()->leftMargin(), 1);
    QCOMPARE(reader.leftPadding(), 1);
    QCOMPARE(reader.rightPadding(), 1);
    QCOMPARE(reader.topPadding(), 4);
    QCOMPARE(reader.bottomPadding(), 4);
    QCOMPARE(reader.spacing(), 4);
}

void tst_StyleKit::propagationThemeAndStyle()
{
    LOAD_STYLE(propagationThemeAndStyle.qml)
    QQStyleKitReader reader;
    reader.setExplicitStyle(style.data());
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    QCOMPARE(reader.background()->leftMargin(), 1);
    QCOMPARE(reader.leftPadding(), 2);
    QCOMPARE(reader.rightPadding(), 3);
    QCOMPARE(reader.topPadding(), 4);
    QCOMPARE(reader.bottomPadding(), 5);
    QCOMPARE(reader.spacing(), 6);

    reader.setControlType(QQStyleKitReader::ControlType::RadioButton);
    QCOMPARE(reader.background()->leftMargin(), 1);
    QCOMPARE(reader.leftPadding(), 2);
    QCOMPARE(reader.rightPadding(), 2);
    QCOMPARE(reader.topPadding(), 4);
    QCOMPARE(reader.bottomPadding(), 5);
    QCOMPARE(reader.spacing(), 5);

    reader.setControlType(QQStyleKitReader::ControlType::Slider);
    QCOMPARE(reader.background()->leftMargin(), 1);
    QCOMPARE(reader.leftPadding(), 1);
    QCOMPARE(reader.rightPadding(), 1);
    QCOMPARE(reader.topPadding(), 4);
    QCOMPARE(reader.bottomPadding(), 4);
    QCOMPARE(reader.spacing(), 4);
}

void tst_StyleKit::propagationThemeStyleFallbackStyle_data()
{
    // The levels (see propagationThemeStyleFallbackStyle.qml) that apply to each control type
    QTest::addColumn<QQStyleKitReader::ControlType>("controlType");
    QTest::addColumn<QList<int>>("levels");
    QTest::newRow("Button") << QQStyleKitReader::ControlType::Button << QList<int>{1, 2, 3, 4, 5, 6, 7, 8, 9};
    QTest::newRow("RadioButton") << QQStyleKitReader::ControlType::RadioButton << QList<int>{1, 2, 4, 5, 7, 8};
    QTest::newRow("Slider") << QQStyleKitReader::ControlType::Slider << QList<int>{1, 4, 7};
}

void tst_StyleKit::propagationThemeStyleFallbackStyle()
{
    // This test is bascially testing the same as propagationStyleAndFallback()
    // and propagationThemeAndStyle() combined, but with a more exhaustive set of
    // properties, and with a more complex hierarchy of theme, style, and fallback style.
    // It checks that every color and number property propagates correctly through
    // the theme, the style, and the fallback style, for different control types.
    // See propagationThemeStyleFallbackStyle.qml for how the values are constructed.
    QFETCH(QQStyleKitReader::ControlType, controlType);
    QFETCH(QList<int>, levels);

    // In the QML file, each property is assigned a value on every level from 1 up to
    // a property specific level, marked with a "// final assignment" comment. Above
    // that level the property is unset, so reading it should fall through to a lower
    // level. The helpers below take the level of the final assignment, together with
    // the property's id, and return the value we expect to read. E.g bottomPadding has
    // id 6, and its final assignment on level 6, so we check it with num(6, 6). For a
    // Button, we expect to read the value from level 6, which is 66. But for a
    // RadioButton, level 6 (button) doesn't apply, so we expect to read 65 from level 5
    // instead. And for a Slider, we expect to read 64 from level 4.

    // Returns the most specific level, up to and including finalAssignmentLevel,
    // that applies to the control type
    const auto level = [&levels](int finalAssignmentLevel) {
        int result = 0;
        for (int l : levels) {
            if (l <= finalAssignmentLevel)
                result = l;
        }
        return result;
    };
    const auto num = [&](int id, int finalAssignmentLevel) {
        return id * 10 + level(finalAssignmentLevel);
    };
    const auto frac = [&](int id, int finalAssignmentLevel) {
        return id / 1000.0 + level(finalAssignmentLevel) / 10000.0;
    };
    const auto color = [&](int colorId, int finalAssignmentLevel) {
        return QColor(colorId * 5, level(finalAssignmentLevel) * 25, (colorId * 37) % 256);
    };

    LOAD_STYLE(propagationThemeStyleFallbackStyle.qml)
    QQStyleKitReader reader;
    reader.setExplicitStyle(style.data());
    reader.setControlType(controlType);

    QCOMPARE(reader.spacing(), num(1, 1));
    QCOMPARE(reader.padding(), num(2, 2));
    QCOMPARE(reader.leftPadding(), num(3, 3));
    QCOMPARE(reader.rightPadding(), num(4, 4));
    QCOMPARE(reader.topPadding(), num(5, 5));
    QCOMPARE(reader.bottomPadding(), num(6, 6));

    {
        // background
        const QQStyleKitDelegateProperties *d = reader.background();
        QVERIFY(d);
        QCOMPARE(d->width(), num(7, 7));
        QCOMPARE(d->height(), num(8, 8));
        QCOMPARE(d->minimumWidth(), num(9, 9));
        QCOMPARE(d->minimumHeight(), num(10, 1));
        QCOMPARE(d->margins(), num(11, 2));
        QCOMPARE(d->leftMargin(), num(12, 3));
        QCOMPARE(d->rightMargin(), num(13, 4));
        QCOMPARE(d->topMargin(), num(14, 5));
        QCOMPARE(d->bottomMargin(), num(15, 6));
        QCOMPARE(d->radius(), num(16, 7));
        QCOMPARE(d->topLeftRadius(), num(17, 8));
        QCOMPARE(d->topRightRadius(), num(18, 9));
        QCOMPARE(d->bottomLeftRadius(), num(19, 7));
        QCOMPARE(d->bottomRightRadius(), num(20, 7));
        QCOMPARE(d->rotation(), num(21, 3));
        QCOMPARE(d->scale(), 1 + frac(22, 4));
        QCOMPARE(d->opacity(), frac(23, 5));
        QCOMPARE(d->color(), color(1, 6));
        QCOMPARE(d->border()->width(), num(25, 7));
        QCOMPARE(d->border()->color(), color(2, 8));
        QCOMPARE(d->shadow()->color(), color(3, 9));
        QCOMPARE(d->shadow()->opacity(), frac(28, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(29, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(30, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(31, 4));
        QCOMPARE(d->shadow()->blur(), num(32, 5));
        QCOMPARE(d->image()->color(), color(4, 6));
    }

    {
        // handle
        const QQStyleKitDelegateProperties *d = reader.handle();
        QVERIFY(d);
        QCOMPARE(d->width(), num(34, 7));
        QCOMPARE(d->height(), num(35, 8));
        QCOMPARE(d->minimumWidth(), num(36, 9));
        QCOMPARE(d->minimumHeight(), num(37, 1));
        QCOMPARE(d->margins(), num(38, 2));
        QCOMPARE(d->leftMargin(), num(39, 3));
        QCOMPARE(d->rightMargin(), num(40, 4));
        QCOMPARE(d->topMargin(), num(41, 5));
        QCOMPARE(d->bottomMargin(), num(42, 6));
        QCOMPARE(d->radius(), num(43, 7));
        QCOMPARE(d->topLeftRadius(), num(44, 8));
        QCOMPARE(d->topRightRadius(), num(45, 9));
        QCOMPARE(d->bottomLeftRadius(), num(46, 7));
        QCOMPARE(d->bottomRightRadius(), num(47, 7));
        QCOMPARE(d->rotation(), num(48, 3));
        QCOMPARE(d->scale(), 1 + frac(49, 4));
        QCOMPARE(d->opacity(), frac(50, 5));
        QCOMPARE(d->color(), color(5, 6));
        QCOMPARE(d->border()->width(), num(52, 7));
        QCOMPARE(d->border()->color(), color(6, 8));
        QCOMPARE(d->shadow()->color(), color(7, 9));
        QCOMPARE(d->shadow()->opacity(), frac(55, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(56, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(57, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(58, 4));
        QCOMPARE(d->shadow()->blur(), num(59, 5));
        QCOMPARE(d->image()->color(), color(8, 6));
    }

    {
        // handle.first
        const QQStyleKitDelegateProperties *d = reader.handle()->first();
        QVERIFY(d);
        QCOMPARE(d->width(), num(61, 7));
        QCOMPARE(d->height(), num(62, 8));
        QCOMPARE(d->minimumWidth(), num(63, 9));
        QCOMPARE(d->minimumHeight(), num(64, 1));
        QCOMPARE(d->margins(), num(65, 2));
        QCOMPARE(d->leftMargin(), num(66, 3));
        QCOMPARE(d->rightMargin(), num(67, 4));
        QCOMPARE(d->topMargin(), num(68, 5));
        QCOMPARE(d->bottomMargin(), num(69, 6));
        QCOMPARE(d->radius(), num(70, 7));
        QCOMPARE(d->topLeftRadius(), num(71, 8));
        QCOMPARE(d->topRightRadius(), num(72, 9));
        QCOMPARE(d->bottomLeftRadius(), num(73, 7));
        QCOMPARE(d->bottomRightRadius(), num(74, 7));
        QCOMPARE(d->rotation(), num(75, 3));
        QCOMPARE(d->scale(), 1 + frac(76, 4));
        QCOMPARE(d->opacity(), frac(77, 5));
        QCOMPARE(d->color(), color(9, 6));
        QCOMPARE(d->border()->width(), num(79, 7));
        QCOMPARE(d->border()->color(), color(10, 8));
        QCOMPARE(d->shadow()->color(), color(11, 9));
        QCOMPARE(d->shadow()->opacity(), frac(82, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(83, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(84, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(85, 4));
        QCOMPARE(d->shadow()->blur(), num(86, 5));
        QCOMPARE(d->image()->color(), color(12, 6));
    }

    {
        // handle.second
        const QQStyleKitDelegateProperties *d = reader.handle()->second();
        QVERIFY(d);
        QCOMPARE(d->width(), num(88, 7));
        QCOMPARE(d->height(), num(89, 8));
        QCOMPARE(d->minimumWidth(), num(90, 9));
        QCOMPARE(d->minimumHeight(), num(91, 1));
        QCOMPARE(d->margins(), num(92, 2));
        QCOMPARE(d->leftMargin(), num(93, 3));
        QCOMPARE(d->rightMargin(), num(94, 4));
        QCOMPARE(d->topMargin(), num(95, 5));
        QCOMPARE(d->bottomMargin(), num(96, 6));
        QCOMPARE(d->radius(), num(97, 7));
        QCOMPARE(d->topLeftRadius(), num(98, 8));
        QCOMPARE(d->topRightRadius(), num(99, 9));
        QCOMPARE(d->bottomLeftRadius(), num(100, 7));
        QCOMPARE(d->bottomRightRadius(), num(101, 7));
        QCOMPARE(d->rotation(), num(102, 3));
        QCOMPARE(d->scale(), 1 + frac(103, 4));
        QCOMPARE(d->opacity(), frac(104, 5));
        QCOMPARE(d->color(), color(13, 6));
        QCOMPARE(d->border()->width(), num(106, 7));
        QCOMPARE(d->border()->color(), color(14, 8));
        QCOMPARE(d->shadow()->color(), color(15, 9));
        QCOMPARE(d->shadow()->opacity(), frac(109, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(110, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(111, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(112, 4));
        QCOMPARE(d->shadow()->blur(), num(113, 5));
        QCOMPARE(d->image()->color(), color(16, 6));
    }

    {
        // indicator
        const QQStyleKitDelegateProperties *d = reader.indicator();
        QVERIFY(d);
        QCOMPARE(d->width(), num(115, 7));
        QCOMPARE(d->height(), num(116, 8));
        QCOMPARE(d->minimumWidth(), num(117, 9));
        QCOMPARE(d->minimumHeight(), num(118, 1));
        QCOMPARE(d->margins(), num(119, 2));
        QCOMPARE(d->leftMargin(), num(120, 3));
        QCOMPARE(d->rightMargin(), num(121, 4));
        QCOMPARE(d->topMargin(), num(122, 5));
        QCOMPARE(d->bottomMargin(), num(123, 6));
        QCOMPARE(d->radius(), num(124, 7));
        QCOMPARE(d->topLeftRadius(), num(125, 8));
        QCOMPARE(d->topRightRadius(), num(126, 9));
        QCOMPARE(d->bottomLeftRadius(), num(127, 7));
        QCOMPARE(d->bottomRightRadius(), num(128, 7));
        QCOMPARE(d->rotation(), num(129, 3));
        QCOMPARE(d->scale(), 1 + frac(130, 4));
        QCOMPARE(d->opacity(), frac(131, 5));
        QCOMPARE(d->color(), color(17, 6));
        QCOMPARE(d->border()->width(), num(133, 7));
        QCOMPARE(d->border()->color(), color(18, 8));
        QCOMPARE(d->shadow()->color(), color(19, 9));
        QCOMPARE(d->shadow()->opacity(), frac(136, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(137, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(138, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(139, 4));
        QCOMPARE(d->shadow()->blur(), num(140, 5));
        QCOMPARE(d->image()->color(), color(20, 6));
    }

    {
        // indicator.foreground
        const QQStyleKitDelegateProperties *d = reader.indicator()->foreground();
        QVERIFY(d);
        QCOMPARE(d->width(), num(142, 7));
        QCOMPARE(d->height(), num(143, 8));
        QCOMPARE(d->minimumWidth(), num(144, 9));
        QCOMPARE(d->minimumHeight(), num(145, 1));
        QCOMPARE(d->margins(), num(146, 2));
        QCOMPARE(d->leftMargin(), num(147, 3));
        QCOMPARE(d->rightMargin(), num(148, 4));
        QCOMPARE(d->topMargin(), num(149, 5));
        QCOMPARE(d->bottomMargin(), num(150, 6));
        QCOMPARE(d->radius(), num(151, 7));
        QCOMPARE(d->topLeftRadius(), num(152, 8));
        QCOMPARE(d->topRightRadius(), num(153, 9));
        QCOMPARE(d->bottomLeftRadius(), num(154, 7));
        QCOMPARE(d->bottomRightRadius(), num(155, 7));
        QCOMPARE(d->rotation(), num(156, 3));
        QCOMPARE(d->scale(), 1 + frac(157, 4));
        QCOMPARE(d->opacity(), frac(158, 5));
        QCOMPARE(d->color(), color(21, 6));
        QCOMPARE(d->border()->width(), num(160, 7));
        QCOMPARE(d->border()->color(), color(22, 8));
        QCOMPARE(d->shadow()->color(), color(23, 9));
        QCOMPARE(d->shadow()->opacity(), frac(163, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(164, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(165, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(166, 4));
        QCOMPARE(d->shadow()->blur(), num(167, 5));
        QCOMPARE(d->image()->color(), color(24, 6));
    }

    {
        // indicator.first
        const QQStyleKitDelegateProperties *d = reader.indicator()->first();
        QVERIFY(d);
        QCOMPARE(d->width(), num(169, 7));
        QCOMPARE(d->height(), num(170, 8));
        QCOMPARE(d->minimumWidth(), num(171, 9));
        QCOMPARE(d->minimumHeight(), num(172, 1));
        QCOMPARE(d->margins(), num(173, 2));
        QCOMPARE(d->leftMargin(), num(174, 3));
        QCOMPARE(d->rightMargin(), num(175, 4));
        QCOMPARE(d->topMargin(), num(176, 5));
        QCOMPARE(d->bottomMargin(), num(177, 6));
        QCOMPARE(d->radius(), num(178, 7));
        QCOMPARE(d->topLeftRadius(), num(179, 8));
        QCOMPARE(d->topRightRadius(), num(180, 9));
        QCOMPARE(d->bottomLeftRadius(), num(181, 7));
        QCOMPARE(d->bottomRightRadius(), num(182, 7));
        QCOMPARE(d->rotation(), num(183, 3));
        QCOMPARE(d->scale(), 1 + frac(184, 4));
        QCOMPARE(d->opacity(), frac(185, 5));
        QCOMPARE(d->color(), color(25, 6));
        QCOMPARE(d->border()->width(), num(187, 7));
        QCOMPARE(d->border()->color(), color(26, 8));
        QCOMPARE(d->shadow()->color(), color(27, 9));
        QCOMPARE(d->shadow()->opacity(), frac(190, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(191, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(192, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(193, 4));
        QCOMPARE(d->shadow()->blur(), num(194, 5));
        QCOMPARE(d->image()->color(), color(28, 6));
    }

    {
        // indicator.first.foreground
        const QQStyleKitDelegateProperties *d = reader.indicator()->first()->foreground();
        QVERIFY(d);
        QCOMPARE(d->width(), num(196, 7));
        QCOMPARE(d->height(), num(197, 8));
        QCOMPARE(d->minimumWidth(), num(198, 9));
        QCOMPARE(d->minimumHeight(), num(199, 1));
        QCOMPARE(d->margins(), num(200, 2));
        QCOMPARE(d->leftMargin(), num(201, 3));
        QCOMPARE(d->rightMargin(), num(202, 4));
        QCOMPARE(d->topMargin(), num(203, 5));
        QCOMPARE(d->bottomMargin(), num(204, 6));
        QCOMPARE(d->radius(), num(205, 7));
        QCOMPARE(d->topLeftRadius(), num(206, 8));
        QCOMPARE(d->topRightRadius(), num(207, 9));
        QCOMPARE(d->bottomLeftRadius(), num(208, 7));
        QCOMPARE(d->bottomRightRadius(), num(209, 7));
        QCOMPARE(d->rotation(), num(210, 3));
        QCOMPARE(d->scale(), 1 + frac(211, 4));
        QCOMPARE(d->opacity(), frac(212, 5));
        QCOMPARE(d->color(), color(29, 6));
        QCOMPARE(d->border()->width(), num(214, 7));
        QCOMPARE(d->border()->color(), color(30, 8));
        QCOMPARE(d->shadow()->color(), color(31, 9));
        QCOMPARE(d->shadow()->opacity(), frac(217, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(218, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(219, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(220, 4));
        QCOMPARE(d->shadow()->blur(), num(221, 5));
        QCOMPARE(d->image()->color(), color(32, 6));
    }

    {
        // indicator.second
        const QQStyleKitDelegateProperties *d = reader.indicator()->second();
        QVERIFY(d);
        QCOMPARE(d->width(), num(223, 7));
        QCOMPARE(d->height(), num(224, 8));
        QCOMPARE(d->minimumWidth(), num(225, 9));
        QCOMPARE(d->minimumHeight(), num(226, 1));
        QCOMPARE(d->margins(), num(227, 2));
        QCOMPARE(d->leftMargin(), num(228, 3));
        QCOMPARE(d->rightMargin(), num(229, 4));
        QCOMPARE(d->topMargin(), num(230, 5));
        QCOMPARE(d->bottomMargin(), num(231, 6));
        QCOMPARE(d->radius(), num(232, 7));
        QCOMPARE(d->topLeftRadius(), num(233, 8));
        QCOMPARE(d->topRightRadius(), num(234, 9));
        QCOMPARE(d->bottomLeftRadius(), num(235, 7));
        QCOMPARE(d->bottomRightRadius(), num(236, 7));
        QCOMPARE(d->rotation(), num(237, 3));
        QCOMPARE(d->scale(), 1 + frac(238, 4));
        QCOMPARE(d->opacity(), frac(239, 5));
        QCOMPARE(d->color(), color(33, 6));
        QCOMPARE(d->border()->width(), num(241, 7));
        QCOMPARE(d->border()->color(), color(34, 8));
        QCOMPARE(d->shadow()->color(), color(35, 9));
        QCOMPARE(d->shadow()->opacity(), frac(244, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(245, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(246, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(247, 4));
        QCOMPARE(d->shadow()->blur(), num(248, 5));
        QCOMPARE(d->image()->color(), color(36, 6));
    }

    {
        // indicator.second.foreground
        const QQStyleKitDelegateProperties *d = reader.indicator()->second()->foreground();
        QVERIFY(d);
        QCOMPARE(d->width(), num(250, 7));
        QCOMPARE(d->height(), num(251, 8));
        QCOMPARE(d->minimumWidth(), num(252, 9));
        QCOMPARE(d->minimumHeight(), num(253, 1));
        QCOMPARE(d->margins(), num(254, 2));
        QCOMPARE(d->leftMargin(), num(255, 3));
        QCOMPARE(d->rightMargin(), num(256, 4));
        QCOMPARE(d->topMargin(), num(257, 5));
        QCOMPARE(d->bottomMargin(), num(258, 6));
        QCOMPARE(d->radius(), num(259, 7));
        QCOMPARE(d->topLeftRadius(), num(260, 8));
        QCOMPARE(d->topRightRadius(), num(261, 9));
        QCOMPARE(d->bottomLeftRadius(), num(262, 7));
        QCOMPARE(d->bottomRightRadius(), num(263, 7));
        QCOMPARE(d->rotation(), num(264, 3));
        QCOMPARE(d->scale(), 1 + frac(265, 4));
        QCOMPARE(d->opacity(), frac(266, 5));
        QCOMPARE(d->color(), color(37, 6));
        QCOMPARE(d->border()->width(), num(268, 7));
        QCOMPARE(d->border()->color(), color(38, 8));
        QCOMPARE(d->shadow()->color(), color(39, 9));
        QCOMPARE(d->shadow()->opacity(), frac(271, 1));
        QCOMPARE(d->shadow()->scale(), 1 + frac(272, 2));
        QCOMPARE(d->shadow()->verticalOffset(), num(273, 3));
        QCOMPARE(d->shadow()->horizontalOffset(), num(274, 4));
        QCOMPARE(d->shadow()->blur(), num(275, 5));
        QCOMPARE(d->image()->color(), color(40, 6));
    }

    {
        // text
        const QQStyleKitTextProperties *d = reader.text();
        QVERIFY(d);
        QCOMPARE(d->color(), color(41, 7));
        QCOMPARE(d->font().pointSizeF(), num(278, 8));
        QCOMPARE(d->padding(), num(279, 9));
        QCOMPARE(d->leftPadding(), num(280, 9));
        QCOMPARE(d->rightPadding(), num(281, 9));
        QCOMPARE(d->topPadding(), num(282, 9));
        QCOMPARE(d->bottomPadding(), num(283, 9));
    }

    {
        // text.first
        const QQStyleKitTextProperties *d = reader.text()->first();
        QVERIFY(d);
        QCOMPARE(d->color(), color(42, 7));
        QCOMPARE(d->font().pointSizeF(), num(285, 8));
        QCOMPARE(d->padding(), num(286, 9));
        QCOMPARE(d->leftPadding(), num(287, 9));
        QCOMPARE(d->rightPadding(), num(288, 9));
        QCOMPARE(d->topPadding(), num(289, 9));
        QCOMPARE(d->bottomPadding(), num(290, 9));
    }

    {
        // text.second
        const QQStyleKitTextProperties *d = reader.text()->second();
        QVERIFY(d);
        QCOMPARE(d->color(), color(43, 7));
        QCOMPARE(d->font().pointSizeF(), num(292, 8));
        QCOMPARE(d->padding(), num(293, 9));
        QCOMPARE(d->leftPadding(), num(294, 9));
        QCOMPARE(d->rightPadding(), num(295, 9));
        QCOMPARE(d->topPadding(), num(296, 9));
        QCOMPARE(d->bottomPadding(), num(297, 9));
    }
}

void tst_StyleKit::controlProperties_data()
{
    QTest::addColumn<QQSK::State>("state");
    QTest::addColumn<int>("stateIndex");
    QTest::newRow("normal") << QQSK::State(QQSK::StateFlag::Normal) << 0;
    QTest::newRow("pressed") << QQSK::State(QQSK::StateFlag::Pressed) << 1;
    QTest::newRow("hovered") << QQSK::State(QQSK::StateFlag::Hovered) << 2;
    QTest::newRow("focused") << QQSK::State(QQSK::StateFlag::Focused) << 3;
    QTest::newRow("checked") << QQSK::State(QQSK::StateFlag::Checked) << 4;
    QTest::newRow("disabled") << QQSK::State(QQSK::StateFlag::Disabled) << 5;
    QTest::newRow("highlighted") << QQSK::State(QQSK::StateFlag::Highlighted) << 6;
    QTest::newRow("vertical") << QQSK::State(QQSK::StateFlag::Vertical) << 7;
    // Nest all states, except disabled. A disabled control
    // ignores pressed, hovered, highlighted and focused.
    QTest::newRow("nested") << QQSK::State(QQSK::StateFlag::Pressed
            | QQSK::StateFlag::Hovered
            | QQSK::StateFlag::Focused
            | QQSK::StateFlag::Checked
            | QQSK::StateFlag::Highlighted
            | QQSK::StateFlag::Vertical) << 8;
}

void tst_StyleKit::controlProperties()
{
    // Every property in the button (recursively) is assigned a unique value, both
    // in the normal state, in each individual control state, and in one nested
    // state. Check that we read back the same values. Since StyleKit gives each
    // property a unique key and stores their values in hash maps, using unique
    // property values in this test makes it more likely to detect key collisions.
    // The values in the style are constructed like this:
    // - numbers: stateIndex * 10000 + delegateIndex * 100 + propertyIndex
    // - scale and opacity: stateIndex * 0.1 + delegateIndex * 0.01 + propertyIndex * 0.001 (+ 1 for scale)
    // - colors: the green component is: colorIndex * 50 + 10 + stateIndex * 5, where
    //   colorIndex is 0-3 for color, border.color, shadow.color and image.color. The
    //   step of 5 per state keeps the offset below 50, so colors stay unique.
    // - alignment and fillMode: the table index is offset by stateIndex
    // - bools: are inverted for every odd stateIndex
    // - object names and image urls: are prefixed with the state name
    QFETCH(QQSK::State, state);
    QFETCH(int, stateIndex);
    LOAD_STYLE(controlProperties.qml)
    QQStyleKitReader reader;
    reader.setExplicitStyle(style.data());
    reader.setControlTypeAndState(QQStyleKitReader::ControlType::Button, state);

    QString prefix;
    if (stateIndex != 0)
        prefix = QString::fromLatin1(QTest::currentDataTag()) + u'.';

    const auto alignmentAt = [](int index) {
        // Must match the order used in data/controlProperties.qml
        static const Qt::Alignment alignments[] = {
            Qt::AlignLeft | Qt::AlignTop,
            Qt::AlignRight | Qt::AlignBottom,
            Qt::AlignHCenter | Qt::AlignVCenter,
            Qt::AlignJustify | Qt::AlignBaseline,
            Qt::AlignLeft | Qt::AlignBottom,
            Qt::AlignRight | Qt::AlignVCenter,
            Qt::AlignHCenter | Qt::AlignBaseline,
            Qt::AlignJustify | Qt::AlignTop,
            Qt::AlignLeft | Qt::AlignVCenter,
            Qt::AlignRight | Qt::AlignBaseline,
            Qt::AlignHCenter | Qt::AlignTop,
            Qt::AlignJustify | Qt::AlignBottom,
            Qt::AlignLeft | Qt::AlignBaseline,
            Qt::AlignRight | Qt::AlignTop,
            Qt::AlignHCenter | Qt::AlignBottom,
            Qt::AlignJustify | Qt::AlignVCenter,
        };
        return alignments[index % std::size(alignments)];
    };

    const auto fillModeAt = [](int index) {
        static const QQuickImage::FillMode fillModes[] = {
            QQuickImage::Stretch,
            QQuickImage::PreserveAspectFit,
            QQuickImage::PreserveAspectCrop,
            QQuickImage::Tile,
            QQuickImage::TileVertically,
            QQuickImage::TileHorizontally,
            QQuickImage::Pad,
        };
        return fillModes[index % std::size(fillModes)];
    };

    const int n = stateIndex * 10000;
    const qreal f = stateIndex * 0.1;
    const int c = stateIndex * 5;
    const bool flip = stateIndex % 2 == 1;

    QCOMPARE(reader.spacing(), n + 1);
    QCOMPARE(reader.padding(), n + 2);
    QCOMPARE(reader.leftPadding(), n + 3);
    QCOMPARE(reader.rightPadding(), n + 4);
    QCOMPARE(reader.topPadding(), n + 5);
    QCOMPARE(reader.bottomPadding(), n + 6);
    QCOMPARE(objectNameOf(reader.transition()), prefix + u"transition"_s);

    {
        // background
        const QQStyleKitDelegateProperties *d = reader.background();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 101);
        QCOMPARE(d->height(), n + 102);
        QCOMPARE(d->minimumWidth(), n + 103);
        QCOMPARE(d->minimumHeight(), n + 104);
        QCOMPARE(d->margins(), n + 105);
        QCOMPARE(d->leftMargin(), n + 106);
        QCOMPARE(d->rightMargin(), n + 107);
        QCOMPARE(d->topMargin(), n + 108);
        QCOMPARE(d->bottomMargin(), n + 109);
        QCOMPARE(d->radius(), n + 110);
        QCOMPARE(d->topLeftRadius(), n + 111);
        QCOMPARE(d->topRightRadius(), n + 112);
        QCOMPARE(d->bottomLeftRadius(), n + 113);
        QCOMPARE(d->bottomRightRadius(), n + 114);
        QCOMPARE(d->rotation(), n + 115);
        QCOMPARE(d->scale(), f + 1.013);
        QCOMPARE(d->opacity(), f + 0.011);
        QCOMPARE(d->color(), QColor(19, 10 + c, 37));
        QCOMPARE(d->alignment(), alignmentAt(0 + stateIndex));
        QCOMPARE(d->fillWidth(), flip);
        QCOMPARE(d->fillHeight(), !flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"background.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"background.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"background.delegate"_s);
        QCOMPARE(d->border()->width(), n + 116);
        QCOMPARE(d->border()->color(), QColor(19, 60 + c, 128));
        QCOMPARE(d->shadow()->color(), QColor(19, 110 + c, 219));
        QCOMPARE(d->shadow()->opacity(), f + 0.012);
        QCOMPARE(d->shadow()->scale(), f + 1.014);
        QCOMPARE(d->shadow()->verticalOffset(), n + 117);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 118);
        QCOMPARE(d->shadow()->blur(), n + 119);
        QCOMPARE(d->shadow()->visible(), !flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"background.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"background.png"_s));
        QCOMPARE(d->image()->color(), QColor(19, 160 + c, 54));
        QCOMPARE(d->image()->fillMode(), fillModeAt(0 + stateIndex));
    }

    {
        // handle
        const QQStyleKitDelegateProperties *d = reader.handle();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 201);
        QCOMPARE(d->height(), n + 202);
        QCOMPARE(d->minimumWidth(), n + 203);
        QCOMPARE(d->minimumHeight(), n + 204);
        QCOMPARE(d->margins(), n + 205);
        QCOMPARE(d->leftMargin(), n + 206);
        QCOMPARE(d->rightMargin(), n + 207);
        QCOMPARE(d->topMargin(), n + 208);
        QCOMPARE(d->bottomMargin(), n + 209);
        QCOMPARE(d->radius(), n + 210);
        QCOMPARE(d->topLeftRadius(), n + 211);
        QCOMPARE(d->topRightRadius(), n + 212);
        QCOMPARE(d->bottomLeftRadius(), n + 213);
        QCOMPARE(d->bottomRightRadius(), n + 214);
        QCOMPARE(d->rotation(), n + 215);
        QCOMPARE(d->scale(), f + 1.023);
        QCOMPARE(d->opacity(), f + 0.021);
        QCOMPARE(d->color(), QColor(38, 10 + c, 74));
        QCOMPARE(d->alignment(), alignmentAt(1 + stateIndex));
        QCOMPARE(d->fillWidth(), !flip);
        QCOMPARE(d->fillHeight(), flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"handle.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"handle.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"handle.delegate"_s);
        QCOMPARE(d->border()->width(), n + 216);
        QCOMPARE(d->border()->color(), QColor(38, 60 + c, 165));
        QCOMPARE(d->shadow()->color(), QColor(38, 110 + c, 0));
        QCOMPARE(d->shadow()->opacity(), f + 0.022);
        QCOMPARE(d->shadow()->scale(), f + 1.024);
        QCOMPARE(d->shadow()->verticalOffset(), n + 217);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 218);
        QCOMPARE(d->shadow()->blur(), n + 219);
        QCOMPARE(d->shadow()->visible(), flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"handle.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"handle.png"_s));
        QCOMPARE(d->image()->color(), QColor(38, 160 + c, 91));
        QCOMPARE(d->image()->fillMode(), fillModeAt(1 + stateIndex));
    }

    {
        // handle.first
        const QQStyleKitDelegateProperties *d = reader.handle()->first();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 301);
        QCOMPARE(d->height(), n + 302);
        QCOMPARE(d->minimumWidth(), n + 303);
        QCOMPARE(d->minimumHeight(), n + 304);
        QCOMPARE(d->margins(), n + 305);
        QCOMPARE(d->leftMargin(), n + 306);
        QCOMPARE(d->rightMargin(), n + 307);
        QCOMPARE(d->topMargin(), n + 308);
        QCOMPARE(d->bottomMargin(), n + 309);
        QCOMPARE(d->radius(), n + 310);
        QCOMPARE(d->topLeftRadius(), n + 311);
        QCOMPARE(d->topRightRadius(), n + 312);
        QCOMPARE(d->bottomLeftRadius(), n + 313);
        QCOMPARE(d->bottomRightRadius(), n + 314);
        QCOMPARE(d->rotation(), n + 315);
        QCOMPARE(d->scale(), f + 1.033);
        QCOMPARE(d->opacity(), f + 0.031);
        QCOMPARE(d->color(), QColor(57, 10 + c, 111));
        QCOMPARE(d->alignment(), alignmentAt(2 + stateIndex));
        QCOMPARE(d->fillWidth(), flip);
        QCOMPARE(d->fillHeight(), !flip);
        QCOMPARE(d->visible(), flip);
        QCOMPARE(d->clip(), !flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"handle.first.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"handle.first.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"handle.first.delegate"_s);
        QCOMPARE(d->border()->width(), n + 316);
        QCOMPARE(d->border()->color(), QColor(57, 60 + c, 202));
        QCOMPARE(d->shadow()->color(), QColor(57, 110 + c, 37));
        QCOMPARE(d->shadow()->opacity(), f + 0.032);
        QCOMPARE(d->shadow()->scale(), f + 1.034);
        QCOMPARE(d->shadow()->verticalOffset(), n + 317);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 318);
        QCOMPARE(d->shadow()->blur(), n + 319);
        QCOMPARE(d->shadow()->visible(), flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"handle.first.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"handle.first.png"_s));
        QCOMPARE(d->image()->color(), QColor(57, 160 + c, 128));
        QCOMPARE(d->image()->fillMode(), fillModeAt(2 + stateIndex));
    }

    {
        // handle.second
        const QQStyleKitDelegateProperties *d = reader.handle()->second();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 401);
        QCOMPARE(d->height(), n + 402);
        QCOMPARE(d->minimumWidth(), n + 403);
        QCOMPARE(d->minimumHeight(), n + 404);
        QCOMPARE(d->margins(), n + 405);
        QCOMPARE(d->leftMargin(), n + 406);
        QCOMPARE(d->rightMargin(), n + 407);
        QCOMPARE(d->topMargin(), n + 408);
        QCOMPARE(d->bottomMargin(), n + 409);
        QCOMPARE(d->radius(), n + 410);
        QCOMPARE(d->topLeftRadius(), n + 411);
        QCOMPARE(d->topRightRadius(), n + 412);
        QCOMPARE(d->bottomLeftRadius(), n + 413);
        QCOMPARE(d->bottomRightRadius(), n + 414);
        QCOMPARE(d->rotation(), n + 415);
        QCOMPARE(d->scale(), f + 1.043);
        QCOMPARE(d->opacity(), f + 0.041);
        QCOMPARE(d->color(), QColor(76, 10 + c, 148));
        QCOMPARE(d->alignment(), alignmentAt(3 + stateIndex));
        QCOMPARE(d->fillWidth(), !flip);
        QCOMPARE(d->fillHeight(), flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"handle.second.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"handle.second.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"handle.second.delegate"_s);
        QCOMPARE(d->border()->width(), n + 416);
        QCOMPARE(d->border()->color(), QColor(76, 60 + c, 239));
        QCOMPARE(d->shadow()->color(), QColor(76, 110 + c, 74));
        QCOMPARE(d->shadow()->opacity(), f + 0.042);
        QCOMPARE(d->shadow()->scale(), f + 1.044);
        QCOMPARE(d->shadow()->verticalOffset(), n + 417);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 418);
        QCOMPARE(d->shadow()->blur(), n + 419);
        QCOMPARE(d->shadow()->visible(), !flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"handle.second.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"handle.second.png"_s));
        QCOMPARE(d->image()->color(), QColor(76, 160 + c, 165));
        QCOMPARE(d->image()->fillMode(), fillModeAt(3 + stateIndex));
    }

    {
        // indicator
        const QQStyleKitDelegateProperties *d = reader.indicator();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 501);
        QCOMPARE(d->height(), n + 502);
        QCOMPARE(d->minimumWidth(), n + 503);
        QCOMPARE(d->minimumHeight(), n + 504);
        QCOMPARE(d->margins(), n + 505);
        QCOMPARE(d->leftMargin(), n + 506);
        QCOMPARE(d->rightMargin(), n + 507);
        QCOMPARE(d->topMargin(), n + 508);
        QCOMPARE(d->bottomMargin(), n + 509);
        QCOMPARE(d->radius(), n + 510);
        QCOMPARE(d->topLeftRadius(), n + 511);
        QCOMPARE(d->topRightRadius(), n + 512);
        QCOMPARE(d->bottomLeftRadius(), n + 513);
        QCOMPARE(d->bottomRightRadius(), n + 514);
        QCOMPARE(d->rotation(), n + 515);
        QCOMPARE(d->scale(), f + 1.053);
        QCOMPARE(d->opacity(), f + 0.051);
        QCOMPARE(d->color(), QColor(95, 10 + c, 185));
        QCOMPARE(d->alignment(), alignmentAt(4 + stateIndex));
        QCOMPARE(d->fillWidth(), flip);
        QCOMPARE(d->fillHeight(), !flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"indicator.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"indicator.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"indicator.delegate"_s);
        QCOMPARE(d->border()->width(), n + 516);
        QCOMPARE(d->border()->color(), QColor(95, 60 + c, 20));
        QCOMPARE(d->shadow()->color(), QColor(95, 110 + c, 111));
        QCOMPARE(d->shadow()->opacity(), f + 0.052);
        QCOMPARE(d->shadow()->scale(), f + 1.054);
        QCOMPARE(d->shadow()->verticalOffset(), n + 517);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 518);
        QCOMPARE(d->shadow()->blur(), n + 519);
        QCOMPARE(d->shadow()->visible(), !flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"indicator.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"indicator.png"_s));
        QCOMPARE(d->image()->color(), QColor(95, 160 + c, 202));
        QCOMPARE(d->image()->fillMode(), fillModeAt(4 + stateIndex));
    }

    {
        // indicator.foreground
        const QQStyleKitDelegateProperties *d = reader.indicator()->foreground();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 601);
        QCOMPARE(d->height(), n + 602);
        QCOMPARE(d->minimumWidth(), n + 603);
        QCOMPARE(d->minimumHeight(), n + 604);
        QCOMPARE(d->margins(), n + 605);
        QCOMPARE(d->leftMargin(), n + 606);
        QCOMPARE(d->rightMargin(), n + 607);
        QCOMPARE(d->topMargin(), n + 608);
        QCOMPARE(d->bottomMargin(), n + 609);
        QCOMPARE(d->radius(), n + 610);
        QCOMPARE(d->topLeftRadius(), n + 611);
        QCOMPARE(d->topRightRadius(), n + 612);
        QCOMPARE(d->bottomLeftRadius(), n + 613);
        QCOMPARE(d->bottomRightRadius(), n + 614);
        QCOMPARE(d->rotation(), n + 615);
        QCOMPARE(d->scale(), f + 1.063);
        QCOMPARE(d->opacity(), f + 0.061);
        QCOMPARE(d->color(), QColor(114, 10 + c, 222));
        QCOMPARE(d->alignment(), alignmentAt(5 + stateIndex));
        QCOMPARE(d->fillWidth(), !flip);
        QCOMPARE(d->fillHeight(), flip);
        QCOMPARE(d->visible(), flip);
        QCOMPARE(d->clip(), !flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"indicator.foreground.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"indicator.foreground.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"indicator.foreground.delegate"_s);
        QCOMPARE(d->border()->width(), n + 616);
        QCOMPARE(d->border()->color(), QColor(114, 60 + c, 57));
        QCOMPARE(d->shadow()->color(), QColor(114, 110 + c, 148));
        QCOMPARE(d->shadow()->opacity(), f + 0.062);
        QCOMPARE(d->shadow()->scale(), f + 1.064);
        QCOMPARE(d->shadow()->verticalOffset(), n + 617);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 618);
        QCOMPARE(d->shadow()->blur(), n + 619);
        QCOMPARE(d->shadow()->visible(), flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"indicator.foreground.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"indicator.foreground.png"_s));
        QCOMPARE(d->image()->color(), QColor(114, 160 + c, 239));
        QCOMPARE(d->image()->fillMode(), fillModeAt(5 + stateIndex));
    }

    {
        // indicator.first
        const QQStyleKitDelegateProperties *d = reader.indicator()->first();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 701);
        QCOMPARE(d->height(), n + 702);
        QCOMPARE(d->minimumWidth(), n + 703);
        QCOMPARE(d->minimumHeight(), n + 704);
        QCOMPARE(d->margins(), n + 705);
        QCOMPARE(d->leftMargin(), n + 706);
        QCOMPARE(d->rightMargin(), n + 707);
        QCOMPARE(d->topMargin(), n + 708);
        QCOMPARE(d->bottomMargin(), n + 709);
        QCOMPARE(d->radius(), n + 710);
        QCOMPARE(d->topLeftRadius(), n + 711);
        QCOMPARE(d->topRightRadius(), n + 712);
        QCOMPARE(d->bottomLeftRadius(), n + 713);
        QCOMPARE(d->bottomRightRadius(), n + 714);
        QCOMPARE(d->rotation(), n + 715);
        QCOMPARE(d->scale(), f + 1.073);
        QCOMPARE(d->opacity(), f + 0.071);
        QCOMPARE(d->color(), QColor(133, 10 + c, 3));
        QCOMPARE(d->alignment(), alignmentAt(6 + stateIndex));
        QCOMPARE(d->fillWidth(), flip);
        QCOMPARE(d->fillHeight(), !flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"indicator.first.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"indicator.first.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"indicator.first.delegate"_s);
        QCOMPARE(d->border()->width(), n + 716);
        QCOMPARE(d->border()->color(), QColor(133, 60 + c, 94));
        QCOMPARE(d->shadow()->color(), QColor(133, 110 + c, 185));
        QCOMPARE(d->shadow()->opacity(), f + 0.072);
        QCOMPARE(d->shadow()->scale(), f + 1.074);
        QCOMPARE(d->shadow()->verticalOffset(), n + 717);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 718);
        QCOMPARE(d->shadow()->blur(), n + 719);
        QCOMPARE(d->shadow()->visible(), flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"indicator.first.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"indicator.first.png"_s));
        QCOMPARE(d->image()->color(), QColor(133, 160 + c, 20));
        QCOMPARE(d->image()->fillMode(), fillModeAt(6 + stateIndex));
    }

    {
        // indicator.first.foreground
        const QQStyleKitDelegateProperties *d = reader.indicator()->first()->foreground();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 801);
        QCOMPARE(d->height(), n + 802);
        QCOMPARE(d->minimumWidth(), n + 803);
        QCOMPARE(d->minimumHeight(), n + 804);
        QCOMPARE(d->margins(), n + 805);
        QCOMPARE(d->leftMargin(), n + 806);
        QCOMPARE(d->rightMargin(), n + 807);
        QCOMPARE(d->topMargin(), n + 808);
        QCOMPARE(d->bottomMargin(), n + 809);
        QCOMPARE(d->radius(), n + 810);
        QCOMPARE(d->topLeftRadius(), n + 811);
        QCOMPARE(d->topRightRadius(), n + 812);
        QCOMPARE(d->bottomLeftRadius(), n + 813);
        QCOMPARE(d->bottomRightRadius(), n + 814);
        QCOMPARE(d->rotation(), n + 815);
        QCOMPARE(d->scale(), f + 1.083);
        QCOMPARE(d->opacity(), f + 0.081);
        QCOMPARE(d->color(), QColor(152, 10 + c, 40));
        QCOMPARE(d->alignment(), alignmentAt(7 + stateIndex));
        QCOMPARE(d->fillWidth(), !flip);
        QCOMPARE(d->fillHeight(), flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"indicator.first.foreground.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"indicator.first.foreground.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"indicator.first.foreground.delegate"_s);
        QCOMPARE(d->border()->width(), n + 816);
        QCOMPARE(d->border()->color(), QColor(152, 60 + c, 131));
        QCOMPARE(d->shadow()->color(), QColor(152, 110 + c, 222));
        QCOMPARE(d->shadow()->opacity(), f + 0.082);
        QCOMPARE(d->shadow()->scale(), f + 1.084);
        QCOMPARE(d->shadow()->verticalOffset(), n + 817);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 818);
        QCOMPARE(d->shadow()->blur(), n + 819);
        QCOMPARE(d->shadow()->visible(), !flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"indicator.first.foreground.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"indicator.first.foreground.png"_s));
        QCOMPARE(d->image()->color(), QColor(152, 160 + c, 57));
        QCOMPARE(d->image()->fillMode(), fillModeAt(7 + stateIndex));
    }

    {
        // indicator.second
        const QQStyleKitDelegateProperties *d = reader.indicator()->second();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 901);
        QCOMPARE(d->height(), n + 902);
        QCOMPARE(d->minimumWidth(), n + 903);
        QCOMPARE(d->minimumHeight(), n + 904);
        QCOMPARE(d->margins(), n + 905);
        QCOMPARE(d->leftMargin(), n + 906);
        QCOMPARE(d->rightMargin(), n + 907);
        QCOMPARE(d->topMargin(), n + 908);
        QCOMPARE(d->bottomMargin(), n + 909);
        QCOMPARE(d->radius(), n + 910);
        QCOMPARE(d->topLeftRadius(), n + 911);
        QCOMPARE(d->topRightRadius(), n + 912);
        QCOMPARE(d->bottomLeftRadius(), n + 913);
        QCOMPARE(d->bottomRightRadius(), n + 914);
        QCOMPARE(d->rotation(), n + 915);
        QCOMPARE(d->scale(), f + 1.093);
        QCOMPARE(d->opacity(), f + 0.091);
        QCOMPARE(d->color(), QColor(171, 10 + c, 77));
        QCOMPARE(d->alignment(), alignmentAt(8 + stateIndex));
        QCOMPARE(d->fillWidth(), flip);
        QCOMPARE(d->fillHeight(), !flip);
        QCOMPARE(d->visible(), flip);
        QCOMPARE(d->clip(), !flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"indicator.second.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"indicator.second.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"indicator.second.delegate"_s);
        QCOMPARE(d->border()->width(), n + 916);
        QCOMPARE(d->border()->color(), QColor(171, 60 + c, 168));
        QCOMPARE(d->shadow()->color(), QColor(171, 110 + c, 3));
        QCOMPARE(d->shadow()->opacity(), f + 0.092);
        QCOMPARE(d->shadow()->scale(), f + 1.094);
        QCOMPARE(d->shadow()->verticalOffset(), n + 917);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 918);
        QCOMPARE(d->shadow()->blur(), n + 919);
        QCOMPARE(d->shadow()->visible(), !flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"indicator.second.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"indicator.second.png"_s));
        QCOMPARE(d->image()->color(), QColor(171, 160 + c, 94));
        QCOMPARE(d->image()->fillMode(), fillModeAt(8 + stateIndex));
    }

    {
        // indicator.second.foreground
        const QQStyleKitDelegateProperties *d = reader.indicator()->second()->foreground();
        QVERIFY(d);
        QCOMPARE(d->width(), n + 1001);
        QCOMPARE(d->height(), n + 1002);
        QCOMPARE(d->minimumWidth(), n + 1003);
        QCOMPARE(d->minimumHeight(), n + 1004);
        QCOMPARE(d->margins(), n + 1005);
        QCOMPARE(d->leftMargin(), n + 1006);
        QCOMPARE(d->rightMargin(), n + 1007);
        QCOMPARE(d->topMargin(), n + 1008);
        QCOMPARE(d->bottomMargin(), n + 1009);
        QCOMPARE(d->radius(), n + 1010);
        QCOMPARE(d->topLeftRadius(), n + 1011);
        QCOMPARE(d->topRightRadius(), n + 1012);
        QCOMPARE(d->bottomLeftRadius(), n + 1013);
        QCOMPARE(d->bottomRightRadius(), n + 1014);
        QCOMPARE(d->rotation(), n + 1015);
        QCOMPARE(d->scale(), f + 1.103);
        QCOMPARE(d->opacity(), f + 0.101);
        QCOMPARE(d->color(), QColor(190, 10 + c, 114));
        QCOMPARE(d->alignment(), alignmentAt(9 + stateIndex));
        QCOMPARE(d->fillWidth(), !flip);
        QCOMPARE(d->fillHeight(), flip);
        QCOMPARE(d->visible(), !flip);
        QCOMPARE(d->clip(), flip);
        QCOMPARE(objectNameOf(d->gradient()), prefix + u"indicator.second.foreground.gradient"_s);
        QCOMPARE(objectNameOf(d->data()), prefix + u"indicator.second.foreground.data"_s);
        QCOMPARE(objectNameOfCreated(d->delegate()), prefix + u"indicator.second.foreground.delegate"_s);
        QCOMPARE(d->border()->width(), n + 1016);
        QCOMPARE(d->border()->color(), QColor(190, 60 + c, 205));
        QCOMPARE(d->shadow()->color(), QColor(190, 110 + c, 40));
        QCOMPARE(d->shadow()->opacity(), f + 0.102);
        QCOMPARE(d->shadow()->scale(), f + 1.104);
        QCOMPARE(d->shadow()->verticalOffset(), n + 1017);
        QCOMPARE(d->shadow()->horizontalOffset(), n + 1018);
        QCOMPARE(d->shadow()->blur(), n + 1019);
        QCOMPARE(d->shadow()->visible(), flip);
        QCOMPARE(objectNameOfCreated(d->shadow()->delegate()), prefix + u"indicator.second.foreground.shadow.delegate"_s);
        QCOMPARE(d->image()->source(), QUrl(prefix + u"indicator.second.foreground.png"_s));
        QCOMPARE(d->image()->color(), QColor(190, 160 + c, 131));
        QCOMPARE(d->image()->fillMode(), fillModeAt(9 + stateIndex));
    }

    {
        // text
        const QQStyleKitTextProperties *t = reader.text();
        QVERIFY(t);
        QCOMPARE(t->color(), QColor(209, 10 + c, 151));
        QCOMPARE(t->alignment(), alignmentAt(10 + stateIndex));
        QCOMPARE(t->font().bold(), flip);
        QCOMPARE(t->font().italic(), !flip);
        QCOMPARE(t->font().pointSizeF(), n + 1101);
        QCOMPARE(t->padding(), n + 1102);
        QCOMPARE(t->leftPadding(), n + 1103);
        QCOMPARE(t->rightPadding(), n + 1104);
        QCOMPARE(t->topPadding(), n + 1105);
        QCOMPARE(t->bottomPadding(), n + 1106);
    }

    {
        // text.first
        const QQStyleKitTextProperties *t = reader.text()->first();
        QVERIFY(t);
        QCOMPARE(t->color(), QColor(228, 10 + c, 188));
        QCOMPARE(t->alignment(), alignmentAt(11 + stateIndex));
        QCOMPARE(t->font().bold(), !flip);
        QCOMPARE(t->font().italic(), flip);
        QCOMPARE(t->font().pointSizeF(), n + 1201);
        QCOMPARE(t->padding(), n + 1202);
        QCOMPARE(t->leftPadding(), n + 1203);
        QCOMPARE(t->rightPadding(), n + 1204);
        QCOMPARE(t->topPadding(), n + 1205);
        QCOMPARE(t->bottomPadding(), n + 1206);
    }

    {
        // text.second
        const QQStyleKitTextProperties *t = reader.text()->second();
        QVERIFY(t);
        QCOMPARE(t->color(), QColor(247, 10 + c, 225));
        QCOMPARE(t->alignment(), alignmentAt(12 + stateIndex));
        QCOMPARE(t->font().bold(), flip);
        QCOMPARE(t->font().italic(), !flip);
        QCOMPARE(t->font().pointSizeF(), n + 1301);
        QCOMPARE(t->padding(), n + 1302);
        QCOMPARE(t->leftPadding(), n + 1303);
        QCOMPARE(t->rightPadding(), n + 1304);
        QCOMPARE(t->topPadding(), n + 1305);
        QCOMPARE(t->bottomPadding(), n + 1306);
    }
}

void tst_StyleKit::textFontPropagation()
{
    // A font is merged attribute by attribute along the propagation chain, instead
    // of being taken whole from the first level that sets one.
    LOAD_STYLE(textFont.qml)
    QQStyleKitReader reader;
    reader.setExplicitStyle(style.data());
    reader.setControlType(QQStyleKitReader::ControlType::Button);

    QFont font = reader.text()->font();
    QCOMPARE(font.family(), u"Inter"_s);
    QCOMPARE(font.pixelSize(), 13);
    QVERIFY(!font.bold());
    QVERIFY(font.resolveMask() & QFont::WeightResolved);
    QVERIFY(font.italic());
    QCOMPARE(font.letterSpacing(), 2);
    QCOMPARE(font.capitalization(), QFont::AllUppercase);

    // Sub types fall back to text
    font = reader.text()->first()->font();
    QCOMPARE(font.pixelSize(), 17);
    QCOMPARE(font.family(), u"Inter"_s);
    QVERIFY(font.italic());
    QCOMPARE(reader.text()->second()->font().pixelSize(), 13);

    // A state only adds the attributes it sets
    reader.setControlTypeAndState(QQStyleKitReader::ControlType::Button, QQSK::StateFlag::Hovered);
    font = reader.text()->font();
    QVERIFY(font.bold());
    QCOMPARE(font.family(), u"Inter"_s);
    QCOMPARE(font.pixelSize(), 13);

    // The more specific state wins
    reader.setControlTypeAndState(QQStyleKitReader::ControlType::Button,
                                  QQSK::StateFlag::Hovered | QQSK::StateFlag::Pressed);
    QVERIFY(!reader.text()->font().bold());

    // Only the levels that apply to the type contribute
    reader.setControlTypeAndState(QQStyleKitReader::ControlType::RadioButton, QQSK::StateFlag::Normal);
    font = reader.text()->font();
    QCOMPARE(font.pixelSize(), 11);
    QVERIFY(font.bold());
    QVERIFY(font.italic());
    QVERIFY(!(font.resolveMask() & QFont::LetterSpacingResolved));

    reader.setControlType(QQStyleKitReader::ControlType::Slider);
    font = reader.text()->font();
    QCOMPARE(font.pixelSize(), 11);
    QVERIFY(!font.italic());

    reader.setControlType(QQStyleKitReader::ControlType::CheckBox);
    QCOMPARE(reader.text()->font().pointSizeF(), 20);
}

void tst_StyleKit::textFontChanged()
{
    // Changing a font in the style notifies the relevant StyleReaders, also when only the
    // resolve mask changes.
    QQStyleKitStyle style;
    style.componentComplete();
    QVERIFY(style.loaded());

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy fontChangedSpy(reader.text(), &QQStyleKitTextProperties::fontChanged);

    QFont family;
    family.setFamily(u"Inter"_s);
    style.control()->text()->setFont(family);
    QCOMPARE(reader.text()->font().family(), u"Inter"_s);
    QCOMPARE(fontChangedSpy.count(), 1);

    // Same value and mask: no change
    style.control()->text()->setFont(family);
    QCOMPARE(fontChangedSpy.count(), 1);

    // Same values, but one more attribute set
    QFont notBold = family;
    notBold.setBold(false);
    QCOMPARE(notBold, family);
    style.control()->text()->setFont(notBold);
    QCOMPARE(fontChangedSpy.count(), 2);
    QVERIFY(style.control()->text()->font().resolveMask() & QFont::WeightResolved);
    QVERIFY(reader.text()->font().resolveMask() & QFont::WeightResolved);

    QFont bold;
    bold.setBold(true);
    style.button()->text()->setFont(bold);
    QVERIFY(reader.text()->font().bold());
    QCOMPARE(reader.text()->font().family(), u"Inter"_s);
    QCOMPARE(fontChangedSpy.count(), 3);

    // The style keeps only what was set on that level
    QCOMPARE(style.button()->text()->font().resolveMask(), uint(QFont::WeightResolved));
}

void tst_StyleKit::textFontWithControlFont()
{
    // StyleReader.font is the control's font. Attributes set on the control win over
    // text.font in the style, and the rest of the control's font fills the gaps.
    QQStyleKitStyle style;
    style.componentComplete();
    QVERIFY(style.loaded());

    QFont styleFont;
    styleFont.setFamily(u"Inter"_s);
    styleFont.setPixelSize(11);
    styleFont.setBold(true);
    style.control()->text()->setFont(styleFont);

    QQStyleKitReader reader;
    reader.setExplicitStyle(&style);
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);

    QSignalSpy readerFontChangedSpy(&reader, &QQStyleKitReader::fontChanged);
    QSignalSpy textFontChangedSpy(reader.text(), &QQStyleKitTextProperties::fontChanged);
    QSignalSpy firstFontChangedSpy(reader.text()->first(), &QQStyleKitTextProperties::fontChanged);

    // A control font with only inherited values, like italic here, has an empty mask
    QFont controlFont;
    controlFont.setItalic(true);
    controlFont.setResolveMask(0);
    controlFont.setPixelSize(20);
    reader.setFont(controlFont);
    QCOMPARE(readerFontChangedSpy.count(), 1);
    QCOMPARE(textFontChangedSpy.count(), 1);
    QCOMPARE(firstFontChangedSpy.count(), 1);

    QFont font = reader.text()->font();
    QCOMPARE(font.pixelSize(), 20);
    QCOMPARE(font.family(), u"Inter"_s);
    QVERIFY(font.bold());
    QVERIFY(font.italic());
    QVERIFY(!(font.resolveMask() & QFont::StyleResolved));
    QCOMPARE(reader.text()->first()->font().pixelSize(), 20);

    QCOMPARE(reader.global()->text()->font(), reader.text()->font());

    reader.setFont(controlFont);
    QCOMPARE(readerFontChangedSpy.count(), 1);
    QCOMPARE(textFontChangedSpy.count(), 1);

    reader.setFont(QFont());
    QCOMPARE(readerFontChangedSpy.count(), 2);
    QCOMPARE(reader.text()->font().pixelSize(), 11);
}

void tst_StyleKit::textFontStateChange()
{
    LOAD_STYLE(textFont.qml)
    QQStyleKitReader reader;
    reader.setExplicitStyle(style.data());
    reader.setControlType(QQStyleKitReader::ControlType::Button);
    reader.setCompleted(true);
    QVERIFY(!reader.text()->font().bold());

    QSignalSpy fontChangedSpy(reader.text(), &QQStyleKitTextProperties::fontChanged);
    reader.setHovered(true);
    QCOMPARE(fontChangedSpy.count(), 1);
    QVERIFY(reader.text()->font().bold());

    reader.setPressed(true);
    QCOMPARE(fontChangedSpy.count(), 2);
    QVERIFY(!reader.text()->font().bold());

    // Sub types still read their own font after a state change
    QCOMPARE(reader.text()->first()->font().pixelSize(), 17);
    QCOMPARE(reader.text()->second()->font().pixelSize(), 13);

    // A change in the style is picked up
    QFont font = style->button()->text()->font();
    font.setPixelSize(15);
    style->button()->text()->setFont(font);
    QCOMPARE(reader.text()->font().pixelSize(), 15);
}

QTEST_MAIN(tst_StyleKit)

#include "tst_stylekit.moc"
