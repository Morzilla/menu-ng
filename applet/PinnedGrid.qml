/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The pinned programs. While one is dragged the others make room for it; the order is changed once, when it is let go.

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid

Item {
    id: grid

    required property var page
    required property MenuEngine engine

    property bool navArea: true
    // (never so many that a name has no room)
    readonly property int columns: Math.max(2, Math.min(Plasmoid.configuration.pinnedColumns, Math.floor(width / Look.px(82))))
    readonly property real cellWidth: width / columns
    readonly property real cellHeight: Look.px(88)
    property int from: -1
    property int to: -1

    function slotOf(index: int): int {
        if (from < 0 || index === from) {
            return from < 0 ? index : to;
        }
        if (from < to && index > from && index <= to) {
            return index - 1;
        }
        if (to < from && index >= to && index < from) {
            return index + 1;
        }
        return index;
    }

    // Without moving anything: the programs have changed under it, or the menu has closed
    function dropDrag() {
        from = -1;
        to = -1;
    }

    Connections {
        target: grid.engine
        function onActiveChanged() {
            grid.dropDrag();
        }
    }

    implicitHeight: Math.ceil(engine.pinned.count / columns) * cellHeight - (engine.pinned.count > 0 ? Look.px(4) : 0)
    height: implicitHeight

    Repeater {
        id: cells
        model: grid.engine.pinned
        onItemAdded: grid.dropDrag()
        onItemRemoved: grid.dropDrag()

        PinnedCell {
            id: cell

            readonly property int slot: grid.slotOf(index)
            readonly property real homeX: (slot % grid.columns) * grid.cellWidth
            readonly property real homeY: Math.floor(slot / grid.columns) * grid.cellHeight

            page: grid.page
            engine: grid.engine
            width: grid.cellWidth - Look.px(2)
            height: Look.px(84)
            z: dragged ? 2 : 0
            x: dragged ? Math.max(0, Math.min(grid.width - width, startX + shiftX)) : homeX
            y: dragged ? Math.max(-Look.px(8), Math.min(grid.height - height + Look.px(8), startY + shiftY)) : homeY

            Behavior on x {
                enabled: grid.from >= 0 && !cell.dragged
                NumberAnimation {
                    duration: Kirigami.Units.shortDuration
                    easing.type: Easing.OutCubic
                }
            }
            Behavior on y {
                enabled: grid.from >= 0 && !cell.dragged
                NumberAnimation {
                    duration: Kirigami.Units.shortDuration
                    easing.type: Easing.OutCubic
                }
            }

            onDragStarted: {
                startX = homeX;
                startY = homeY;
                grid.to = index;
                grid.from = index;
            }
            onDragMoved: {
                if (grid.from < 0) {
                    return;
                }
                const column = Math.max(0, Math.min(grid.columns - 1, Math.floor((x + width / 2) / grid.cellWidth)));
                const row = Math.max(0, Math.floor((y + height / 2) / grid.cellHeight));
                grid.to = Math.max(0, Math.min(cells.count - 1, row * grid.columns + column));
            }
            onDragEnded: {
                const a = grid.from;
                const b = grid.to;
                grid.from = -1;
                grid.to = -1;
                if (a >= 0 && a !== b) {
                    grid.engine.pinned.move(a, b);
                }
            }
            onMoveWanted: step => {
                const b = index + step;
                if (b >= 0 && b < cells.count) {
                    grid.engine.pinned.move(index, b);
                }
            }
        }
    }
}
