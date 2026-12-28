/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Letters side by side, each a place to go to: small in the column with the groups, larger in the card over the list.

import QtQuick

Grid {
    id: grid

    required property var page
    // Maps of the engine, with "group", "title" and "total"
    required property var letters
    property real cellHeight: 34
    property real leastWidth: 34
    property int textSize: 13
    // The button of the letter the list is at, or null
    property Item present: null
    // The list has come to another letter
    signal reached(Item cell)

    columns: Math.max(1, Math.floor((width + spacing) / (Look.px(leastWidth) + spacing)))
    spacing: Look.px(2)

    Repeater {
        model: grid.letters

        NavButton {
            id: cell

            required property var modelData
            readonly property bool here: grid.page.group === modelData.group

            function tell() {
                if (here) {
                    grid.present = cell;
                    grid.reached(cell);
                } else if (grid.present === cell) {
                    grid.present = null;
                }
            }
            onHereChanged: tell()
            Component.onCompleted: tell()

            width: Math.floor((grid.width - (grid.columns - 1) * grid.spacing) / grid.columns)
            height: Look.px(grid.cellHeight)
            corner: Look.px(11)
            enabled: modelData.total > 0
            text: modelData.title
            held: here
            lined: false
            Accessible.name: text === "#" ? Words.t("Digits and signs", "Cifre e simboli") : text
            Accessible.description: enabled ? Look.programs(modelData.total) : Words.t("No programs", "Nessun programma")
            onClicked: grid.page.goToGroup(modelData.group)

            contentItem: Label {
                text: cell.text
                color: cell.letters
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: Look.px(grid.textSize)
                font.weight: cell.here ? Font.DemiBold : Font.Normal
                opacity: cell.enabled ? 1 : 0.35
            }
        }
    }
}
