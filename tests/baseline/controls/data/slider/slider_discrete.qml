import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    spacing: 4
    width: 200

    // Handle on the first tick
    Slider {
        from: 0
        to: 5
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: 0
        Layout.fillWidth: true
    }

    // Handle on a middle tick
    Slider {
        from: 0
        to: 5
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: 2
        Layout.fillWidth: true
    }

    // Handle on the last tick
    Slider {
        from: 0
        to: 5
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: 5
        Layout.fillWidth: true
    }

    Slider {
        orientation: Qt.Vertical
        from: 0
        to: 4
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: 1
        Layout.preferredHeight: 120
        Layout.alignment: Qt.AlignHCenter
    }

    // Empty range with a step size
    Slider {
        from: 3
        to: 3
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: 3
        Layout.fillWidth: true
    }
}
