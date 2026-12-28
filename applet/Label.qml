/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

Text {
    property bool small: false

    color: small ? Look.soft : Look.ink
    style: Look.halo && color.hslLightness > 0.5 ? Text.Outline : Text.Normal
    styleColor: Qt.rgba(0, 0, 0, 32 / 255)
    font.family: Look.family
    font.pixelSize: Look.px(small ? 12 : 13)
    elide: Text.ElideRight
    maximumLineCount: 1
    textFormat: Text.PlainText
    verticalAlignment: Text.AlignVCenter
    // (without a step of the screen in between, the letters of the system are the sharper ones)
    renderType: Screen.devicePixelRatio % 1 === 0 ? Text.NativeRendering : Text.QtRendering
}
