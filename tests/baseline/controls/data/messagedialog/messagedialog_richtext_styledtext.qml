import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

Item {
    width: 400
    height: 300

    MessageDialog {
        popupType: Popup.Item
        visible: true
        title: "<b>Bold</b> and <i>italic</i>"
        text: "<b>Bold</b> and <i>italic</i>"
        informativeText: "<b>Bold</b> and <i>italic</i>"
        textFormat: Text.StyledText
        buttons: MessageDialog.Ok
    }
}
