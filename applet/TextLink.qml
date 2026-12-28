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
    property color ink: selected ? Look.chosenInk : Look.accent

    implicitHeight: Look.px(28)
    implicitWidth: Math.ceil(row.implicitWidth) + leftPadding + rightPadding
    corner: Look.px(14)
    leftPadding: Look.px(8)
    rightPadding: Look.px(8)

    contentItem: RowLayout {
        id: row
        spacing: Look.px(5)

        Glyph {
            visible: link.symbol.length > 0
            symbol: link.symbol
            size: 15
            color: link.ink
        }
        Label {
            Layout.fillWidth: true
            text: link.text
            font: link.font
            color: link.ink
        }
        Glyph {
            visible: link.tailSymbol.length > 0
            symbol: link.tailSymbol
            size: 12
            color: link.ink
        }
    }

    font.family: Look.family
    font.pixelSize: Look.px(12.5)
}
