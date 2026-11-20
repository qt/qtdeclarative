import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    spacing: 4
    width: 200

    RangeSlider {
        from: 0
        to: 5
        stepSize: 1
        first.value: 0
        second.value: 5
        Layout.fillWidth: true
    }

    RangeSlider {
        from: 0
        to: 5
        stepSize: 1
        first.value: 1
        second.value: 3
        Layout.fillWidth: true
    }

    RangeSlider {
        orientation: Qt.Vertical
        from: 0
        to: 4
        stepSize: 1
        first.value: 1
        second.value: 3
        Layout.preferredHeight: 120
        Layout.alignment: Qt.AlignHCenter
    }

    // Empty range with a step size
    RangeSlider {
        from: 3
        to: 3
        stepSize: 1
        first.value: 3
        second.value: 3
        Layout.fillWidth: true
    }

    // Unequal top and right insets
    RangeSlider {
        topInset: 8
        bottomInset: 8
        first.value: 0.25
        second.value: 0.75
        Layout.fillWidth: true
    }
}
