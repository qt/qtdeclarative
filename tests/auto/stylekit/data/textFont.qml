import QtQuick
import Qt.labs.StyleKit

Style {
    // Force light theme to be used, so that the test is not dependent on the system theme
    themeName: "Light"

    fonts.button: Qt.font({ pixelSize: 9, underline: true })

    control {
        text.font.family: "Inter"
        text.font.pixelSize: 11
        text.font.bold: true
    }

    abstractButton {
        text.font.italic: true
    }

    button {
        text.font.pixelSize: 13
        // Setting an attribute to its default value must still override the base types
        text.font.bold: false
        text.first.font.pixelSize: 17
        hovered.text.font.bold: true
        pressed.text.bold: false
    }

    checkBox {
        text.pointSize: 20
    }

    light: Theme {
        button.text.font.letterSpacing: 2
    }

    fallbackStyle: Style {
        control {
            text.font.capitalization: Font.AllUppercase
            text.font.pixelSize: 99
        }
    }
}
