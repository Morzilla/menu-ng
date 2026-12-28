/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

NavButton {
    id: cell

    required property var page
    required property MenuEngine engine
    required property int index
    required property string programId
    required property string name
    required property string subtitle
    required property var drawing
    required property color tint
    required property string kind

    property bool dragged: false
    property real startX: 0
    property real startY: 0
    readonly property real shiftX: drag.activeTranslation.x
    readonly property real shiftY: drag.activeTranslation.y
    readonly property bool tools: (hovered || clock.hovered || held || activeFocus) && !dragged

    signal dragStarted
    signal dragMoved
    signal dragEnded
    // One place back or on, with the keyboard
    signal moveWanted(int step)

    property real tileSize: 46

    corner: Look.px(18)
    text: name
    hint: dragged ? "" : label.truncated && subtitle.length > 0 ? name + "\n" + subtitle : label.truncated ? name : subtitle
    suggested: page.fieldLive && index === 0
    hasMenu: true
    held: dragged || (programId.length > 0 && page.menuOf === programId)
    // (the Menu key opens the same: the right arrow goes to the next program)
    onClicked: page.openPinned(index)
    onMenuWanted: page.openPinnedMenu(index, programId, name, cell)

    Keys.onLeftPressed: event => {
        event.accepted = event.modifiers & Qt.ControlModifier;
        if (event.accepted) {
            moveWanted(-1);
        }
    }
    Keys.onRightPressed: event => {
        event.accepted = event.modifiers & Qt.ControlModifier;
        if (event.accepted) {
            moveWanted(1);
        }
    }

    contentItem: Item {
        Tile {
            id: tile
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.round((parent.height - height - Look.px(23)) / 2)
            size: cell.tileSize
            corner: cell.tileSize * 0.326
            glyph: cell.tileSize * 0.522
            lifted: true
            icon: cell.drawing
            tint: cell.tint
        }
        Label {
            id: label
            anchors.top: tile.bottom
            anchors.topMargin: Look.px(5)
            // (a long name stops before the round corners of the ground under it)
            x: Look.px(implicitWidth > parent.width - Look.px(4) ? 7 : 2)
            width: parent.width - 2 * x
            height: Look.px(18)
            horizontalAlignment: Text.AlignHCenter
            text: cell.name
            color: cell.letters
            font.pixelSize: Look.px(12.5)
        }
        Grid {
            x: Look.px(10)
            y: Look.px(10)
            visible: cell.tools && (cell.hovered || cell.held)
            columns: 2
            columnSpacing: Look.px(2)
            rowSpacing: Look.px(2)
            Repeater {
                model: 6
                Rectangle {
                    width: Look.px(2)
                    height: width
                    color: Look.soft
                }
            }
        }
    }

    IconButton {
        id: clock
        owner: cell
        visible: cell.programId.length > 0
        opacity: cell.tools || activeFocus ? 1 : 0
        x: parent.width - width - Look.px(4)
        y: Look.px(4)
        size: 22
        glyph: 14
        raised: true
        symbol: "ng:clock"
        text: Words.t("Recent files and more", "File recenti e altro")
        onClicked: cell.menuWanted()
    }

    DragHandler {
        id: drag
        target: null
        acceptedButtons: Qt.LeftButton
        cursorShape: active ? Qt.ClosedHandCursor : Qt.ArrowCursor
        grabPermissions: PointerHandler.CanTakeOverFromAnything
        onActiveChanged: {
            if (active) {
                cell.dragStarted();
                cell.dragged = true;
            } else if (cell.dragged) {
                cell.dragged = false;
                cell.dragEnded();
            }
        }
        onActiveTranslationChanged: if (cell.dragged) {
            cell.dragMoved();
        }
    }
}
