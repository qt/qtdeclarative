import QtQuick
import Qt.labs.StyleKit

/*
    A Style that keeps the default fallback style (assigned by Style), but reads
    the fallbackStyle property from a binding that is evaluated during creation,
    before the style (and its deferred fallback style) has been completed.
*/
Style {
    id: style
    themeName: "Light"

    readonly property int fallbackChainLength: {
        let length = 0
        for (let s = style; s; s = s.fallbackStyle)
            ++length
        return length
    }
}
