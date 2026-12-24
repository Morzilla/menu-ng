/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// On the right, always the same: the first page, and the groups of the programs.

import QtQuick

Item {
    id: side

    required property var page
    required property MenuEngine engine
    property bool navArea: true

    Rectangle {
        x: -Look.px(8)
        y: Look.px(4)
        width: 1
        height: parent.height - 2 * y
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.alpha(Look.line, 0)
            }
            GradientStop {
                position: 0.12
                color: Look.line
            }
            GradientStop {
                position: 0.88
                color: Look.line
            }
            GradientStop {
                position: 1
                color: Qt.alpha(Look.line, 0)
            }
        }
    }

    GroupIndex {
        anchors.fill: parent
        engine: side.engine
        page: side.page
    }
}
