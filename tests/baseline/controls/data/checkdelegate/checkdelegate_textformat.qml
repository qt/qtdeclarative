import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    CheckDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    CheckDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    CheckDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    CheckDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    CheckDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    CheckDelegate {
        text: "1 < 2 and 3 > 2"
    }

    CheckDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    CheckDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    CheckDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    CheckDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    CheckDelegate {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
