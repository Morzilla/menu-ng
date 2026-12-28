/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// All the letters over the list, to go to one of them; those without programs are there too, but cannot be chosen.

import QtQuick

PopCard {
    id: card

    // What it opens in the middle of
    required property Item over
    // (asked for again at each opening: the place of a thing in the window tells nobody when it changes)
    readonly property point middle: open || opacity > 0 ? over.mapToItem(parent, over.width / 2, over.height / 2) : Qt.point(0, 0)
    x: Math.round(middle.x - width / 2)
    y: Math.round(Math.max(Look.px(8), Math.min(middle.y - height / 2, parent.height - height - Look.px(8))))
    width: Look.px(372)
    title: Words.t("Go to a letter", "Vai a una lettera")
    transformOrigin: Item.Center
    first: grid.present
    Accessible.role: Accessible.Dialog
    // (the second half of a double click on a heading must not choose the letter that has come under it)
    onOpenChanged: if (open) {
        settle();
    }

    Label {
        width: parent.width
        height: Look.px(34)
        leftPadding: Look.px(9)
        rightPadding: Look.px(9)
        text: card.title
        font.weight: Font.DemiBold
        Accessible.role: Accessible.Heading
        Accessible.name: text
    }
    LetterGrid {
        id: grid
        width: parent.width
        page: card.page
        letters: card.page.engine.programs.letters
        cellHeight: 46
        leastWidth: 46
        textSize: 16
    }
}
