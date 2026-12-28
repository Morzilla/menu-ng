/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Where one can go: the first page, chosen when the menu opens, then the groups of the programs

import QtQuick
import QtQuick.Layouts

Item {
    id: index

    required property var page
    required property MenuEngine engine

    readonly property real lineHeight: Look.px(39)
    // What is left under the groups: the technical ones stand apart at the foot
    readonly property real spare: height - (entries.count + 1) * lineHeight - Look.px(9)

    Scroller {
        id: scroller
        anchors.fill: parent
        // (its bar stays in sight while there is more to come to: a list of twelve looks whole when it ends at eight)
        barOffset: Look.px(4)

        Entry {
            group: "home"
            title: Words.t("Home", "Inizio")
            icon: "ng:home"
            total: 0
            spaceUnder: Look.px(9)
        }

        Repeater {
            id: entries
            model: index.engine.programs.byName ? null : index.engine.programs.groups

            Entry {
                required property bool technical
                spaceOver: technical ? Math.max(Look.px(9), index.spare) : 0
            }
        }

        // By name: the letters that have programs
        LetterGrid {
            width: parent.width
            page: index.page
            letters: index.engine.programs.letters.filter(letter => letter.total > 0)
            onReached: cell => {
                if (scroller.overflows && !over.hovered) {
                    scroller.reveal(cell);
                }
            }
        }
    }

    HoverHandler {
        id: over
    }

    component Entry: Item {
        id: entry

        required property string group
        required property string title
        required property string icon
        // (0 on the first page: nothing is written)
        required property int total
        property real spaceOver: 0
        property real spaceUnder: 0
        readonly property bool here: index.page.group === group
        // (when they do not all fit, the one the list has come to is brought in sight; not under the pointer)
        onHereChanged: if (here && scroller.overflows && !over.hovered) {
            scroller.reveal(entry);
        }

        width: parent?.width ?? 0
        height: button.y + button.height + spaceUnder

        NavButton {
            id: button
            y: entry.spaceOver
            width: parent.width
            height: index.lineHeight
            corner: Look.px(14)
            text: entry.title
            held: entry.here
            lined: false
            hint: title.truncated ? entry.title : ""
            Accessible.description: entry.total > 0 ? Look.programs(entry.total) : ""
            onClicked: index.page.goToGroup(entry.group)

            contentItem: RowLayout {
                spacing: Look.px(12)
                Glyph {
                    Layout.leftMargin: Look.px(12)
                    size: 17
                    symbol: entry.icon
                    color: entry.here ? Look.chosenInk : button.pointed ? Look.accent : button.selected ? Look.chosenInk : Look.soft
                }
                Label {
                    id: title
                    Layout.fillWidth: true
                    Layout.rightMargin: -Look.px(10)
                    text: entry.title
                    color: button.letters
                    font.weight: entry.here ? Font.DemiBold : Font.Normal
                }
                Label {
                    Layout.rightMargin: Look.px(12)
                    visible: entry.total > 0
                    small: true
                    color: entry.here || button.selected ? Look.chosenInk : Look.soft
                    text: entry.total
                }
            }
        }
    }
}
