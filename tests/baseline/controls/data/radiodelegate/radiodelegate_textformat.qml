import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    RadioDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    RadioDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    RadioDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    RadioDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    RadioDelegate {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    RadioDelegate {
        text: "1 < 2 and 3 > 2"
    }

    RadioDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    RadioDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    RadioDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    RadioDelegate {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    RadioDelegate {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
