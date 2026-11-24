import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    MenuItem {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    MenuItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    MenuItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    MenuItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    MenuItem {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    MenuItem {
        text: "1 < 2 and 3 > 2"
    }

    MenuItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    MenuItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    MenuItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    MenuItem {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    MenuItem {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
