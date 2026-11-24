import QtQuick
import QtQuick.Controls

Item {
    width: 300
    height: 170

    ToolTip {
        x: 10
        y: 10
        visible: true
        text: "<b>Bold</b> and <i>italic</i>"
    }

    ToolTip {
        x: 10
        y: 60
        visible: true
        text: "1 < 2 and 3 > 2"
    }

    ToolTip {
        x: 10
        y: 110
        visible: true
        text: "**Bold** and *italic*"
    }
}
