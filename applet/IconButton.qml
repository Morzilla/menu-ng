/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

NavButton {
    id: button

    property string symbol
    property real size: 28
    property real glyph: 16
    property color ink: Look.ink

    implicitWidth: Look.px(size)
    implicitHeight: Look.px(size)
    corner: Look.px(size / 2)
    hint: text

    contentItem: Item {
        Glyph {
            anchors.centerIn: parent
            size: button.glyph
            symbol: button.symbol
            color: button.ink
        }
    }
}
