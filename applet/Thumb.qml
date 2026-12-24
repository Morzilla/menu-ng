/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The picture of a file with its kind written on it, as on the cards of Dolphin NG.

import QtQuick

Item {
    id: thumb

    property alias source: picture.source
    property alias mimeType: picture.mimeType
    readonly property alias iconName: picture.iconName
    property string badge
    property color badgeColour: "#c9d3e4"
    property bool small: false
    property real corner: Look.px(small ? 8 : 10)

    implicitWidth: Look.px(small ? 50 : 88)
    implicitHeight: Look.px(small ? 36 : 62)

    Rectangle {
        anchors.fill: parent
        visible: !picture.ready
        opacity: 0.9
        radius: thumb.corner
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.hsla(Math.max(0, thumb.badgeColour.hslHue), thumb.badgeColour.hslSaturation * 0.42, 0.56, 1)
            }
            GradientStop {
                position: 1
                color: Qt.hsla(Math.max(0, thumb.badgeColour.hslHue), thumb.badgeColour.hslSaturation * 0.46, 0.4, 1)
            }
        }

        Tile {
            // (the same drawing as in the file manager, without a tile of its own)
            anchors.centerIn: parent
            anchors.verticalCenterOffset: thumb.badge.length > 0 ? -Look.px(thumb.small ? 5 : 7) : 0
            visible: picture.settled
            size: thumb.small ? 18 : Math.min(44, thumb.height / Look.zoom * 0.52)
            glyph: size
            icon: picture.iconName
            bare: true
        }
    }

    FilePicture {
        id: picture
        anchors.fill: parent
        radius: thumb.corner
    }
    Rectangle {
        anchors.fill: parent
        radius: thumb.corner
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.22)
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Look.px(thumb.small ? 18 : 26)
        visible: thumb.badge.length > 0
        bottomLeftRadius: thumb.corner
        bottomRightRadius: thumb.corner
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.rgba(0.05, 0.07, 0.13, 0)
            }
            GradientStop {
                position: 1
                color: Qt.rgba(0.05, 0.07, 0.13, 0.7)
            }
        }
    }

    Rectangle {
        x: Look.px(thumb.small ? 3 : 5)
        y: parent.height - height - x
        visible: thumb.badge.length > 0
        width: Math.min(Math.ceil(letters.implicitWidth) + Look.px(thumb.small ? 8 : 12), parent.width - 2 * x)
        height: Look.px(thumb.small ? 13 : 14)
        radius: height / 2
        color: thumb.badgeColour

        Label {
            id: letters
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            text: thumb.badge
            color: "#14202f"
            font.pixelSize: Look.px(thumb.small ? 9 : 9.5)
            font.weight: Font.Bold
        }
    }
}
