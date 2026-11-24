import QtQuick
import QtQuick.Controls

Item {
    width: 300
    height: 600

    SearchField {
        x: 10
        y: 10
        width: 280
        textRole: "text"
        textFormatRole: "format"
        popup.visible: true
        suggestionModel: [
            { text: "<b>Bold</b> and <i>italic</i>" },
            { text: "<b>Bold</b> and <i>italic</i>", format: Text.PlainText },
            { text: "<b>Bold</b> and <i>italic</i>", format: Text.RichText },
            { text: "<b>Bold</b> and <i>italic</i>", format: Text.StyledText },
            { text: "<b>Bold</b> and <i>italic</i>", format: Text.AutoText },
            { text: "1 < 2 and 3 > 2" },
            { text: "1 < 2 and 3 > 2", format: Text.PlainText },
            { text: "1 < 2 and 3 > 2", format: Text.RichText },
            { text: "1 < 2 and 3 > 2", format: Text.StyledText },
            { text: "1 < 2 and 3 > 2", format: Text.AutoText },
            { text: "**Bold** and *italic*", format: Text.MarkdownText }
        ]
    }
}
