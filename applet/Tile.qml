/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The icon of a program. A drawing in one colour stands in white on a coloured tile; an icon with colours of its own is
// shown as it is.

import QtQuick
import org.kde.kirigami as Kirigami

Item {
    id: tile

    // A name, a path or a QIcon
    property var icon
    property color tint: Look.first
    property real size: 34
    property real corner: size * 0.3
    property real glyph: size * 0.56
    // One of our own drawings: always an outline
    readonly property bool own: typeof icon === "string" && icon.startsWith("ng:")
    // Only the drawing
    property bool bare: false
    readonly property bool outline: own || look.outline

    implicitWidth: Look.px(size)
    implicitHeight: Look.px(size)

    IconLook {
        id: look
        source: typeof tile.icon === "string" && !tile.own ? tile.icon : ""
    }

    Rectangle {
        anchors.fill: parent
        visible: tile.outline && !tile.bare
        radius: Look.px(tile.corner)
        color: tile.tint
        border.width: 1
        border.color: Qt.tint(tile.tint, Qt.rgba(1, 1, 1, 0.18))

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: Qt.rgba(1, 1, 1, 0.2)
                }
                GradientStop {
                    position: 0.65
                    color: Qt.rgba(1, 1, 1, 0)
                }
            }
        }
    }

    Kirigami.Icon {
        anchors.centerIn: parent
        width: Look.px(tile.outline ? tile.glyph : tile.size * 0.97)
        height: width
        source: tile.own ? Look.drawing(tile.icon) : tile.icon
        isMask: tile.outline
        color: tile.outline ? "white" : "transparent"
        roundToIconSize: false
        animated: false
    }
}
