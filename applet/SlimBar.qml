/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

T.ScrollBar {
    id: bar

    implicitWidth: Look.px(5)
    Accessible.ignored: true
    minimumSize: 0.08
    // Seen only while it is of use
    property bool quiet: false
    opacity: !quiet || active || hovered || pressed ? 1 : 0
    policy: size < 1 ? T.ScrollBar.AlwaysOn : T.ScrollBar.AlwaysOff

    Behavior on opacity {
        NumberAnimation {
            duration: Kirigami.Units.longDuration
        }
    }

    background: Rectangle {
        visible: bar.size < 1
        radius: width / 2
        color: Look.line
    }
    contentItem: Rectangle {
        visible: bar.size < 1
        implicitWidth: Look.px(5)
        radius: width / 2
        color: Look.soft
        opacity: bar.pressed ? 1 : bar.hovered ? 0.9 : 0.7
    }
}
