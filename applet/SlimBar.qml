/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Templates as T

T.ScrollBar {
    id: bar

    implicitWidth: Look.px(5)
    Accessible.ignored: true
    minimumSize: 0.08
    policy: size < 1 ? T.ScrollBar.AlwaysOn : T.ScrollBar.AlwaysOff

    background: Rectangle {
        visible: bar.size < 1
        radius: width / 2
        color: Look.line
    }
    contentItem: Rectangle {
        visible: bar.size < 1
        implicitWidth: Look.px(5)
        radius: width / 2
        color: Look.soft
        opacity: bar.pressed ? 1 : bar.hovered ? 0.9 : 0.7
    }
}
