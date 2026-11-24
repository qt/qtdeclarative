import QtQuick

Item {
    width: 320
    height: 480

    Grid {
        anchors.fill: parent
        anchors.margins: 10
        columns: 2
        columnSpacing: 10
        rowSpacing: 10

        Text {
            textFormat: Text.PlainText
            text: "unset"
        }
        Text {
            text: "<b>Bold</b> and <i>italic</i>"
        }
        Text {
            textFormat: Text.PlainText
            text: "PlainText"
        }
        Text {
            text: "<b>Bold</b> and <i>italic</i>"
            textFormat: Text.PlainText
        }
        Text {
            textFormat: Text.PlainText
            text: "RichText"
        }
        Text {
            text: "<b>Bold</b> and <i>italic</i>"
            textFormat: Text.RichText
        }
        Text {
            textFormat: Text.PlainText
            text: "StyledText"
        }
        Text {
            text: "<b>Bold</b> and <i>italic</i>"
            textFormat: Text.StyledText
        }
        Text {
            textFormat: Text.PlainText
            text: "AutoText"
        }
        Text {
            text: "<b>Bold</b> and <i>italic</i>"
            textFormat: Text.AutoText
        }
        Text {
            textFormat: Text.PlainText
            text: "unset"
        }
        Text {
            text: "1 < 2 &amp; 3 > 2"
        }
        Text {
            textFormat: Text.PlainText
            text: "PlainText"
        }
        Text {
            text: "1 < 2 &amp; 3 > 2"
            textFormat: Text.PlainText
        }
        Text {
            textFormat: Text.PlainText
            text: "RichText"
        }
        Text {
            text: "1 < 2 &amp; 3 > 2"
            textFormat: Text.RichText
        }
        Text {
            textFormat: Text.PlainText
            text: "StyledText"
        }
        Text {
            text: "1 < 2 &amp; 3 > 2"
            textFormat: Text.StyledText
        }
        Text {
            textFormat: Text.PlainText
            text: "AutoText"
        }
        Text {
            text: "1 < 2 &amp; 3 > 2"
            textFormat: Text.AutoText
        }
        Text {
            textFormat: Text.PlainText
            text: "MarkdownText"
        }
        Text {
            text: "**Bold** and *italic*"
            textFormat: Text.MarkdownText
        }
    }
}
