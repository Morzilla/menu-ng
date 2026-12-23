/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

Item {
    id: found

    required property var page
    required property MenuEngine engine
    readonly property SearchModel search: engine.search
    property alias list: list

    readonly property bool empty: !search.running && search.text.length > 0 && search.kind === "all" && !search.lines.contains(search.best.key ?? "-")

    // What Enter opens: the best hit; without one the search inside the files, and never the web by surprise
    function start(): string {
        const best = search.best.key ?? "";
        return best.length > 0 && search.lines.contains(best) ? best : search.kind === "all" ? "inside" : search.lines.firstKey();
    }

    // Enter in the field. True: close the menu
    function enter(): bool {
        const best = search.best.key ?? "";
        if (search.running && best.length === 0 || best.length > 0 && best === list.currentKey) {
            return search.runBest();
        }
        return search.run(list.currentKey);
    }

    Component.onCompleted: list.currentKey = start()

    // From here on nothing changes place under the selection
    Binding {
        target: found.search
        property: "held"
        value: true
        when: !found.page.fieldLive
        restoreMode: Binding.RestoreNone
    }
    Binding {
        target: found.search
        property: "columns"
        value: list.width < Look.px(420) ? 1 : 2
        when: list.width > 0
    }
    Connections {
        target: found.search
        function onNoBest() {
            if (found.search.run(list.currentKey)) {
                found.page.close();
            }
        }
        function onTextChanged() {
            list.view.positionViewAtBeginning();
        }
        function onChanged() {
            // The selection waits on the best hit until the arrows take it elsewhere
            if (found.page.fieldLive || !found.search.lines.contains(list.currentKey)) {
                list.currentKey = found.start();
            }
        }
    }

    Flickable {
        id: pills
        property bool navArea: true
        function reveal(item: Item) {
            contentX = Math.max(0, Math.min(item.x - Look.px(20), contentWidth - width));
        }
        y: Look.px(12)
        width: parent.width
        height: Look.px(30)
        contentWidth: kinds.width
        interactive: contentWidth > width
        boundsBehavior: Flickable.StopAtBounds
        clip: interactive

        Row {
            id: kinds
            spacing: Look.px(6)
            Accessible.role: Accessible.Grouping
            Accessible.name: Words.t("Show", "Mostra")
            Repeater {
                // (kept by name: a number that changes must not take the pill away from under the keyboard)
                model: found.search.kinds.length
                Pill {
                    required property int index
                    readonly property var one: found.search.kinds[index] ?? {}
                    text: one.title ?? ""
                    number: one.total ?? ""
                    choice: true
                    on: found.search.kind === one.kind
                    onClicked: found.search.kind = one.kind
                }
            }
        }
    }

    LinesView {
        id: list
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: nothing.visible ? nothing.bottom : pills.bottom
        anchors.topMargin: Look.px(11)
        anchors.bottom: parent.bottom
        page: found.page
        lines: found.search.lines
        search: found.search
        onActivated: key => {
            if (found.search.run(key)) {
                found.page.close();
            }
        }
        onMenuWanted: (cell, item) => {
            if (cell.id) {
                found.page.openMenu(cell.id, item);
            } else {
                found.page.openFoundMenu(cell, item);
            }
        }
        onToolWanted: cell => {
            if (found.search.runAction(cell.key, cell.actions[0].id)) {
                found.page.close();
            }
        }
        onMoreWanted: group => found.search.kind = group
    }

    Label {
        id: nothing
        visible: found.empty
        x: Look.px(8)
        y: pills.y + pills.height + Look.px(12)
        width: parent.width - 2 * x
        wrapMode: Text.Wrap
        maximumLineCount: 3
        text: Words.t("Nothing on this computer for “%1”.", "Niente in questo computer per «%1».").arg(found.search.text)
        Accessible.role: Accessible.AlertMessage
        Accessible.name: text
    }
}
