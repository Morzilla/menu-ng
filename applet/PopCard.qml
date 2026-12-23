/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A card over the page, for the two menus. Closed by a press outside, by Escape, or by typing.

import QtQuick
import QtQuick.Effects
import org.kde.kirigami as Kirigami

FocusScope {
    id: pop

    required property var page
    default property alias content: column.data
    property bool open: false
    property string title
    property real padding: Look.px(7)
    readonly property alias area: scroller

    // Where the keyboard starts, when it is not on the first line
    property Item first: null

    visible: open || opacity > 0
    enabled: open
    opacity: open ? 1 : 0
    scale: open ? 1 : 0.97
    height: Math.min(column.height + 2 * padding, parent.height - Look.px(16))

    Behavior on opacity {
        NumberAnimation {
            duration: Kirigami.Units.shortDuration
        }
    }
    Behavior on scale {
        NumberAnimation {
            duration: Kirigami.Units.shortDuration
            easing.type: Easing.OutCubic
        }
    }

    Accessible.role: Accessible.PopupMenu
    Accessible.name: title

    function arrange() {
        column.forceLayout();
    }

    function reveal(item: Item) {
        const y = item.mapToItem(column, 0, 0).y;
        if (y < scroller.contentY) {
            scroller.contentY = y;
        } else if (y + item.height > scroller.contentY + scroller.height) {
            scroller.contentY = y + item.height - scroller.height;
        }
    }

    RectangularShadow {
        anchors.fill: parent
        radius: ground.radius
        blur: Look.px(46)
        offset.y: Look.px(16)
        color: Look.shade
    }
    Rectangle {
        id: ground
        anchors.fill: parent
        radius: Look.px(20)
        border.width: 1
        border.color: Look.popEdge
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Look.popFirst
            }
            GradientStop {
                position: 1
                color: Look.popSecond
            }
        }
    }
    // (what is pressed here is not pressed in the page below)
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onWheel: wheel => wheel.accepted = true
    }
    Flickable {
        id: scroller
        anchors.fill: parent
        anchors.margins: pop.padding
        contentHeight: column.height
        interactive: contentHeight > height + 1
        clip: interactive
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: column
            width: scroller.width
        }
    }
}
