/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

NavButton {
    id: row

    property string symbol
    // With a colour the drawing stands on its tile, as in the column on the left
    property color tint: "transparent"
    property string tailSymbol: opensMore ? "ng:next" : ""
    property bool emphasis: false
    // Without a tile, in a card of lines that have one: its text begins where theirs do
    property bool amongTiles: false
    // The right arrow opens it too
    property bool opensMore: false

    width: parent?.width ?? 0
    height: Look.px(35)
    corner: Look.px(12)
    hint: title.truncated ? text : ""
    Accessible.role: Accessible.MenuItem

    contentItem: RowLayout {
        spacing: Look.px(11)
        Tile {
            visible: row.tint.a > 0
            Layout.leftMargin: Look.px(7)
            size: 24
            corner: 7
            glyph: 15
            icon: visible ? row.symbol : ""
            tint: row.tint
        }
        Glyph {
            visible: row.tint.a === 0
            Layout.leftMargin: Look.px(11)
            Layout.rightMargin: Look.px(row.amongTiles ? 4 : 0)
            symbol: row.symbol
            fallback: "application-menu-symbolic"
        }
        Label {
            id: title
            Layout.fillWidth: true
            Layout.rightMargin: Look.px(10)
            text: row.text
            font.weight: row.emphasis ? Font.DemiBold : Font.Normal
        }
        Glyph {
            Layout.rightMargin: Look.px(11)
            visible: row.tailSymbol.length > 0
            symbol: row.tailSymbol
            size: 14
        }
    }
}
