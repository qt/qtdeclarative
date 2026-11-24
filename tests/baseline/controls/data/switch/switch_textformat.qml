import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    Switch {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    Switch {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    Switch {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    Switch {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    Switch {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    Switch {
        text: "1 < 2 and 3 > 2"
    }

    Switch {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    Switch {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    Switch {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    Switch {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    Switch {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
