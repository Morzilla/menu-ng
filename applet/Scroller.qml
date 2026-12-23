/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A column that scrolls when it does not fit, with its edges melting away.

import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

Item {
    id: scroller

    default property alias content: column.data
    property alias contentY: flick.contentY
    property alias bar: slim
    readonly property real contentHeight: column.height
    readonly property bool overflows: flick.contentHeight > flick.height + 1
    property bool quiet: false
    property real barOffset: Look.px(3)
    // Away from a round corner of the window
    property real barInset: 0

    function limit(y: real): real {
        return Math.max(0, Math.min(y, flick.contentHeight - flick.height));
    }

    function reveal(item: Item) {
        const y = item.mapToItem(column, 0, 0).y;
        const room = Look.px(26);
        let to = flick.contentY;
        if (y - room < to) {
            to = y - room;
        } else if (y + item.height + room > to + flick.height) {
            to = y + item.height + room - flick.height;
        }
        // (the first and the last thing bring the whole edge with them)
        flick.contentY = limit(to);
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.height
        boundsBehavior: Flickable.StopAtBounds
        interactive: scroller.overflows

        T.ScrollBar.vertical: SlimBar {
            id: slim
            parent: scroller
            quiet: scroller.quiet
            x: scroller.width + scroller.barOffset
            y: scroller.barInset
            height: scroller.height - 2 * scroller.barInset
        }

        layer.enabled: fade.wanted
        layer.effect: FadeEffect {
            maskSource: fade
        }

        Column {
            id: column
            width: flick.width
        }
    }

    Kirigami.WheelHandler {
        target: flick
    }

    Fade {
        id: fade
        anchors.fill: parent
        above: flick.contentY > 1 ? Look.px(20) : 0
        below: flick.contentY < flick.contentHeight - flick.height - 1 ? Look.px(26) : 0
    }
}
