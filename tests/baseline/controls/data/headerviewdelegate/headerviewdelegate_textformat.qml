import QtQuick
import QtQuick.Controls

Item {
    width: 1500
    height: 400

    Column {
        x: 10
        y: 10
        spacing: 10

        HorizontalHeaderView {
            model: ["<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>"]
            delegate: HorizontalHeaderViewDelegate {
                textFormat: [undefined, Text.PlainText, Text.RichText, Text.StyledText, Text.AutoText, Text.MarkdownText][index]
            }
            width: contentWidth
            height: contentHeight
        }

        HorizontalHeaderView {
            model: ["1 < 2 and 3 > 2", "1 < 2 and 3 > 2", "1 < 2 and 3 > 2", "1 < 2 and 3 > 2", "1 < 2 and 3 > 2", "1 < 2 and 3 > 2"]
            delegate: HorizontalHeaderViewDelegate {
                textFormat: [undefined, Text.PlainText, Text.RichText, Text.StyledText, Text.AutoText, Text.MarkdownText][index]
            }
            width: contentWidth
            height: contentHeight
        }

        HorizontalHeaderView {
            model: ["**Bold** and *italic*", "**Bold** and *italic*", "**Bold** and *italic*", "**Bold** and *italic*", "**Bold** and *italic*", "**Bold** and *italic*"]
            delegate: HorizontalHeaderViewDelegate {
                textFormat: [undefined, Text.PlainText, Text.RichText, Text.StyledText, Text.AutoText, Text.MarkdownText][index]
            }
            width: contentWidth
            height: contentHeight
        }

        VerticalHeaderView {
            model: ["<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>", "<b>Bold</b> and <i>italic</i>"]
            delegate: VerticalHeaderViewDelegate {
                textFormat: [undefined, Text.PlainText, Text.RichText, Text.StyledText, Text.AutoText, Text.MarkdownText][index]
            }
            width: contentWidth
            height: contentHeight
        }
    }
}
