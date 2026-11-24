import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    TabButton {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    TabButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    TabButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    TabButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    TabButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    TabButton {
        text: "1 < 2 and 3 > 2"
    }

    TabButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    TabButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    TabButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    TabButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    TabButton {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
