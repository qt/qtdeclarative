import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    DelayButton {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    DelayButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    DelayButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    DelayButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    DelayButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    DelayButton {
        text: "1 < 2 and 3 > 2"
    }

    DelayButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    DelayButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    DelayButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    DelayButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    DelayButton {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
