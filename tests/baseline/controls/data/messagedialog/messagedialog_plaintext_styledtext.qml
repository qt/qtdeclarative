import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

Item {
    width: 400
    height: 300

    MessageDialog {
        popupType: Popup.Item
        visible: true
        title: "1 < 2 and 3 > 2"
        text: "1 < 2 and 3 > 2"
        informativeText: "1 < 2 and 3 > 2"
        textFormat: Text.StyledText
        buttons: MessageDialog.Ok
    }
}
