/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A place, a folder, a tag or a disk; over the first of its kind, the title.

import QtQuick
import QtQuick.Layouts

Column {
    id: entry

    required property var places
    required property string key
    required property string section
    required property string sectionTitle
    required property bool firstOfSection
    required property string name
    required property string icon
    required property var colour
    required property bool mounted
    required property bool busy
    required property string freeText
    required property real used
    readonly property bool disk: section === "disks"

    width: parent.width

    Label {
        visible: entry.firstOfSection
        width: parent.width
        height: entry.places.titleHeight
        leftPadding: Look.px(10)
        topPadding: entry.places.titleHeight - Look.px(19)
        small: true
        font.weight: Font.DemiBold
        text: entry.sectionTitle
        Accessible.role: Accessible.Heading
        Accessible.name: text
    }

    NavButton {
        id: button
        width: parent.width
        height: entry.places.rowHeight + (entry.used >= 0 ? Look.px(10) : 0)
        corner: Look.px(entry.disk ? 13 : 15)
        text: entry.name
        hint: title.truncated ? entry.name : ""
        Accessible.description: entry.disk ? entry.freeText || (entry.mounted ? "" : Words.t("Not connected yet", "Non ancora collegato")) : entry.sectionTitle
        onClicked: {
            entry.places.engine.places.open(entry.key);
            // (a disk that is being mounted says here if something goes wrong)
            if (entry.mounted) {
                entry.places.page.close();
            }
        }

        contentItem: Item {
            Glyph {
                id: glyph
                visible: !entry.disk && entry.section !== "tags"
                x: Look.px(10)
                anchors.verticalCenter: parent.verticalCenter
                symbol: entry.icon.endsWith("-symbolic") ? entry.icon : entry.icon + "-symbolic"
                fallback: entry.icon
                color: button.selected ? Look.ink : Look.soft
            }
            Rectangle {
                visible: entry.section === "tags"
                anchors.centerIn: glyph
                width: Look.px(10)
                height: width
                radius: width / 2
                color: entry.colour ?? Look.soft
            }
            RowLayout {
                x: Look.px(entry.disk ? 10 : 36)
                y: entry.used >= 0 ? Look.px(4) : 0
                width: parent.width - x - Look.px(10)
                height: entry.used >= 0 ? Look.px(19) : parent.height
                spacing: Look.px(6)
                Label {
                    id: title
                    Layout.fillWidth: true
                    text: entry.name
                }
                Label {
                    visible: text.length > 0
                    small: true
                    color: button.selected ? Look.ink : Look.soft
                    text: entry.busy ? Words.t("connecting…", "collego…") : entry.freeText
                }
                Glyph {
                    visible: entry.disk && !entry.mounted && !entry.busy
                    size: 14
                    symbol: "media-mount-symbolic"
                    fallback: "media-mount"
                    color: Look.soft
                }
            }
            Rectangle {
                visible: entry.disk && entry.used >= 0
                x: Look.px(10)
                y: Look.px(27)
                width: parent.width - 2 * x
                height: Look.px(5)
                radius: height / 2
                color: Look.track

                Rectangle {
                    width: Math.max(height, parent.width * Math.min(1, entry.used))
                    height: parent.height
                    radius: height / 2
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0
                            color: entry.used > 0.92 ? Look.amber : Look.first
                        }
                        GradientStop {
                            position: 1
                            color: entry.used > 0.92 ? Look.amber : Look.second
                        }
                    }
                }
            }
        }
    }
}
