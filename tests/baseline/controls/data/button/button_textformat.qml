import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    Button {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    Button {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    Button {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    Button {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    Button {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    Button {
        text: "1 < 2 and 3 > 2"
    }

    Button {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    Button {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    Button {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    Button {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    Button {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
