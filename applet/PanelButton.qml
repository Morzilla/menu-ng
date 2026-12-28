/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The button in the panel: a round tile in the accent with four squares on it, lit while the menu is open. As thick as the
// panel allows, a little wider than high, in a panel that stands too.

import QtQuick
import QtQuick.Effects
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

Item {
    id: button

    required property PlasmoidItem plasmoidItem
    readonly property bool open: plasmoidItem.expanded
    readonly property bool upright: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property bool lying: Plasmoid.formFactor === PlasmaCore.Types.Horizontal
    // The size of the tile: its height follows a panel that lies, its width one that stands. The room of the mock-up
    // around it is already left by the panel; in a very thick one it does not become a sign
    readonly property real thickness: upright ? width : height
    readonly property real tileHeight: Math.round(Math.min(Kirigami.Units.gridUnit * 3.2, upright ? thickness * 0.82 : lying ? thickness : Math.min(width / 1.22, height)))
    readonly property real tileWidth: Math.round(upright ? Math.min(thickness, tileHeight * 1.22) : tileHeight * 1.22)

    // (of the panel: its colours are not those of the menu)
    readonly property color text: Kirigami.Theme.textColor
    readonly property bool dark: Look.light(text) > Look.light(Kirigami.Theme.backgroundColor)
    readonly property color first: Look.firstOf(Kirigami.Theme.highlightColor)
    readonly property color second: Look.secondOf(Kirigami.Theme.highlightColor)
    readonly property string icon: Plasmoid.configuration.icon

    Layout.minimumWidth: lying ? tileWidth : upright ? 0 : Kirigami.Units.gridUnit * 3
    Layout.minimumHeight: upright ? tileHeight : lying ? 0 : Kirigami.Units.gridUnit * 3
    Layout.preferredWidth: lying ? tileWidth : -1
    Layout.preferredHeight: upright ? tileHeight : -1

    activeFocusOnTab: true
    Accessible.name: plasmoidItem.toolTipMainText
    Accessible.role: Accessible.Button
    Accessible.onPressAction: Plasmoid.activated()

    Keys.onPressed: event => {
        switch (event.key) {
        case Qt.Key_Space:
        case Qt.Key_Enter:
        case Qt.Key_Return:
        case Qt.Key_Select:
            Plasmoid.activated();
            event.accepted = true;
            break;
        }
    }

    // Plasma's own mark of an open widget would look out from under the tile, which already says it
    Binding {
        target: button.parent?.parent?.expandedFeedback ?? null
        property: "opacity"
        value: 0
    }

    IconLook {
        id: look
        source: button.icon.startsWith("ng:") ? "" : button.icon
    }

    Item {
        id: tile
        anchors.centerIn: parent
        width: button.tileWidth
        height: button.tileHeight

        RectangularShadow {
            anchors.fill: ground
            offset.y: 2
            radius: ground.radius
            blur: 10
            color: Qt.alpha(button.first, 0.45)
            opacity: ground.lit
            visible: opacity > 0
        }

        // Calm while the menu is closed: the same colours, through which the panel is seen
        Rectangle {
            id: ground
            property real lit: button.open ? 1 : 0
            readonly property real strength: Math.max(lit, mouse.containsMouse || button.activeFocus ? 0.72 : button.dark ? 0.42 : 0.34)

            anchors.fill: parent
            radius: Math.round(height / 3)
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0
                    color: Qt.alpha(button.first, ground.strength)
                }
                GradientStop {
                    position: 1
                    color: Qt.alpha(button.second, ground.strength)
                }
            }
            Behavior on lit {
                NumberAnimation {
                    duration: Kirigami.Units.shortDuration
                }
            }
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                border.width: button.activeFocus ? 2 : 1
                border.color: button.activeFocus ? button.text : Qt.rgba(1, 1, 1, button.dark ? 0.2 : 0.45)
            }
        }

        Kirigami.Icon {
            readonly property bool outline: button.icon.startsWith("ng:") || look.outline
            anchors.centerIn: parent
            // (the drawing leaves its own room around it; a picture with colours of its own may be larger)
            width: Math.round(tile.height * (outline ? 0.53 : 0.72))
            height: width
            source: Look.drawing(button.icon)
            isMask: outline
            color: !outline ? "transparent" : button.open || button.dark ? "white" : button.text
            roundToIconSize: false
            animated: false
        }
    }

    MouseArea {
        id: mouse
        property bool wasOpen: false
        anchors.fill: parent
        hoverEnabled: true
        // (the press alone closes the menu: what counts is how it was before)
        onPressed: wasOpen = button.plasmoidItem.expanded
        onClicked: button.plasmoidItem.expanded = !wasOpen
    }
}
