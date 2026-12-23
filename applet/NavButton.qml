/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Everything in the menu that can be reached with the arrows and pressed. The keyboard goes from one to the next by
// where they are on the page (see Navigator.js), so nothing has to be told who its neighbours are.

import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

T.AbstractButton {
    id: button

    property bool navigable: true
    // Not focused, but what Enter would open while the search field has the keyboard
    property bool suggested: false
    // A second, smaller button inside: reached with the right arrow when there is nothing more on that side, or before
    // going on if it is what one comes here for
    property Item inner: null
    property bool innerFirst: false
    property Item owner: null
    property real corner: Look.px(14)
    property bool raised: false
    property bool lined: raised
    property bool hasMenu: false
    property string hint
    // Kept as pointed at while its menu is open
    property bool held: false
    readonly property bool selected: activeFocus || suggested
    readonly property bool pointed: hovered && enabled

    signal menuWanted

    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    padding: 0

    PC3.ToolTip.text: hint
    PC3.ToolTip.visible: hint.length > 0 && hovered && !down && !held
    PC3.ToolTip.delay: Kirigami.Units.toolTipDelay

    Accessible.description: hint === text ? "" : hint

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            event.accepted = true;
            button.click();
        } else if (hasMenu && (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier)))) {
            event.accepted = true;
            button.menuWanted();
        }
    }

    background: Rectangle {
        radius: Math.min(button.corner, height / 2)
        color: button.selected ? "transparent" : button.pointed || button.held ? Look.control : button.raised ? Look.card : "transparent"
        border.width: button.lined || button.held ? 1 : 0
        border.color: Look.line

        Behavior on color {
            ColorAnimation {
                duration: Kirigami.Units.shortDuration
            }
        }

        Loader {
            anchors.fill: parent
            active: button.selected
            sourceComponent: Selection {
                radius: Math.min(button.corner, height / 2)
            }
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        enabled: button.hasMenu
        onTapped: button.menuWanted()
    }
    TapHandler {
        acceptedDevices: PointerDevice.TouchScreen
        enabled: button.hasMenu
        onLongPressed: button.menuWanted()
    }
}
