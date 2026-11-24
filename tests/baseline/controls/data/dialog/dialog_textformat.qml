import QtQuick
import QtQuick.Controls

Item {
    width: 710
    height: 380

    Dialog {
        x: 10
        y: 10
        width: 220
        height: 80
        visible: true
        title: "<b>Bold</b> and <i>italic</i>"
    }

    Dialog {
        x: 240
        y: 10
        width: 220
        height: 80
        visible: true
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.PlainText
    }

    Dialog {
        x: 470
        y: 10
        width: 220
        height: 80
        visible: true
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.RichText
    }

    Dialog {
        x: 10
        y: 100
        width: 220
        height: 80
        visible: true
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.StyledText
    }

    Dialog {
        x: 240
        y: 100
        width: 220
        height: 80
        visible: true
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.AutoText
    }

    Dialog {
        x: 470
        y: 100
        width: 220
        height: 80
        visible: true
        title: "1 < 2 and 3 > 2"
    }

    Dialog {
        x: 10
        y: 190
        width: 220
        height: 80
        visible: true
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.PlainText
    }

    Dialog {
        x: 240
        y: 190
        width: 220
        height: 80
        visible: true
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.RichText
    }

    Dialog {
        x: 470
        y: 190
        width: 220
        height: 80
        visible: true
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.StyledText
    }

    Dialog {
        x: 10
        y: 280
        width: 220
        height: 80
        visible: true
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.AutoText
    }

    Dialog {
        x: 240
        y: 280
        width: 220
        height: 80
        visible: true
        title: "**Bold** and *italic*"
        titleFormat: Text.MarkdownText
    }
}
