/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

NavButton {
    id: row

    property string symbol
    property string tailSymbol: opensMore ? "ng:next" : ""
    property bool emphasis: false
    // The right arrow opens it too
    property bool opensMore: false

    width: parent?.width ?? 0
    height: Look.px(35)
    corner: Look.px(14)
    hint: title.truncated ? text : ""
    Accessible.role: Accessible.MenuItem

    contentItem: RowLayout {
        spacing: Look.px(11)
        Glyph {
            Layout.leftMargin: Look.px(11)
            size: 17
            symbol: row.symbol
            color: row.selected ? Look.chosenInk : row.pointed || row.emphasis ? Look.accent : Look.soft
            fallback: "application-menu-symbolic"
        }
        Label {
            id: title
            Layout.fillWidth: true
            Layout.rightMargin: Look.px(10)
            text: row.text
            color: row.letters
            font.weight: row.emphasis ? Font.DemiBold : Font.Normal
        }
        Glyph {
            Layout.rightMargin: Look.px(11)
            visible: row.tailSymbol.length > 0
            symbol: row.tailSymbol
            color: row.letters
            size: 14
        }
    }
}
