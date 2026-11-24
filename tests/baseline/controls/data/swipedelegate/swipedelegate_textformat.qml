import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    SwipeDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    SwipeDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    SwipeDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    SwipeDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    SwipeDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    SwipeDelegate {
        text: "1 < 2 and 3 > 2"
    }

    SwipeDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    SwipeDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    SwipeDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    SwipeDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    SwipeDelegate {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
