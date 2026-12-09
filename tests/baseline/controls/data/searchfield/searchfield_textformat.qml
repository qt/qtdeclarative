import QtQuick
import QtQuick.Controls

// The text format applies to all the suggestions in the popup, so there is one
// SearchField with an open popup for each format.
Grid {
    columns: 3
    spacing: 10
    padding: 10

    component Cell: Item {
        width: 280
        height: 250
    }

    component TextFormatSearchField: SearchField {
        width: 280
        textRole: "text"
        // The iOS style has no popup for SearchField
        Component.onCompleted: popup?.open()
        suggestionModel: [
            { text: "<b>Bold</b> and <i>italic</i>" },
            { text: "1 < 2 and 3 > 2" },
            { text: "**Bold** and *italic*" }
        ]
    }

    Cell {
        TextFormatSearchField {
        }
    }

    Cell {
        TextFormatSearchField {
            textFormat: Text.PlainText
        }
    }

    Cell {
        TextFormatSearchField {
            textFormat: Text.RichText
        }
    }

    Cell {
        TextFormatSearchField {
            textFormat: Text.StyledText
        }
    }

    Cell {
        TextFormatSearchField {
            textFormat: Text.AutoText
        }
    }

    Cell {
        TextFormatSearchField {
            textFormat: Text.MarkdownText
        }
    }
}
