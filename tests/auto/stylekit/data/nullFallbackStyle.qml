import QtQuick
import Qt.labs.StyleKit

/*
    A Style that overrides the default fallback style (assigned by Style) with null.
    'spacing' is assigned in the style, and 'topPadding' in the theme. 'bottomPadding'
    is left unassigned, so that it can be used to detect if a value is read from the
    default fallback style, which assigns a padding to all controls.
*/
Style {
    id: style
    themeName: "Light"
    fallbackStyle: null

    // Evaluated during creation, and re-evaluated whenever the fallback chain changes
    readonly property int fallbackChainLength: {
        let length = 0
        for (let s = style; s; s = s.fallbackStyle)
            ++length
        return length
    }

    button {
        spacing: 3
    }

    light: Theme {
        button {
            topPadding: 4
        }
    }
}
