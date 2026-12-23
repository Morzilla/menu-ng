/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

NavButton {
    id: link

    property string symbol
    property string tailSymbol

    implicitHeight: Look.px(26)
    implicitWidth: Math.ceil(row.implicitWidth) + leftPadding + rightPadding
    corner: Look.px(13)
    leftPadding: Look.px(8)
    rightPadding: Look.px(8)

    contentItem: RowLayout {
        id: row
        spacing: Look.px(5)

        Glyph {
            visible: link.symbol.length > 0
            symbol: link.symbol
            size: 15
            color: link.selected ? Look.ink : Look.accent
        }
        Label {
            Layout.fillWidth: true
            text: link.text
            font: link.font
            color: link.selected ? Look.ink : Look.accent
        }
        Glyph {
            visible: link.tailSymbol.length > 0
            symbol: link.tailSymbol
            size: 12
            color: link.selected ? Look.ink : Look.accent
        }
    }

    font.family: Look.family
    font.pixelSize: Look.px(13)
}
