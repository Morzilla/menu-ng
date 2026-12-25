/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Lies under a letter in the list and makes a button of it: a click opens all the letters. Not for the arrows, which go from
// program to program: for them there are the letters in the column.

import QtQuick

NavButton {
    id: heading

    navigable: false
    width: Look.px(48)
    height: Look.px(28)
    // (under the letter, that is drawn by the list)
    z: -1
    corner: Look.px(10)
    text: Words.t("Go to a letter", "Vai a una lettera")
    hint: text

    contentItem: Item {
        Glyph {
            anchors.right: parent.right
            anchors.rightMargin: Look.px(8)
            anchors.verticalCenter: parent.verticalCenter
            size: 11
            symbol: "ng:down"
            color: heading.pointed ? Look.ink : Look.soft
        }
    }
}
