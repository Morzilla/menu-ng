/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The places, and the disks under them. When it does not all fit the rows move closer together; if that is not enough the
// places scroll and the disks stay, or how full they are would be seen only by who looks for it.

import QtQuick

Item {
    id: all

    required property var page
    required property MenuEngine engine

    readonly property real natural: Look.px(5) + engine.places.count * Look.px(30) + engine.places.sections * Look.px(31) + disks.count * Look.px(10)
    readonly property bool tight: natural > height
    readonly property real rowHeight: Look.px(tight ? 27 : 30)
    readonly property real titleHeight: Look.px(tight ? 27 : 31)

    Scroller {
        id: upper
        width: parent.width
        height: Math.min(contentHeight, parent.height - lower.height)
        barOffset: Look.px(2)
        barInset: Look.px(14)

        Item {
            width: 1
            height: Look.px(all.tight ? 2 : 5)
        }
        Repeater {
            model: all.engine.places.folders
            PlaceLine {
                places: all
            }
        }
    }

    Scroller {
        id: lower
        y: upper.height
        width: parent.width
        // (someone with ten disks still wants the folders)
        height: Math.min(contentHeight, parent.height * 0.45)
        barOffset: Look.px(2)

        Repeater {
            id: disks
            model: all.engine.places.disks
            PlaceLine {
                places: all
            }
        }
    }
}
