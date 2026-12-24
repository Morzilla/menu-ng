/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The light along the upper edge of a tray or a tile, gone where the corners begin.

import QtQuick

Rectangle {
    property real corner: parent.radius

    x: corner * 0.6
    width: parent.width - 2 * x
    height: 1
    gradient: Gradient {
        orientation: Gradient.Horizontal
        GradientStop {
            position: 0
            color: Qt.alpha(Look.lip, 0)
        }
        GradientStop {
            position: 0.12
            color: Look.lip
        }
        GradientStop {
            position: 0.88
            color: Look.lip
        }
        GradientStop {
            position: 1
            color: Qt.alpha(Look.lip, 0)
        }
    }
}
