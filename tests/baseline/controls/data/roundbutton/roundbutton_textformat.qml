import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    RoundButton {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    RoundButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    RoundButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    RoundButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    RoundButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    RoundButton {
        text: "1 < 2 and 3 > 2"
    }

    RoundButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    RoundButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    RoundButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    RoundButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    RoundButton {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
