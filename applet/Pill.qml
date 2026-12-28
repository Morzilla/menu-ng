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
    readonly property color tone: on ? Look.chosenInk : letters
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
        radius: pill.corner
    }

    contentItem: RowLayout {
        id: row
        spacing: Look.px(7)

        Glyph {
            visible: pill.symbol.length > 0
            symbol: pill.symbol
            color: pill.tone
            size: 15
        }
        Label {
            Layout.fillWidth: true
            text: pill.text
            color: pill.tone
            font.weight: pill.on || pill.bold ? Font.DemiBold : Font.Normal
        }
        Label {
            visible: text.length > 0
            text: pill.number
            color: pill.tone
        }
        Glyph {
            visible: pill.tailSymbol.length > 0
            symbol: pill.tailSymbol
            color: pill.tone
            size: 13
        }
    }
}
