/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A small drawing in the colour of the text.

import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.Icon {
    property real size: 16
    property string symbol

    implicitWidth: Look.px(size)
    implicitHeight: Look.px(size)
    width: implicitWidth
    height: implicitHeight
    source: Look.drawing(symbol)
    isMask: true
    color: Look.ink
    roundToIconSize: false
    animated: false
}
