/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

NavButton {
    id: card

    required property var page
    required property RecentFilesModel recent
    required property int index
    required property string name
    required property string when
    required property string program
    required property string folder
    required property string badge
    required property color badgeColour
    required property url picture
    required property string mimeType
    required property url url

    height: Look.px(80)
    corner: Look.px(16)
    raised: true
    hasMenu: true
    text: name
    hint: title.truncated ? name : ""
    inner: link
    Accessible.description: details.text
    onClicked: {
        page.close();
        recent.open(index);
    }
    onMenuWanted: page.openFileMenu(recent, index, name, card)

    contentItem: Item {
        Thumb {
            id: thumb
            x: Look.px(9)
            y: Look.px(9)
            source: card.picture
            mimeType: card.mimeType
            badge: card.badge
            badgeColour: card.badgeColour
        }
        Label {
            id: title
            anchors.left: thumb.right
            anchors.leftMargin: Look.px(12)
            anchors.right: parent.right
            anchors.rightMargin: Look.px(10)
            y: Look.px(10)
            text: card.name
            font.weight: Font.DemiBold
            elide: Text.ElideMiddle
        }
        Label {
            id: details
            anchors.left: title.left
            anchors.right: title.right
            y: Look.px(28)
            small: true
            color: card.selected ? Look.ink : Look.soft
            text: card.program.length > 0 ? card.when + " · " + card.program : card.when
        }
    }

    TextLink {
        id: link
        owner: card
        x: Look.px(103)
        y: parent.height - height - Look.px(7)
        width: Math.min(implicitWidth, parent.width - x - Look.px(8))
        height: Look.px(23)
        leftPadding: Look.px(6)
        font.pixelSize: Look.px(12)
        symbol: "ng:showin"
        text: card.folder
        hint: Words.t("Show in the folder", "Mostra nella cartella")
        onClicked: {
            card.page.close();
            card.recent.showInFolder(card.index);
        }
    }

    DragOut {
        page: card.page
        url: card.url
        icon: thumb.iconName
    }
}
