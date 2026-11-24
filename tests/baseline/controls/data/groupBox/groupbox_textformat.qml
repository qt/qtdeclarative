import QtQuick
import QtQuick.Controls

import "../shared"

FlowPane {
    GroupBox {
        title: "<b>Bold</b> and <i>italic</i>"
        width: 220
    }

    GroupBox {
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.PlainText
        width: 220
    }

    GroupBox {
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.RichText
        width: 220
    }

    GroupBox {
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.StyledText
        width: 220
    }

    GroupBox {
        title: "<b>Bold</b> and <i>italic</i>"
        titleFormat: Text.AutoText
        width: 220
    }

    GroupBox {
        title: "1 < 2 and 3 > 2"
        width: 220
    }

    GroupBox {
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.PlainText
        width: 220
    }

    GroupBox {
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.RichText
        width: 220
    }

    GroupBox {
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.StyledText
        width: 220
    }

    GroupBox {
        title: "1 < 2 and 3 > 2"
        titleFormat: Text.AutoText
        width: 220
    }

    GroupBox {
        title: "**Bold** and *italic*"
        titleFormat: Text.MarkdownText
        width: 220
    }
}
