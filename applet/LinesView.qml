/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A page made of lines of the engine: all the programs, or what was found. The selection is a key and not a place, so it
// stays on its thing when others arrive or go.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

import "Navigator.js" as Navigator

Item {
    id: root

    required property var page
    required property LinesModel lines
    // The search marks the words typed
    property SearchModel search: null
    property string currentKey
    // The title of the group at the top stays while its programs go by
    property bool sticky: false
    // The titles are letters: a click on one asks for all of them
    property bool letters: false
    readonly property real trayEdge: Look.px(7)
    readonly property bool navArea: true
    readonly property string topGroup: view.topGroup
    property alias view: view

    signal activated(string key, var cell)
    signal menuWanted(var cell, Item item)
    signal toolWanted(var cell)
    signal moreWanted(string group)
    signal lettersWanted
    // The arrows have come to this one
    signal went(string key)

    function buttonOf(key: string): Item {
        const item = view.itemAtIndex(lines.rowOf(key));
        return item ? Navigator.buttons(item).find(b => b.key === key) ?? null : null;
    }

    function show(key: string) {
        const row = lines.rowOf(key);
        if (row < 0) {
            return;
        }
        glide.stop();
        if (row <= (sticky ? 1 : 0)) {
            view.contentY = 0;
            return;
        }
        rows.forceLayout();
        const item = view.itemAtIndex(row);
        const above = item.y - view.contentY - (sticky ? Look.px(34) : 0);
        const below = item.y + item.height + Look.px(26) - view.contentY - view.height;
        if (above < 0) {
            view.contentY += above;
        } else if (below > 0) {
            view.contentY = view.limit(view.contentY + below);
        }
    }

    function go(key: string) {
        currentKey = key;
        show(key);
        const button = buttonOf(key);
        if (button) {
            button.forceActiveFocus(Qt.TabFocusReason);
            went(key);
        }
    }

    // The arrows, asked by the page. False: there is nothing more on that side
    function stepFrom(item: var, dx: int, dy: int): bool {
        const key = item.key ?? currentKey;
        const next = lines.step(key, dx, dy);
        if (next === key || next.length === 0) {
            return false;
        }
        go(next);
        return true;
    }

    // The lines change and what one was looking at stays where it is: the group of this program, or the next thing if the
    // group goes with it
    function changeAround(key: string, change: var) {
        const next = lines.beside(key);
        const group = lines.groupAt(lines.rowOf(key));
        const place = row => view.itemAtIndex(row)?.y ?? NaN;
        const ofGroup = place(lines.rowOfGroup(group));
        const ofNext = place(lines.rowOf(next));
        glide.stop();
        change();
        rows.forceLayout();
        const moved = lines.rowOfGroup(group) >= 0 ? place(lines.rowOfGroup(group)) - ofGroup : place(lines.rowOf(next)) - ofNext;
        view.contentY = view.limit(view.contentY + (moved || 0));
    }

    function jump(event: var): bool {
        let key = currentKey;
        switch (event.key) {
        case Qt.Key_Home:
            key = lines.firstKey();
            break;
        case Qt.Key_End:
            key = lines.lastKey();
            break;
        case Qt.Key_PageDown:
        case Qt.Key_PageUp:
            for (let i = 0; i < 7; ++i) {
                key = lines.step(key, 0, event.key === Qt.Key_PageDown ? 1 : -1) || key;
            }
            break;
        default:
            return false;
        }
        go(key);
        return true;
    }

    // A group at the top of the page
    function glideTo(row: int, glides = true) {
        glide.stop();
        // (lines just made have no place yet)
        rows.forceLayout();
        const to = view.limit(view.itemAtIndex(row)?.y ?? 0);
        if (!glides) {
            view.contentY = to;
            return;
        }
        glide.from = view.contentY;
        glide.to = to;
        glide.start();
    }

    NumberAnimation {
        id: glide
        target: view
        property: "contentY"
        duration: Kirigami.Units.longDuration
        easing.type: Easing.OutCubic
    }

    // Not a ListView: it makes only the lines in sight and guesses the height of the others, and after a jump to a far group
    // it could be left empty. These are a few dozen.
    Flickable {
        id: view

        readonly property int topRow: indexAt(contentY + 2)
        readonly property string topGroup: root.lines.version > 0 && repeater.count > 0 ? root.lines.groupAt(Math.max(0, topRow)) : ""
        readonly property Item topHeader: root.lines.version > 0 && repeater.count > 0 && root.sticky ? itemAtIndex(root.lines.rowOfGroup(topGroup)) : null
        // How far the title of the next group has pushed the one that stays
        readonly property real pushed: {
            if (!root.sticky || topRow < 0) {
                return 0;
            }
            const next = itemAtIndex(indexAt(contentY + stuck.height + 1));
            return next && next.group !== topGroup ? Math.min(0, next.y - contentY - stuck.height) : 0;
        }
        readonly property bool under: root.sticky && contentY > 1 && (!topHeader || topHeader.y < contentY)

        function itemAtIndex(row: int): Item {
            return row >= 0 && row < repeater.count ? repeater.itemAt(row) : null;
        }

        function indexAt(y: real): int {
            for (let row = 0; row < repeater.count; ++row) {
                const item = repeater.itemAt(row);
                if (item && y >= item.y && y < item.y + item.height) {
                    return row;
                }
            }
            return -1;
        }

        function limit(y: real): real {
            return Math.max(0, Math.min(y, rows.implicitHeight + bottomMargin - height));
        }

        anchors.fill: parent
        // (the lines that have gone out at the top must not be pressed through the title, where the switch is)
        clip: true
        contentHeight: rows.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height
        bottomMargin: root.sticky ? Look.px(12) : 0
        Accessible.role: Accessible.List

        T.ScrollBar.vertical: SlimBar {
            parent: root
            x: root.width + Look.px(10)
            y: Look.px(4)
            height: root.height - Look.px(20)
        }

        layer.enabled: fade.wanted
        layer.effect: FadeEffect {
            maskSource: fade
        }

        onMovementStarted: glide.stop()

        Column {
            id: rows
            width: view.width

            Repeater {
                id: repeater
                model: root.lines
                delegate: lineOf
            }
        }
    }

    Component {
        id: lineOf

        Item {
            id: entry

            required property int index
            required property string line
            required property string group
            required property string title
            required property int total
            required property bool expanded
            required property var cells
            required property bool last

            // The rows under a title lie on one tray, drawn by the title: from its own foot to the last of them
            readonly property bool onGlass: line === "row" || line === "child"
            readonly property bool holds: line === "header" || line === "technical" && expanded
            readonly property real foot: y + height
            // Told by the last row, whenever it moves: a title that looked for it would do so again at every line that comes
            property real trayFoot: 0
            readonly property real trayHeight: holds && trayFoot > foot ? trayFoot - foot + root.trayEdge : 0

            function tellTitle() {
                for (let row = index - 1; last && row >= 0; --row) {
                    const item = repeater.itemAt(row);
                    if (!item || item.holds) {
                        if (item) {
                            item.trayFoot = foot;
                        }
                        return;
                    }
                }
            }
            function askLast() {
                for (let row = index + 1; holds && row < repeater.count; ++row) {
                    const item = repeater.itemAt(row);
                    if (!item || item.last) {
                        item?.tellTitle();
                        return;
                    }
                }
            }
            onFootChanged: tellTitle()
            onLastChanged: tellTitle()
            onHoldsChanged: askLast()
            Component.onCompleted: {
                tellTitle();
                askLast();
            }

            width: rows.width
            height: {
                switch (line) {
                case "header":
                    return Look.px(root.sticky ? 32 : 34) + root.trayEdge + Look.px(index === 0 ? 0 : 4);
                case "child":
                    return Look.px(41) + (last ? root.trayEdge : 0);
                case "technical":
                    return Look.px(70) + (expanded ? root.trayEdge : 0);
                case "best":
                    return Look.px(cells[0]?.kind === "answers" ? 92 : 73);
                case "inside":
                    // (at the foot of the page when there is room)
                    return Math.max(Look.px(48), view.height - y);
                }
                return Look.px(47) + (last ? root.trayEdge : 0);
            }

            Glass {
                visible: entry.trayHeight > 0
                y: parent.height - root.trayEdge
                width: parent.width
                height: entry.trayHeight
                radius: Look.px(20)
            }

            Loader {
                anchors.fill: parent
                anchors.leftMargin: entry.onGlass ? root.trayEdge : 0
                anchors.rightMargin: anchors.leftMargin
                anchors.bottomMargin: entry.last || entry.holds ? root.trayEdge : 0
                sourceComponent: entry.line === "header" ? header : entry.line === "best" ? best : entry.line === "inside" ? inside : entry.line === "technical" ? technical : cellsRow
            }

            Component {
                id: header
                Item {
                    Label {
                        anchors.left: parent.left
                        anchors.leftMargin: Look.px(4)
                        anchors.right: more.visible ? more.left : parent.right
                        anchors.bottom: parent.bottom
                        height: Look.px(root.sticky ? 32 : 28)
                        text: entry.title
                        font.pixelSize: Look.px(14)
                        font.weight: Font.DemiBold
                        Accessible.role: Accessible.Heading
                        Accessible.name: text
                    }
                    Loader {
                        active: root.letters
                        // (under the letter, that is drawn by the title)
                        z: -1
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: Look.px(2)
                        sourceComponent: LetterHeading {
                            onClicked: root.lettersWanted()
                        }
                    }
                    TextLink {
                        id: more
                        readonly property string key: "more:" + entry.group
                        visible: !entry.expanded
                        navigable: false
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: Look.px(1)
                        text: Words.t("Show all (%1)", "Vedi tutti (%1)").arg(entry.total)
                        tailSymbol: "ng:next"
                        onClicked: root.moreWanted(entry.group)
                    }
                }
            }

            Component {
                id: cellsRow
                Row {
                    anchors.fill: parent
                    spacing: Look.px(8)
                    Repeater {
                        model: entry.cells
                        Item {
                            id: place
                            required property var modelData
                            width: (parent.width - (perLine - 1) * Look.px(8)) / perLine
                            height: parent.height
                            readonly property int perLine: root.search ? root.search.columns : root.page.engine.programs.columns

                            Loader {
                                active: (place.modelData.key ?? "").length > 0
                                anchors.fill: parent
                                anchors.bottomMargin: Look.px(1)
                                anchors.leftMargin: entry.line === "child" ? Look.px(22) : 0
                                sourceComponent: LineCell {
                                    lines: root
                                    cell: place.modelData
                                    child: entry.line === "child"
                                }
                            }
                        }
                    }
                }
            }

            Component {
                id: best
                Item {
                    BestHit {
                        width: parent.width
                        height: parent.height - Look.px(5)
                        lines: root
                        cell: entry.cells[0] ?? {}
                    }
                }
            }

            Component {
                id: technical
                Item {
                    NavButton {
                        id: card
                        readonly property string key: "technical"
                        y: Look.px(12)
                        width: parent.width
                        height: Look.px(54)
                        corner: Look.px(20)
                        glass: true
                        text: entry.title
                        suggested: root.page.fieldLive && root.currentKey === key
                        Accessible.description: note.text
                        onActiveFocusChanged: if (activeFocus) {
                            root.currentKey = key;
                        }
                        onClicked: root.activated(key, entry.cells[0])

                        // (both are of Qt 6.12: written as Accessible.expanded, an older Qt would not load the menu at all)
                        Binding {
                            when: "expandable" in card.Accessible
                            target: card.Accessible
                            property: "expandable"
                            value: true
                        }
                        Binding {
                            when: "expanded" in card.Accessible
                            target: card.Accessible
                            property: "expanded"
                            value: entry.expanded
                        }

                        contentItem: Item {
                            Tile {
                                id: tool
                                x: Look.px(12)
                                anchors.verticalCenter: parent.verticalCenter
                                icon: entry.cells[0]?.icon ?? ""
                                tint: entry.cells[0]?.tint ?? Look.first
                            }
                            Column {
                                anchors.left: tool.right
                                anchors.leftMargin: Look.px(11)
                                anchors.right: number.left
                                anchors.verticalCenter: parent.verticalCenter
                                Label {
                                    width: parent.width
                                    text: entry.title
                                    color: card.letters
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    id: note
                                    width: parent.width
                                    small: true
                                    color: card.selected ? Look.chosenInk : Look.soft
                                    text: Words.t("Logs, tests and diagnosis: seldom needed", "Registri, prove e diagnosi: servono di rado")
                                }
                            }
                            Label {
                                id: number
                                anchors.right: arrow.left
                                anchors.rightMargin: Look.px(11)
                                anchors.verticalCenter: parent.verticalCenter
                                small: true
                                color: card.selected ? Look.chosenInk : Look.soft
                                text: Look.programs(entry.total)
                            }
                            Glyph {
                                id: arrow
                                anchors.right: parent.right
                                anchors.rightMargin: Look.px(15)
                                anchors.verticalCenter: parent.verticalCenter
                                size: 14
                                color: Look.accent
                                symbol: entry.expanded ? "ng:up" : "ng:down"
                            }
                        }
                        Component.onCompleted: root.page.takeBack(card, root)
                    }
                }
            }

            Component {
                id: inside
                Item {
                    NavButton {
                        id: deep
                        readonly property string key: "inside"
                        width: parent.width
                        height: Look.px(38)
                        y: parent.height - height
                        corner: Look.px(19)
                        text: entry.cells[0]?.name ?? ""
                        suggested: root.page.fieldLive && root.currentKey === key
                        onActiveFocusChanged: if (activeFocus) {
                            root.currentKey = key;
                        }
                        onClicked: root.activated(key, entry.cells[0])
                        contentItem: Row {
                            spacing: Look.px(10)
                            leftPadding: Look.px(12)
                            Glyph {
                                anchors.verticalCenter: parent.verticalCenter
                                symbol: "ng:dolphin"
                                color: deep.selected ? Look.chosenInk : Look.accent
                            }
                            Label {
                                anchors.verticalCenter: parent.verticalCenter
                                width: deep.width - Look.px(50)
                                text: deep.text
                                color: deep.selected ? Look.chosenInk : Look.accent
                            }
                        }
                        Component.onCompleted: root.page.takeBack(deep, root)
                    }
                }
            }
        }
    }

    // (pushed out it goes under the edge, not over the title of the page)
    Item {
        width: parent.width
        height: stuck.height
        clip: view.pushed < 0
        LetterHeading {
            visible: root.letters && view.under
            y: view.pushed + Look.px(2)
            Accessible.ignored: true
            onClicked: root.lettersWanted()
        }
        Label {
            id: stuck
            visible: view.under
            y: view.pushed
            width: parent.width
            height: Look.px(32)
            leftPadding: Look.px(4)
            text: visible ? root.lines.titleOfGroup(view.topGroup) : ""
            font.pixelSize: Look.px(14)
            font.weight: Font.DemiBold
            // (the title in the list is the one that is read out)
            Accessible.ignored: true
        }
    }

    Fade {
        id: fade
        anchors.fill: parent
        cut: view.under ? Math.max(0, stuck.height + view.pushed) : 0
        above: view.under ? Look.px(14) : !root.sticky && view.contentY > 1 ? Look.px(18) : 0
        below: view.contentY < view.contentHeight + view.bottomMargin - view.height - 2 ? Look.px(26) : 0
    }

    Kirigami.WheelHandler {
        target: view
    }
}
