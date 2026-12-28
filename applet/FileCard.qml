/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// One of the last files: `big`, a cover with the name on its picture; else a small tray with the picture beside the name.

import QtQuick
import QtQuick.Effects

NavButton {
    id: card

    required property var page
    required property RecentFilesModel recent
    required property int index
    required property string name
    required property string when
    required property string program
    required property string folder
    required property color badgeColour
    required property url picture
    required property string mimeType
    required property url url
    property bool big: false
    readonly property string details: program.length > 0 ? when + " · " + program : when

    corner: Look.px(big ? 24 : 20)
    glass: !big
    hasMenu: true
    text: name
    hint: face.item?.cut ? name : ""
    inner: folderButton.item as Item
    // (on a cover the folder comes before the files beside it: once there one does not come back)
    innerFirst: big
    held: page.fileMenuOf === url.toString() && url.toString().length > 0
    Accessible.description: details
    onClicked: {
        page.close();
        recent.open(index);
    }
    onMenuWanted: page.openFileMenu(recent, index, name, card)

    contentItem: Item {
        Loader {
            id: face
            anchors.fill: parent
            sourceComponent: card.big ? cover : tray
        }
    }

    Component {
        id: cover

        Item {
            id: sheet
            readonly property bool cut: title.truncated
            readonly property string iconName: picture.iconName
            // (a short cover: the page in it must still be seen over the name)
            readonly property bool low: height < Look.px(210)

            RectangularShadow {
                anchors.fill: picture
                anchors.margins: Look.px(12)
                offset.y: Look.px(16)
                radius: Look.px(24)
                blur: Look.px(30)
                color: Look.drop
            }
            FileCover {
                id: picture
                anchors.fill: parent
                radius: card.corner
                zoom: Look.zoom
                source: card.picture
                mimeType: card.mimeType
                first: Look.coverFirst
                middle: Look.coverMiddle
                last: Look.coverLast
                light: Look.coverLight
                shade: Look.coverShade
                shadeHeight: sheet.low ? 120 : 150
            }
            // With no picture of its own, what kind of file it is
            Tile {
                visible: !picture.ready && picture.settled
                anchors.horizontalCenter: parent.horizontalCenter
                y: Math.round((parent.height - Look.px(sheet.low ? 58 : 76) - height) / 2)
                size: sheet.low ? 72 : 104
                glyph: size
                bare: true
                // (the letters in the one of a PDF run into each other at this size: a plain page, the name says the rest)
                icon: picture.iconName.includes("pdf") ? "ng:doc" : picture.iconName
            }
            Label {
                id: title
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: Look.px(18)
                anchors.rightMargin: Look.px(18)
                anchors.bottom: note.top
                height: Look.px(26)
                text: card.name
                color: "white"
                elide: Text.ElideMiddle
                font.pixelSize: Look.px(19)
                font.weight: Font.DemiBold
                font.letterSpacing: -0.2
            }
            Label {
                id: note
                anchors.left: title.left
                anchors.right: title.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: Look.px(15)
                height: Look.px(20)
                text: card.details
                color: Look.coverText
                font.pixelSize: Look.px(12.5)
            }
            Rectangle {
                anchors.fill: parent
                radius: card.corner
                color: card.pointed ? Qt.rgba(1, 1, 1, 0.07) : "transparent"
                border.width: card.selected ? Math.max(2, Look.px(2)) : 0
                border.color: Qt.rgba(1, 1, 1, 0.92)
            }
        }
    }

    Component {
        id: tray

        Item {
            readonly property bool cut: title.truncated
            readonly property string iconName: thumb.iconName
            readonly property real edge: Look.px(7)

            Thumb {
                id: thumb
                x: parent.edge
                y: parent.edge
                width: Math.round(Math.min(height * 1.15, Math.max(height, parent.width * 0.4), parent.width * 0.42, Math.max(Look.px(76), height)))
                height: parent.height - 2 * y
                corner: Look.px(14)
                source: card.picture
                mimeType: card.mimeType
                badgeColour: card.badgeColour
            }
            Label {
                id: title
                anchors.left: thumb.right
                anchors.leftMargin: Look.px(11)
                anchors.right: parent.right
                anchors.rightMargin: Look.px(12)
                y: Look.px(9) + Math.round((parent.height - Look.px(80)) / 5)
                height: Look.px(18)
                text: card.name
                color: card.letters
                font.weight: Font.DemiBold
                // (the end stays too: it says what kind of file it is)
                elide: Text.ElideMiddle
            }
            Label {
                anchors.left: title.left
                anchors.right: title.right
                anchors.top: title.bottom
                height: Look.px(17)
                small: true
                color: card.selected ? Look.chosenInk : Look.soft
                text: card.details
            }
        }
    }

    Loader {
        id: folderButton
        readonly property real textStart: Math.round((face.item as Item)?.children[0]?.width ?? 0) + Look.px(11)
        x: card.big ? parent.width - width - Look.px(12) : textStart
        y: card.big ? Look.px(12) : parent.height - height - Look.px(7) - Math.round((parent.height - Look.px(80)) / 8)
        width: item ? Math.min(item.implicitWidth, card.big ? parent.width - Look.px(24) : parent.width - textStart - Look.px(8)) : 0
        sourceComponent: card.big ? chip : link
    }

    Component {
        id: link
        TextLink {
            owner: card
            implicitHeight: Look.px(23)
            leftPadding: Look.px(7)
            font.pixelSize: Look.px(12)
            symbol: "ng:showin"
            text: card.folder
            hint: Words.t("Show in the folder", "Mostra nella cartella")
            onClicked: card.show()
        }
    }
    Component {
        id: chip
        TextLink {
            id: badge
            owner: card
            leftPadding: Look.px(9)
            rightPadding: Look.px(12)
            font.pixelSize: Look.px(12)
            symbol: "ng:showin"
            ink: "white"
            text: card.folder
            hint: Words.t("Show in the folder", "Mostra nella cartella")
            onClicked: card.show()
            background: Rectangle {
                radius: height / 2
                color: badge.pointed || badge.selected ? Qt.tint(Look.coverChip, Qt.rgba(1, 1, 1, 0.12)) : Look.coverChip
                border.width: badge.activeFocus ? 2 : 1
                border.color: Qt.rgba(1, 1, 1, badge.activeFocus ? 0.92 : 0.24)
            }
        }
    }

    function show() {
        page.close();
        recent.showInFolder(index);
    }

    DragOut {
        page: card.page
        url: card.url
        icon: face.item?.iconName ?? ""
    }
}
