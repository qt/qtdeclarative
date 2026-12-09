import QtQuick
import QtQuick.Controls

// The text format applies to all the items in the popup, so there is one
// ComboBox with an open popup for each format.
Grid {
    columns: 3
    spacing: 10
    padding: 10

    component Cell: Item {
        width: 280
        height: 250
    }

    component TextFormatComboBox: ComboBox {
        width: 280
        textRole: "text"
        popup.visible: true
        model: [
            { text: "<b>Bold</b> and <i>italic</i>" },
            { text: "1 < 2 and 3 > 2" },
            { text: "**Bold** and *italic*" }
        ]
    }

    Cell {
        TextFormatComboBox {
        }
    }

    Cell {
        TextFormatComboBox {
            textFormat: Text.PlainText
        }
    }

    Cell {
        TextFormatComboBox {
            textFormat: Text.RichText
        }
    }

    Cell {
        TextFormatComboBox {
            textFormat: Text.StyledText
        }
    }

    Cell {
        TextFormatComboBox {
            textFormat: Text.AutoText
        }
    }

    Cell {
        TextFormatComboBox {
            textFormat: Text.MarkdownText
        }
    }
}
