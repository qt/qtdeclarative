// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtWidgets/qapplication.h>
#include <QtWidgets/qboxlayout.h>
#include <QtWidgets/qgroupbox.h>
#include <QtWidgets/qlineedit.h>
#include <QtWidgets/qpushbutton.h>

#include <QStyleKitStyle>

#include <qtest.h>

using namespace Qt::StringLiterals;

class tst_QStyleKitStyle : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void widgetFonts();
};

void tst_QStyleKitStyle::initTestCase()
{
    QApplication::setStyle(new QStyleKitStyle(u":/FontStyle.qml"_s));
}

void tst_QStyleKitStyle::widgetFonts()
{
    /* A font set on a widget wins over the style, attribute by attribute. The style
     * wins over a font inherited from a parent, and is not inherited by children. */
    QWidget window;
    auto *layout = new QVBoxLayout(&window);

    auto *plainButton = new QPushButton(u"plain"_s);
    layout->addWidget(plainButton);

    auto *instanceButton = new QPushButton(u"instance"_s);
    QFont instanceFont = instanceButton->font();
    instanceFont.setPixelSize(40);
    instanceButton->setFont(instanceFont);
    layout->addWidget(instanceButton);

    auto *groupBox = new QGroupBox(u"group"_s);
    QFont boxFont = groupBox->font();
    boxFont.setPixelSize(30);
    boxFont.setItalic(true);
    groupBox->setFont(boxFont);
    auto *boxButton = new QPushButton(u"in group"_s, groupBox);
    layout->addWidget(groupBox);

    auto *lineEdit = new QLineEdit;
    layout->addWidget(lineEdit);

    window.ensurePolished();
    for (QWidget *child : window.findChildren<QWidget *>())
        child->ensurePolished();

    QFont font = plainButton->font();
    QCOMPARE(font.family(), u"Inter"_s);
    QCOMPARE(font.pixelSize(), 11);
    QVERIFY(!font.bold());

    font = instanceButton->font();
    QCOMPARE(font.pixelSize(), 40);
    QCOMPARE(font.family(), u"Inter"_s);

    font = boxButton->font();
    QCOMPARE(font.pixelSize(), 11);
    QVERIFY(font.italic());
    QVERIFY(!font.bold());

    font = lineEdit->font();
    QCOMPARE(font.pixelSize(), 15);
    QCOMPARE(font.family(), u"Inter"_s);

    // A font set after polishing wins, and the style font stays
    QFont bold = plainButton->font();
    bold.setBold(true);
    plainButton->setFont(bold);
    QVERIFY(plainButton->font().bold());
    QCOMPARE(plainButton->font().family(), u"Inter"_s);
}

QTEST_MAIN(tst_QStyleKitStyle)

#include "tst_qstylekitstyle.moc"
