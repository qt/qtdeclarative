import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    CheckBox {
        text: "<b>Bold</b> and <i>italic</i>"
    }

    CheckBox {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.PlainText
    }

    CheckBox {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.RichText
    }

    CheckBox {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
    }

    CheckBox {
        text: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.AutoText
    }

    CheckBox {
        text: "1 < 2 and 3 > 2"
    }

    CheckBox {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.PlainText
    }

    CheckBox {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.RichText
    }

    CheckBox {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
    }

    CheckBox {
        text: "1 < 2 and 3 > 2"
        textFormat: Text.AutoText
    }

    CheckBox {
        text: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
    }
}
