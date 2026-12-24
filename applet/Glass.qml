/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A tray of glass on the glass of the menu: what belongs together lies on it.

import QtQuick

Rectangle {
    radius: Look.px(24)
    border.width: 1
    border.color: Look.rim
    gradient: Gradient {
        GradientStop {
            position: 0
            color: Look.trayTop
        }
        GradientStop {
            position: 1
            color: Look.trayFoot
        }
    }

    Shine {}
}
