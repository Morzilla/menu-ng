/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

Item {
    width: parent?.width ?? 0
    height: Look.px(13)

    Rectangle {
        x: Look.px(9)
        y: Look.px(6)
        width: parent.width - 2 * x
        height: 1
        color: Look.line
    }
}
