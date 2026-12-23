/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The menu of one program: its last files, what it can do, what can be done with it. "Move to…" turns the card over: the
// groups are on the other side.

import QtQuick
import QtQuick.Layouts

PopCard {
    id: card

    readonly property var menu: page.engine.programMenu
    readonly property bool hasFiles: page.engine.recentFilesAllowed && menu.files.count > 0

    // The list of the groups is shown
    property bool choosing: false

    width: Look.px(319)
    title: choosing ? Words.t("Move %1 to", "Sposta %1 in").arg(menu.name) : menu.name
    onOpenChanged: if (open) {
        choosing = false;
    }

    function turn(over: bool) {
        choosing = over;
        settle();
        page.focusFirst(card, over ? places.present : moveRow);
    }

    // Escape and the left arrow, asked by the page. False: there is nothing to go back to
    function stepBack(): bool {
        if (!choosing) {
            return false;
        }
        turn(false);
        return true;
    }

    property Item moveRow: null

    RowLayout {
        visible: !card.choosing
        width: parent.width
        height: Look.px(32)
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: Look.px(9)
            text: card.hasFiles ? Words.t("Recent files of %1", "File recenti di %1").arg(card.menu.name) : card.menu.name
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
            Accessible.name: text
        }
        TextLink {
            visible: card.hasFiles && card.menu.files.total > card.menu.files.count
            text: Words.t("Show all", "Vedi tutti")
            onClicked: card.page.showFilesOf(card.menu.program)
        }
    }

    Repeater {
        model: card.hasFiles ? card.menu.files : null
        NavButton {
            id: file
            visible: !card.choosing

            Component.onCompleted: if (index === 0) {
                card.first = file;
            }

            required property int index
            required property string name
            required property string when
            required property string folder
            required property string badge
            required property color badgeColour
            required property url picture
            required property string mimeType

            width: parent.width
            height: Look.px(46)
            corner: Look.px(14)
            text: name
            hint: title.truncated ? name : ""
            inner: show
            Accessible.role: Accessible.MenuItem
            Accessible.description: note.text
            onClicked: {
                card.menu.files.open(index);
                card.page.close();
            }

            contentItem: Item {
                Thumb {
                    id: thumb
                    x: Look.px(8)
                    anchors.verticalCenter: parent.verticalCenter
                    small: true
                    source: file.picture
                    mimeType: file.mimeType
                    badge: file.badge
                    badgeColour: file.badgeColour
                }
                Column {
                    anchors.left: thumb.right
                    anchors.leftMargin: Look.px(11)
                    anchors.right: parent.right
                    anchors.rightMargin: Look.px(42)
                    anchors.verticalCenter: parent.verticalCenter
                    Label {
                        id: title
                        width: parent.width
                        text: file.name
                        elide: Text.ElideMiddle
                        font.weight: Font.DemiBold
                    }
                    Label {
                        id: note
                        width: parent.width
                        small: true
                        color: file.selected ? Look.ink : Look.soft
                        text: file.folder.length > 0 ? file.when + " · " + file.folder : file.when
                    }
                }
            }

            IconButton {
                id: show
                owner: file
                anchors.right: parent.right
                anchors.rightMargin: Look.px(8)
                anchors.verticalCenter: parent.verticalCenter
                symbol: "ng:showin"
                ink: file.selected ? Look.ink : Look.accent
                text: Words.t("Show in the folder", "Mostra nella cartella")
                onClicked: {
                    card.menu.files.showInFolder(file.index);
                    card.page.close();
                }
            }
        }
    }

    PopLine {
        visible: card.hasFiles && !card.choosing
    }

    Repeater {
        model: card.menu.actions
        PopRow {
            required property var modelData
            visible: !card.choosing
            text: modelData.text
            symbol: modelData.icon || "ng:next"
            onClicked: card.page.runInMenu(modelData.id)
        }
    }

    PopLine {
        visible: card.menu.actions.length > 0 && !card.choosing
    }

    Repeater {
        model: card.menu.management
        PopRow {
            required property var modelData
            readonly property bool more: modelData.id === "move"
            visible: !card.choosing
            text: modelData.text
            symbol: modelData.icon
            opensMore: more
            Component.onCompleted: if (more) {
                card.moveRow = this;
            }
            onClicked: if (more) {
                card.turn(true);
            } else {
                card.page.runInMenu(modelData.id);
            }
        }
    }

    // The other side ---------------------------------------------------------------------------------------------------

    RowLayout {
        visible: card.choosing
        width: parent.width
        height: Look.px(34)
        spacing: Look.px(5)
        IconButton {
            Layout.leftMargin: Look.px(3)
            symbol: "ng:back"
            text: Words.t("Back", "Indietro")
            onClicked: card.turn(false)
        }
        Label {
            Layout.fillWidth: true
            Layout.rightMargin: Look.px(9)
            text: card.title
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
            Accessible.name: text
        }
    }

    Repeater {
        id: places
        property Item present: null
        model: card.choosing ? card.menu.groups : []
        PopRow {
            id: place
            required property var modelData
            height: Look.px(33)
            text: modelData.text
            symbol: modelData.icon
            tint: modelData.tint
            tailSymbol: modelData.here ? "ng:tick" : ""
            emphasis: modelData.here
            Accessible.role: Accessible.RadioButton
            checkable: true
            checked: modelData.here
            Component.onCompleted: if (modelData.here) {
                places.present = place;
            }
            onClicked: if (modelData.here) {
                card.page.closePop();
            } else {
                card.page.moveInMenu(modelData.id);
            }
        }
    }

    PopLine {
        visible: card.choosing && card.menu.moved
    }
    PopRow {
        visible: card.choosing && card.menu.moved
        text: Words.t("Back to its usual group", "Rimetti dove stava")
        symbol: "ng:undo"
        amongTiles: true
        onClicked: card.page.moveInMenu("moveBack")
    }
}
