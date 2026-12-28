/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

Item {
    id: all

    required property var page
    required property MenuEngine engine
    readonly property string group: jumped.length > 0 ? jumped : list.topGroup
    // The group asked for, or the one the arrows are in: near the end it cannot come to the top, and is still the one meant
    property string jumped
    property alias list: list

    function goToGroup(group: string, glides: bool) {
        const lines = engine.programs.lines;
        if (group === "tecnici") {
            engine.programs.technicalOpen = true;
        }
        jumped = group;
        list.currentKey = lines.firstKeyOf(group);
        list.glideTo(lines.rowOfGroup(group), glides);
    }

    // After a program has been moved: its group may be gone
    function checkGroup() {
        if (engine.programs.lines.rowOfGroup(jumped) < 0) {
            jumped = "";
        }
    }

    // Arranged in the other way: from the top
    Connections {
        target: all.engine.programs
        function onByNameChanged() {
            // (the letters to go to are gone, and "Move to…" comes or goes)
            all.page.closePop();
            list.currentKey = list.lines.firstKey();
            list.glideTo(0, false);
            all.jumped = "";
        }
    }

    LetterPicker {
        id: picker
        parent: all.page
        page: all.page
        over: all
    }

    RowLayout {
        id: title
        y: 0
        width: parent.width
        height: Look.px(30)
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: Look.px(4)
            text: Words.t("All programs", "Tutti i programmi")
            font.pixelSize: Look.px(15)
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
            Accessible.name: text
        }
        OrderSwitch {
            Layout.rightMargin: Look.px(8)
            engine: all.engine
        }
        Label {
            Layout.rightMargin: Look.px(4)
            small: true
            text: Look.programs(all.engine.programs.total)
        }
    }

    LinesView {
        id: list
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: title.bottom
        anchors.topMargin: Look.px(2)
        anchors.bottom: parent.bottom
        page: all.page
        lines: all.engine.programs.lines
        sticky: true
        letters: all.engine.programs.byName
        onLettersWanted: all.page.openPop(picker)
        currentKey: all.engine.programs.lines.firstKey()
        onActivated: (key, cell) => {
            if (key === "technical") {
                all.engine.programs.technicalOpen = !all.engine.programs.technicalOpen;
                if (all.engine.programs.technicalOpen) {
                    // (they open under the last line: brought up, or nothing would seem to happen)
                    all.jumped = "tecnici";
                    list.glideTo(lines.rowOfGroup("tecnici"));
                }
            } else {
                all.page.launch(cell.id);
            }
        }
        onMenuWanted: (cell, item) => all.page.openMenu(cell.id, item)
        onToolWanted: cell => all.engine.programs.toggleChildren(cell.id)
        onCurrentKeyChanged: if (!all.page.fieldLive) {
            all.jumped = lines.groupAt(lines.rowOf(currentKey));
        }
        // (the first arrow from the search field: it still had the keyboard when the key changed, and a letter with one program
        // is left at once)
        onWent: key => all.jumped = lines.groupAt(lines.rowOf(key))

        Connections {
            target: list.view
            function onMovementStarted() {
                all.jumped = "";
            }
        }
        WheelHandler {
            // (only told: the list scrolls by itself)
            blocking: false
            onWheel: all.jumped = ""
        }

        Binding {
            target: all.engine.programs
            property: "columns"
            value: list.width < Look.px(420) ? 1 : 2
            when: list.width > 0
        }
    }
}
