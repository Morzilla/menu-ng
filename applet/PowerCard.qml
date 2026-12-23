/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

PopCard {
    id: card

    readonly property var session: page.engine.session

    width: Math.max(Look.px(204), wide.implicitWidth + 2 * padding)
    title: Words.t("Shut down or log out", "Spegni o esci")

    // (as wide as its longest line asks)
    Column {
        id: wide
        visible: false
        Repeater {
            model: card.session.actions
            Label {
                required property var modelData
                text: modelData.text
                font.weight: Font.DemiBold
                rightPadding: Look.px(modelData.id === "update" ? 66 : 52)
            }
        }
    }

    Repeater {
        model: card.session.actions
        Column {
            id: entry
            required property var modelData
            readonly property bool update: modelData.id === "update"
            width: parent.width

            PopRow {
                // (not on the updates: they restart the computer)
                Component.onCompleted: if (!entry.update && !card.first) {
                    card.first = this;
                }
                visible: !entry.update
                text: entry.modelData.text
                symbol: entry.modelData.icon
                onClicked: card.page.leave(entry.modelData.id)
            }
            NavButton {
                id: big
                visible: entry.update
                width: parent.width
                height: Look.px(52)
                corner: Look.px(14)
                raised: true
                lined: false
                text: entry.modelData.text
                Accessible.role: Accessible.MenuItem
                Accessible.description: entry.modelData.subtitle ?? ""
                onClicked: card.page.leave(entry.modelData.id)

                contentItem: RowLayout {
                    spacing: Look.px(11)
                    Rectangle {
                        Layout.leftMargin: Look.px(8)
                        implicitWidth: Look.px(30)
                        implicitHeight: implicitWidth
                        radius: width / 2
                        gradient: Gradient {
                            GradientStop {
                                position: 0
                                color: Qt.darker(Look.first, 1.15)
                            }
                            GradientStop {
                                position: 1
                                color: Qt.darker(Look.second, 1.15)
                            }
                        }
                        Glyph {
                            anchors.centerIn: parent
                            size: 17
                            color: "white"
                            symbol: "system-software-update-symbolic"
                            fallback: "view-refresh-symbolic"
                        }
                    }
                    Column {
                        Layout.fillWidth: true
                        Label {
                            width: parent.width
                            text: entry.modelData.text
                            font.weight: Font.DemiBold
                        }
                        Label {
                            width: parent.width
                            visible: text.length > 0
                            small: true
                            color: Look.ink
                            text: entry.modelData.subtitle ?? ""
                        }
                    }
                }
            }
            PopLine {
                visible: entry.update && card.session.actions.length > 1
            }
        }
    }
}
