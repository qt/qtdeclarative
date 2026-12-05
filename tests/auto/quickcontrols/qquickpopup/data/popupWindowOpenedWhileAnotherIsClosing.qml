// Copyright (C) 2026 Davey Hughes <davidralphhughes@gmail.com>
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick
import QtQuick.Controls

Window {
    width: 400
    height: 400

    property alias fixedDurationPopup: fixedDurationPopup
    property alias undefinedDurationPopup: undefinedDurationPopup
    property alias opensPopupOnAboutToHide: opensPopupOnAboutToHide
    property alias opensPopupOnAboutToHideWhileEntering: opensPopupOnAboutToHideWhileEntering
    property alias openingPopup: openingPopup

    component WindowPopup: Popup {
        popupType: Popup.Window
        x: 10
        y: 10
        width: 100
        height: 100
    }

    WindowPopup {
        id: fixedDurationPopup
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 10000 }
        }
    }

    WindowPopup {
        id: undefinedDurationPopup
        exit: Transition {
            SmoothedAnimation { property: "opacity"; to: 0; velocity: 0.1 }
        }
    }

    WindowPopup {
        id: opensPopupOnAboutToHide
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 100 }
        }
        onAboutToHide: openingPopup.open()
    }

    WindowPopup {
        id: opensPopupOnAboutToHideWhileEntering
        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 10000 }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 100 }
        }
        onAboutToHide: openingPopup.open()
    }

    WindowPopup {
        id: openingPopup
        x: 200
    }
}
