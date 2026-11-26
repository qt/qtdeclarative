import QtQuick
import Qt.labs.StyleKit

/*
    Used as a fallback style for another style. 'spacing' is only assigned in the
    themes, so that it can be used to detect that a theme change in a fallback style
    reaches the readers of the styles that fall back to it.
*/
Style {
    themeName: "Light"

    light: Theme {
        button {
            spacing: 11
        }
    }

    dark: Theme {
        button {
            spacing: 22
        }
    }
}
