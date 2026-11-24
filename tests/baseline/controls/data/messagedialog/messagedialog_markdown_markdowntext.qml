import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

Item {
    width: 400
    height: 300

    MessageDialog {
        popupType: Popup.Item
        visible: true
        title: "**Bold** and *italic*"
        text: "**Bold** and *italic*"
        informativeText: "**Bold** and *italic*"
        textFormat: Text.MarkdownText
        buttons: MessageDialog.Ok
    }
}
