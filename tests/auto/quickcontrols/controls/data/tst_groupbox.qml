// Copyright (C) 2017 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick
import QtTest
import QtQuick.Controls

TestCase {
    id: testCase
    width: 400
    height: 400
    visible: true
    when: windowShown
    name: "GroupBox"

    Component {
        id: groupBox
        GroupBox { }
    }

    Component {
        id: oneChildBox
        GroupBox {
            Item {
                implicitWidth: 100
                implicitHeight: 30
            }
        }
    }

    Component {
        id: twoChildrenBox
        GroupBox {
            Item {
                implicitWidth: 100
                implicitHeight: 30
            }
            Item {
                implicitWidth: 200
                implicitHeight: 60
            }
        }
    }

    Component {
        id: contentBox
        GroupBox {
            contentItem: Item {
                implicitWidth: 100
                implicitHeight: 30
            }
        }
    }

    Component {
        id: signalSpy
        SignalSpy { }
    }

    // Some styles (such as macOS) wrap the title text in an Item.
    function titleText(control) {
        let label = control.label
        if (!label || label.textFormat !== undefined)
            return label
        for (let i = 0; i < label.children.length; ++i) {
            if (label.children[i].textFormat !== undefined)
                return label.children[i]
        }
        return null
    }

    function init() {
        failOnWarning(/.?/)
    }

    function test_empty() {
        let control = createTemporaryObject(groupBox, testCase)
        verify(control)

        verify(control.contentItem)
        compare(control.contentWidth, 0)
        compare(control.contentHeight, 0)
        compare(control.implicitContentWidth, 0)
        compare(control.implicitContentHeight, 0)
    }

    function test_oneChild() {
        let control = createTemporaryObject(oneChildBox, testCase)
        verify(control)

        compare(control.contentWidth, 100)
        compare(control.contentHeight, 30)
        compare(control.implicitContentWidth, 100)
        compare(control.implicitContentHeight, 30)
        verify(control.implicitWidth > 100)
        verify(control.implicitHeight > 30)
    }

    function test_twoChildren() {
        let control = createTemporaryObject(twoChildrenBox, testCase)
        verify(control)

        compare(control.contentWidth, 0)
        compare(control.contentHeight, 0)
        compare(control.implicitContentWidth, 0)
        compare(control.implicitContentHeight, 0)
        verify(control.implicitWidth > 0)
        verify(control.implicitHeight > 0)
    }

    function test_contentItem() {
        let control = createTemporaryObject(contentBox, testCase)
        verify(control)

        compare(control.contentWidth, 100)
        compare(control.contentHeight, 30)
        compare(control.implicitContentWidth, 100)
        compare(control.implicitContentHeight, 30)
        verify(control.implicitWidth > 100)
        verify(control.implicitHeight > 30)
    }

    function test_titleFormat_data() {
        return [
            { tag: "AutoText", titleFormat: Text.AutoText },
            { tag: "PlainText", titleFormat: Text.PlainText },
            { tag: "RichText", titleFormat: Text.RichText },
            { tag: "StyledText", titleFormat: Text.StyledText },
            { tag: "MarkdownText", titleFormat: Text.MarkdownText }
        ]
    }

    function test_titleFormat(data) {
        let control = createTemporaryObject(groupBox, testCase, { title: "Title" })
        verify(control)
        compare(control.titleFormat, Text.AutoText)

        let label = titleText(control)
        verify(label)
        compare(label.textFormat, Text.AutoText)

        let spy = createTemporaryObject(signalSpy, testCase, { target: control, signalName: "titleFormatChanged" })
        verify(spy.valid)

        const expectedChanges = data.titleFormat === Text.AutoText ? 0 : 1
        control.titleFormat = data.titleFormat
        compare(control.titleFormat, data.titleFormat)
        compare(label.textFormat, data.titleFormat)
        compare(spy.count, expectedChanges)

        control.titleFormat = data.titleFormat
        compare(spy.count, expectedChanges)

        control.titleFormat = undefined
        compare(control.titleFormat, Text.AutoText)
        compare(label.textFormat, Text.AutoText)
        compare(spy.count, expectedChanges * 2)
    }

    function test_titleFormatAffectsLabel() {
        let control = createTemporaryObject(groupBox, testCase,
            { title: "<b>bold</b>", titleFormat: Text.RichText })
        verify(control)

        let label = titleText(control)
        verify(label)
        compare(label.textFormat, Text.RichText)
        const richTextWidth = label.implicitWidth

        // The tags should now be displayed, making the text wider.
        control.titleFormat = Text.PlainText
        compare(label.textFormat, Text.PlainText)
        verify(label.implicitWidth > richTextWidth)
    }
}
