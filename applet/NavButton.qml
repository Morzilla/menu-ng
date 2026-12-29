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
    // On a tray of its own
    property bool glass: false
    property bool lined: raised
    property bool hasMenu: false
    property string hint
    // Kept as pointed at while its menu is open
    property bool held: false
    readonly property bool selected: activeFocus || suggested
    readonly property bool pointed: hovered && enabled
    // Of the letters and the drawings on it
    readonly property color letters: selected || held ? Look.chosenInk : Look.ink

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

    background: Item {
        Loader {
            anchors.fill: parent
            active: button.glass
            sourceComponent: Glass {
                radius: Math.min(button.corner, height / 2)
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: Math.min(button.corner, height / 2)
            // (bare, it is its own hover without any of it: "transparent" is a black one, and the way from there to white is grey)
            color: button.pointed && !button.selected && !button.held ? (button.raised ? Look.keyHover : Look.hover) : button.raised ? Look.key : Qt.alpha(Look.hover, 0)
            border.width: button.lined ? 1 : 0
            border.color: Look.keyRim

            // Only what is a button at rest too: in a list two rows would be lit together while the pointer goes down it
            Behavior on color {
                enabled: button.raised
                ColorAnimation {
                    duration: Kirigami.Units.shortDuration
                }
            }
        }
        Loader {
            anchors.fill: parent
            active: button.selected || button.held
            sourceComponent: Selection {
                radius: Math.min(button.corner, height / 2)
                edged: button.activeFocus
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
