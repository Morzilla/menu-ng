/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

NavButton {
    id: pill

    // One of several, of which one is on
    property bool choice: false
    property bool on: false
    property bool bold: false
    property string number
    property string symbol
    property string tailSymbol
    property real size: 30

    implicitHeight: Look.px(size)
    implicitWidth: Math.ceil(row.implicitWidth) + leftPadding + rightPadding
    corner: implicitHeight / 2
    leftPadding: Look.px(12)
    rightPadding: Look.px(12)
    // (one that is on has its own ground, not one more over it)
    raised: !on
    // (what a screen reader says is on; how it looks follows `on`)
    checkable: choice
    autoExclusive: choice
    checked: on

    Accessible.role: choice ? Accessible.RadioButton : Accessible.Button
    Accessible.name: number.length > 0 ? text + ", " + number : text

    Selection {
        anchors.fill: parent
        z: -1
        visible: pill.on && !pill.selected
        from: Look.pillOn
        to: Look.pillOnEnd
        border.width: 1
        border.color: Look.dark ? Look.rim : Qt.alpha(Look.accent, 0.5)
        radius: pill.corner
    }

    contentItem: RowLayout {
        id: row
        spacing: Look.px(7)

        Glyph {
            visible: pill.symbol.length > 0
            symbol: pill.symbol
            size: 15
        }
        Label {
            Layout.fillWidth: true
            text: pill.text
            font.weight: pill.on || pill.bold ? Font.DemiBold : Font.Normal
        }
        Label {
            visible: text.length > 0
            text: pill.number
        }
        Glyph {
            visible: pill.tailSymbol.length > 0
            symbol: pill.tailSymbol
            size: 13
        }
    }
}
