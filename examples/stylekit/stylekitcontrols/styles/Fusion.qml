// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

import QtQuick
import Qt.labs.StyleKit

Style {
    id: fusionStyle

    component OverlayData : QtObject {
        property color overlayColor
    }

    component BackgroundDelegate: StyledItem {
        id: backgroundDelegate
        width: parent.width
        height: parent.height

        readonly property color backgroundColor: backgroundDelegate.delegateStyle.data
                                                 ? backgroundDelegate.delegateStyle.data.overlayColor : "transparent"
        property int radius: 2

        Rectangle {
            anchors.fill: parent
            color: backgroundDelegate.backgroundColor
            gradient: Gradient {
                GradientStop { position: 0.0; color: backgroundDelegate.backgroundColor }
                GradientStop { position: 1.0; color: Color.lighter(backgroundDelegate.backgroundColor, 1.05) }
            }
            radius: backgroundDelegate.radius
            border.color: "#121111"
        }

        Rectangle {
            x: 1; y: 1
            width: parent.width - 2
            height: parent.height - 2
            color: "transparent"
            radius: backgroundDelegate.radius
            border.color: "#424040"
        }
    }

    component HandleDelegate: StyledItem {
        id: handleDelegate
        property int radius: 2

        width: parent.width
        height: parent.height

        Rectangle {
            anchors.fill: parent
            color: handleDelegate.delegateStyle.color
            gradient: Gradient {
                GradientStop { position: 0.0; color: handleDelegate.delegateStyle.color }
                GradientStop { position: 1.0; color: Color.lighter(handleDelegate.delegateStyle.color, 1.05) }
            }
            border.width: 1
            border.color: "transparent"
            radius: handleDelegate.radius
        }

        Rectangle {
            width: parent.width
            height: parent.height
            radius: handleDelegate.radius
            color: "transparent"
            border.color: "#121111"

            Rectangle {
                x: 1; y: 1
                anchors.centerIn: parent
                width: parent.width - 2
                height: parent.height - 2
                border.color: "#424040"
                color: "transparent"
                radius: handleDelegate.radius
            }
        }
    }

    Gradient {
        id: indicatorGradient
        GradientStop { position: 0.0; color: Color.lighter("darkgray", 1.25) }
        GradientStop { position: 1.0; color: Color.lighter("darkgray", 1.4) }
    }

    Gradient {
        id: lightForegroundGradient
        GradientStop { position: 0.0; color: Color.transparent("white", 0.2) }
        GradientStop { position: 1.0; color: Color.transparent("white", 0.8) }
    }

    Gradient {
        id: darkForegroundGradient
        GradientStop { position: 0.0; color: Color.transparent("black", 0.2) }
        GradientStop { position: 1.0; color: Color.transparent("white", 0.1) }
    }

    control {
        leftPadding: 10
        rightPadding: 10

        background.border.width: 1
        handle {
            width: 13
            height: 13
            radius: 2
        }

        indicator {
            width: 15
            height: 15
            radius: 2
        }
    }

    abstractButton {
        background {
            width: 80
            height: 24
        }
    }

    comboBox {
        background {
            width: 120
            height: 24
        }
    }

    delayButton {
        indicator {
            height: 2
            border.width: 0
            bottomMargin: -2
            foreground.margins: 0
        }
    }

    dial {
        background {
            width: 100
            height: 100
            radius: 255
        }
        handle.radius: 255
    }

    menu {
        background.width: 200
    }

    menuBar {
        padding: 1
        background.height: 20
    }

    menuBarItem {
        background {
            height: 20
            width: 20
            border.width: 0
        }
    }

    menuItem {
        background {
            height: 20
            border.width: 0
        }
    }

    menuSeparator {
        padding: 5

        background {
            width: 188
            height: 1
            border.width: 0
        }
        indicator {
            width: 188
            height: 1
            border.width: 0
            foreground.visible: false
        }
    }

    radioButton {
        indicator {
            radius: width / 2
            foreground.margins: 4
        }
    }

    roundButton {
        background.radius: 255
    }

    switchControl {
        indicator {
            width: 40
            height: 16
            foreground.radius: 1
        }
        handle {
            radius: 0
            width: 20
            height: 16
        }
    }

    scrollBar {
        background.visible: false
        padding: 2
        indicator {
            width: 7
            height: 7
        }
    }

    scrollIndicator {
        padding: 2
        indicator {
            width: 7
            height: 7
        }
    }

    slider {
        indicator {
            width: 140
            height: 5
            foreground {
                margins: 0
                border.width: 1
            }
        }
        vertical {
            background {
                width: 5
                height: 140
            }
            indicator {
                width: 5
                height: 140
            }
        }
    }

    spinBox {
        background {
            width: 120
            height: 24
        }
    }

    textField {
        background {
            width: 120
            height: 24
        }
    }

    popup {
        padding: 1
    }

    itemDelegate {
        background.border.width: 0
    }

    light: Theme {
        applicationWindow {
            background.color: "white"
        }

        control {
            background {
                color: Color.lighter("whitesmoke", 1.03)
                border.color: "darkgray"
            }

            handle {
                color: "white"
            }

            indicator {
                color: "white"
            }

            pressed {
                indicator.color: "lightgray"
                handle.color: Color.lighter("lightgray", 1.15)
            }
        }

        abstractButton {
            checked {
                background.color: Color.lighter("lightgray", 1.05)
                hovered.background.color: Color.lighter("lightgray", 1.1)
            }
            pressed.background.color: Color.lighter("lightgray", 1.1)
            disabled {
                background {
                    color: "white"
                    border.color: Color.darker("lightgray", 1.2)
                    opacity: 0.5
                }
                text.color: "lightgray"
            }
        }

        delayButton {
            indicator.color: "lightgray"
        }

        flatButton {
            hovered.background.visible: true
            checked.background.visible: true
        }

        comboBox {
            indicator.color: "transparent"
            pressed.background.color: Color.lighter("lightgray", 1.1)
        }

        menuBarItem {
            hovered.background.color: palette.accent
        }

        menuItem {
            hovered.background.color: palette.accent
        }

        menuSeparator {
            background.color: "transparent"
            indicator.color: Color.lighter("darkgray", 1.1)
        }

        scrollBar {
            indicator {
                foreground.color: Color.darker("lightgray", 1.05)
                border.color: Color.darker("lightgray", 1.05)
            }
        }

        switchControl {
            indicator {
                color: Color.lighter("darkgray", 1.05)
                border.color: Color.lighter("darkgray", 1.05)
                gradient: indicatorGradient
            }
            checked {
                indicator {
                    border.color: palette.accent
                    foreground {
                        color: palette.accent
                        gradient: lightForegroundGradient
                    }
                }
            }
        }

        slider {
            indicator {
                color: Color.lighter("darkgray", 1.05)
                border.color: Color.lighter("darkgray", 1.05)
                gradient: indicatorGradient

                foreground {
                    border.color: palette.accent
                    color: palette.accent
                    gradient: lightForegroundGradient
                }
            }
        }

        textField {
            focused {
                background.border.color: palette.accent
            }
        }

        spinBox {
            focused {
                background.border.color: palette.accent
            }
        }

        itemDelegate {
            hovered.background.color: palette.accent
        }
    }

    dark: Theme {
        applicationWindow {
            background.color: "#1e1e1e"
        }

        control {
            text.color: "#fafafa"

            background {
                color: "#1e1e1e"
                border.color: "#121111"
            }

            indicator {
                color: "#1e1e1e"
                border.color: "#121111"
            }
        }

        abstractButton {
            background.delegate: BackgroundDelegate {}

            background.data: OverlayData {
                overlayColor: "#262525"
            }

            hovered.background.data: OverlayData {
                overlayColor: Color.lighter("#262525", 1.15)
            }

            pressed.background.data: OverlayData {
                overlayColor: Color.lighter("#1e1e1e", 1.15)
            }

            checked {
                background.data: OverlayData {
                    overlayColor: "#1e1e1e"
                }

                background {
                    color: "#1e1e1e"
                    gradient: null
                }

                hovered.background.data: OverlayData {
                    overlayColor: Color.lighter("#1e1e1e", 1.1)
                }
            }

            disabled {
                background {
                    color: "#363636"
                    opacity: 0.5
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Color.transparent("white", 0.03) }
                        GradientStop { position: 1.0; color: Color.transparent("black", 0.1) }
                    }
                }
                text.color: "#666666"
            }
        }

        delayButton {
            indicator.color: "#666666"
        }

        flatButton {
            checked.background.visible: true
        }

        checkBox {
            pressed.indicator.color: "#363333"
        }

        comboBox {
            background.delegate: BackgroundDelegate {}
            background.data: OverlayData {
                overlayColor: "#262525"
            }

            hovered.background.data: OverlayData {
                overlayColor: Color.lighter("#262525", 1.15)
            }

            pressed.background.data: OverlayData {
                overlayColor: "#1e1e1e"
            }
            indicator.color: "transparent"
        }

        menuBarItem {
            hovered.background.color: palette.accent
        }

        menuItem {
            hovered.background.color: palette.accent
        }

        menuSeparator {
            background.color: "transparent"
            indicator.color: Color.lighter("#2E2B2B", 1.1)
        }

        radioButton {
            indicator {
                color: "#2E2B2B"
                border.color: "#121111"
            }
            pressed.indicator.color: "#363333"
        }

        roundButton {
            background.delegate: BackgroundDelegate { radius: height / 2 }
        }

        scrollBar {
            indicator {
                foreground.color: Color.lighter("#121111", 1.5)
                border.color: Color.lighter("#121111", 1.5)
            }
        }

        scrollIndicator {
            indicator {
                foreground.color: Color.lighter("#121111", 1.5)
                border.color: Color.lighter("#121111", 1.5)
            }
        }

        switchControl {
            handle {
                color: "#2E2B2B"
                delegate: HandleDelegate { radius: 0 }
            }

            checked {
                indicator {
                    border.color: palette.accent
                    color: palette.accent
                    gradient: darkForegroundGradient
                    foreground.visible: false
                }
            }

            hovered.handle.color: Color.lighter("#2E2B2B", 1.1)
            pressed.handle.color: Color.lighter("#1e1e1e", 1.15)
        }

        slider {
            handle {
                color: "#2E2B2B"
                delegate: HandleDelegate {}
            }

            indicator {
                foreground {
                    border.color: palette.accent
                    color: palette.accent
                    gradient: darkForegroundGradient
                }
            }

            hovered.handle.color: Color.lighter("#2E2B2B", 1.1)
            pressed.handle.color: Color.lighter("#1e1e1e", 1.15)
        }

        spinBox {
            background.delegate: BackgroundDelegate {}
            background.data: OverlayData {
                overlayColor: "#262525"
            }

            hovered.background.data: OverlayData {
                overlayColor: Color.lighter("#262525", 1.15)
            }

            pressed.background.data: OverlayData {
                overlayColor: "#1e1e1e"
            }
            indicator.color: "transparent"
        }

        textField {
            background.color: Color.lighter("#121111", 1.2)
            focused {
                background.border.color: palette.accent
            }
        }

        itemDelegate {
            hovered.background.color: palette.accent
        }
    }
}
