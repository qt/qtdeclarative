import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    ToolButton {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    ToolButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    ToolButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    ToolButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    ToolButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    ToolButton {
        text: "1 < 2 and 3 > 2"
    }

    ToolButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    ToolButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    ToolButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    ToolButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    ToolButton {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
