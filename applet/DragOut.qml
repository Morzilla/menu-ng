/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Dragging something out of the menu, to the desktop, to the panel or into a window.

import QtQuick

DragHandler {
    required property var page
    property url url
    property string icon

    target: null
    acceptedButtons: Qt.LeftButton
    enabled: url.toString().length > 0
    onActiveChanged: if (active) {
        page.dragOut(url, icon);
    }
}
