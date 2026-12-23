/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

Rectangle {
    border.width: 1
    border.color: Look.selectedEdge
    gradient: Gradient {
        orientation: Gradient.Horizontal
        GradientStop {
            position: 0
            color: Look.selectedFirst
        }
        GradientStop {
            position: 1
            color: Look.selectedSecond
        }
    }
}
