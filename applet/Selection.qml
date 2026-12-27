/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

Rectangle {
    id: selection

    // The keyboard is on it
    property bool edged: false

    property color from: Look.chosen
    property color to: Look.chosenEnd

    gradient: Gradient {
        orientation: Gradient.Horizontal
        GradientStop {
            position: 0
            color: selection.from
        }
        GradientStop {
            position: 1
            color: selection.to
        }
    }
    border.width: edged ? Math.max(1, Look.px(1.5)) : 1
    border.color: edged ? Look.chosenEdge : Look.chosenRim
}
