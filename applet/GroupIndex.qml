/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

Item {
    id: index

    required property var page
    required property MenuEngine engine

    Pill {
        id: back
        y: Look.px(15)
        size: 34
        leftPadding: Look.px(9)
        rightPadding: Look.px(14)
        symbol: "ng:back"
        text: Words.t("Back", "Indietro")
        bold: true
        onClicked: index.page.goHome()
    }

    Scroller {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: back.bottom
        anchors.topMargin: Look.px(12)
        anchors.bottom: parent.bottom
        quiet: true
        barOffset: Look.px(2)

        Repeater {
            model: index.engine.programs.groups

            Item {
                id: entry

                required property string group
                required property string title
                required property string icon
                required property color tint
                required property int total
                required property bool technical
                readonly property bool here: index.page.group === group

                width: parent.width
                height: button.height + Look.px(1) + button.y

                NavButton {
                    id: button
                    y: entry.technical ? Look.px(9) : 0
                    width: parent.width
                    height: Look.px(38)
                    corner: Look.px(13)
                    text: entry.title
                    held: entry.here
                    lined: false
                    Accessible.description: Look.programs(entry.total)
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
                            Layout.fillWidth: true
                            text: entry.title
                            font.weight: entry.here ? Font.DemiBold : Font.Normal
                        }
                        Label {
                            Layout.rightMargin: Look.px(9)
                            small: true
                            color: entry.here || button.selected ? Look.ink : Look.soft
                            text: entry.total
                        }
                    }
                }
            }
        }
    }
}
