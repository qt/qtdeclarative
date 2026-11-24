import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    ItemDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    ItemDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    ItemDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    ItemDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    ItemDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    ItemDelegate {
        text: "1 < 2 and 3 > 2"
    }

    ItemDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    ItemDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    ItemDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    ItemDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    ItemDelegate {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
