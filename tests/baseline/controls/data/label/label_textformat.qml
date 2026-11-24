import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    Label {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    Label {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    Label {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    Label {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    Label {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    Label {
        text: "1 < 2 and 3 > 2"
    }

    Label {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    Label {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    Label {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    Label {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    Label {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
