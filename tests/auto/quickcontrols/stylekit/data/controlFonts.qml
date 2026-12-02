import QtQuick
import Qt.labs.StyleKit

Item {
    width: 400
    height: 500

    property alias plainButton: plainButton
    property alias instanceButton: instanceButton
    property alias paneButton: paneButton
    property alias textField: textField

    StyleKit.style: Style {
        themeName: "Light"
        control.text.font.family: "Inter"
        control.text.font.pixelSize: 11
        button.hovered.text.font.bold: true
        pane.text.font.bold: true
        textField.text.font.pixelSize: 15
    }

    Button {
        id: plainButton
        text: "plain"
        hoverEnabled: true
    }

    Button {
        id: instanceButton
        y: 60
        text: "instance"
        font.pixelSize: 40
    }

    Pane {
        y: 160
        font.pixelSize: 30
        font.italic: true

        Button {
            id: paneButton
            text: "in pane"
        }
    }

    TextField {
        id: textField
        y: 300
    }
}
