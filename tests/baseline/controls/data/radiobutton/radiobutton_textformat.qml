import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    RadioButton {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    RadioButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    RadioButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    RadioButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    RadioButton {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    RadioButton {
        text: "1 < 2 and 3 > 2"
    }

    RadioButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    RadioButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    RadioButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    RadioButton {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    RadioButton {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
