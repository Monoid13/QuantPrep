import QtQuick

// A page's backdrop: the theme background with a soft tonal glow at the top, which the app bar shares.
Rectangle {
    color: Theme.background

    Rectangle {
        width: parent.width
        height: Math.min(Theme.glowHeight, parent.height * 0.5)
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.backgroundTop }
            GradientStop { position: 1; color: Theme.background }
        }
    }
}
