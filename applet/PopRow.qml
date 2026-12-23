/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

NavButton {
    id: row

    property string symbol

    width: parent?.width ?? 0
    height: Look.px(35)
    corner: Look.px(12)
    hint: title.truncated ? text : ""
    Accessible.role: Accessible.MenuItem

    contentItem: RowLayout {
        spacing: Look.px(11)
        Glyph {
            Layout.leftMargin: Look.px(11)
            symbol: row.symbol
            fallback: "application-menu-symbolic"
        }
        Label {
            id: title
            Layout.fillWidth: true
            Layout.rightMargin: Look.px(10)
            text: row.text
        }
    }
}
