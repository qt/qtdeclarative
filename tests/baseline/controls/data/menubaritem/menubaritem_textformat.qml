import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    MenuBarItem {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    MenuBarItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    MenuBarItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    MenuBarItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    MenuBarItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    MenuBarItem {
        text: "1 < 2 and 3 > 2"
    }

    MenuBarItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    MenuBarItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    MenuBarItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    MenuBarItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    MenuBarItem {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
