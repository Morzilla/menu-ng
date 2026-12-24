/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

Rectangle {
    // The keyboard is on it
    property bool edged: false

    color: Look.chosen
    border.width: edged ? Math.max(1, Look.px(1.5)) : 1
    border.color: edged ? Look.chosenEdge : Look.chosenRim
}
