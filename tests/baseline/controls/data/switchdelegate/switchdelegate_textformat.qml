import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    SwitchDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    SwitchDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    SwitchDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    SwitchDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    SwitchDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    SwitchDelegate {
        text: "1 < 2 and 3 > 2"
    }

    SwitchDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    SwitchDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    SwitchDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    SwitchDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    SwitchDelegate {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
