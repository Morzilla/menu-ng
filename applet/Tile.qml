/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The icon of a program. A drawing in one colour stands in white on a coloured tile; an icon with colours of its own is
// shown as it is.

import QtQuick
import QtQuick.Effects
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
    property color ink: "white"
    // With a shadow under it
    property bool lifted: false
    readonly property bool outline: own || look.outline

    implicitWidth: Look.px(size)
    implicitHeight: Look.px(size)

    IconLook {
        id: look
        source: typeof tile.icon === "string" && !tile.own ? tile.icon : ""
    }

    Loader {
        anchors.fill: parent
        active: tile.outline && !tile.bare
        sourceComponent: Item {
            id: plate
            readonly property var colours: Look.tones(tile.tint)

            RectangularShadow {
                visible: tile.lifted
                anchors.fill: ground
                anchors.margins: Look.px(5)
                offset.y: Look.px(8)
                radius: ground.radius
                blur: Look.px(11)
                color: Look.drop
            }
            Rectangle {
                id: ground
                anchors.fill: parent
                radius: Look.px(tile.corner)
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: plate.colours[0]
                    }
                    GradientStop {
                        position: 1
                        color: plate.colours[1]
                    }
                }
                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    color: "transparent"
                    border.width: 1
                    border.color: Qt.rgba(1, 1, 1, 0.17)
                }
                Shine {
                    opacity: Look.dark ? 1 : 0.7
                }
            }
        }
    }

    Kirigami.Icon {
        anchors.centerIn: parent
        width: Look.px(tile.outline ? tile.glyph : tile.bare ? tile.glyph * 1.15 : tile.size * 0.97)
        height: width
        source: tile.own ? Look.drawing(tile.icon) : tile.icon
        isMask: tile.outline
        color: tile.outline ? tile.ink : "transparent"
        roundToIconSize: false
        animated: false
    }
}
