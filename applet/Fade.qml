/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The edges of a list melt into the glass: a strip of a colour would show, there is no plain ground behind it.
// Use: layer.enabled: fade.wanted; layer.effect: MultiEffect { maskEnabled: true; maskSource: fade; ... }

import QtQuick

Item {
    id: fade

    property real above: 0
    property real below: 0
    // Nothing at all is shown up to here (under a title that stays)
    property real cut: 0
    // (the renderer without a graphics card draws no effects, and would draw nothing)
    readonly property bool wanted: (above > 0 || below > 0 || cut > 0) && GraphicsInfo.api !== GraphicsInfo.Software

    visible: false
    layer.enabled: wanted

    Rectangle {
        y: fade.cut
        width: parent.width
        height: Math.max(0, parent.height - fade.cut)
        gradient: Gradient {
            GradientStop {
                position: 0
                color: fade.above > 0 ? "transparent" : "white"
            }
            GradientStop {
                position: Math.min(0.49, fade.above / Math.max(1, fade.height - fade.cut))
                color: "white"
            }
            GradientStop {
                position: Math.max(0.5, 1 - fade.below / Math.max(1, fade.height - fade.cut))
                color: "white"
            }
            GradientStop {
                position: 1
                color: fade.below > 0 ? "transparent" : "white"
            }
        }
    }
}
