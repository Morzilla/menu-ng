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

    Scroller {
        id: scroller
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.topMargin: Look.px(14)
        anchors.bottom: parent.bottom
        // (its bar stays in sight while there is more to come to: a list of twelve looks whole when it ends at eight)
        barOffset: Look.px(2)

        Entry {
            group: "home"
            title: Words.t("Home", "Inizio")
            icon: "ng:home"
            tint: "#2c8f95"
            total: 0
            spaceUnder: 8
        }

        Repeater {
            model: index.engine.programs.byName ? null : index.engine.programs.groups

            Entry {
                required property bool technical
                spaceOver: technical ? 9 : 0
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
        required property color tint
        // (0 on the first page: nothing is written)
        required property int total
        property int spaceOver: 0
        property int spaceUnder: 0
        readonly property bool here: index.page.group === group
        // (when they do not all fit, the one the list has come to is brought in sight; not under the pointer)
        onHereChanged: if (here && scroller.overflows && !over.hovered) {
            scroller.reveal(entry);
        }

        width: parent?.width ?? 0
        height: button.y + button.height + Look.px(1 + spaceUnder)

        NavButton {
            id: button
            y: Look.px(entry.spaceOver)
            width: parent.width
            height: Look.px(37)
            corner: Look.px(13)
            text: entry.title
            held: entry.here
            lined: false
            hint: title.truncated ? entry.title : ""
            Accessible.description: entry.total > 0 ? Look.programs(entry.total) : ""
            onClicked: index.page.goToGroup(entry.group)

            contentItem: RowLayout {
                spacing: Look.px(8)
                Tile {
                    Layout.leftMargin: Look.px(6)
                    size: 24
                    corner: 7
                    glyph: 15
                    icon: entry.icon
                    tint: entry.tint
                }
                Label {
                    id: title
                    Layout.fillWidth: true
                    Layout.rightMargin: -Look.px(5)
                    text: entry.title
                    font.weight: entry.here ? Font.DemiBold : Font.Normal
                }
                Label {
                    Layout.rightMargin: Look.px(7)
                    visible: entry.total > 0
                    small: true
                    color: entry.here || button.selected ? Look.ink : Look.soft
                    text: entry.total
                }
            }
        }
    }
}
