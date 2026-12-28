/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// One thing in a list: a program, a file, a folder, a page of the settings.

import QtQuick
import QtQuick.Layouts

NavButton {
    id: line

    required property var lines
    required property var cell
    property bool child: false
    readonly property string key: cell.key ?? ""
    readonly property bool file: cell.kind === "files"
    readonly property bool parentOfSome: (cell.children ?? []).length > 0
    readonly property var search: lines.search

    function marked(text) {
        return search ? search.mark(text, search.text, selected ? Look.chosenInk : Look.accent, selected) : text;
    }

    corner: Look.px(14)
    text: cell.name ?? ""
    Accessible.description: cell.subtitle ?? ""
    hint: title.truncated || note.truncated ? text + (note.text.length > 0 ? "\n" + cell.subtitle : "") : ""
    hasMenu: (cell.id ?? "").length > 0 || file
    held: (cell.id ?? "").length > 0 && lines.page.menuOf === cell.id
    suggested: lines.page.fieldLive && lines.currentKey === key
    inner: tool.item as Item
    innerFirst: parentOfSome
    onActiveFocusChanged: if (activeFocus) {
        lines.currentKey = key;
    }
    onClicked: lines.activated(key, cell)
    onMenuWanted: lines.menuWanted(cell, line)
    Component.onCompleted: lines.page.takeBack(line, lines)

    contentItem: RowLayout {
        spacing: Look.px(line.child ? 10 : 11)

        Loader {
            Layout.leftMargin: Look.px(8)
            sourceComponent: line.file ? thumb : tile

            Component {
                id: tile
                Tile {
                    size: line.child ? 26 : 34
                    icon: line.cell.icon ?? ""
                    tint: line.child ? "#66718c" : line.cell.tint ?? Look.first
                }
            }
            Component {
                id: thumb
                Thumb {
                    small: true
                    source: line.cell.picture ?? ""
                    mimeType: line.cell.mimeType ?? ""
                    badge: line.cell.badge ?? ""
                    badgeColour: line.cell.badgeColour ?? Look.soft
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: Number.POSITIVE_INFINITY
            Layout.rightMargin: Look.px(tool.active ? 42 : 8)
            spacing: 0
            RowLayout {
                spacing: Look.px(7)
                Label {
                    id: title
                    Layout.fillWidth: !news.visible
                    Layout.maximumWidth: Math.ceil(implicitWidth)
                    text: line.marked(line.text)
                    color: line.letters
                    textFormat: line.search ? Text.StyledText : Text.PlainText
                    font.weight: line.child ? Font.Normal : Font.DemiBold
                }
                Rectangle {
                    id: news
                    visible: line.cell.isNew ?? false
                    implicitWidth: Math.ceil(word.implicitWidth) + Look.px(14)
                    implicitHeight: Look.px(17)
                    radius: height / 2
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0
                            color: Qt.lighter(Look.first, 1.3)
                        }
                        GradientStop {
                            position: 1
                            color: Qt.lighter(Look.second, 1.25)
                        }
                    }
                    Label {
                        id: word
                        anchors.centerIn: parent
                        text: Words.t("New", "Nuova")
                        color: "#10203a"
                        font.pixelSize: Look.px(11)
                        font.weight: Font.DemiBold
                    }
                }
            }
            Label {
                id: note
                Layout.fillWidth: true
                visible: text.length > 0
                small: true
                color: line.selected ? Look.chosenInk : Look.soft
                text: line.child ? Words.t("KDE's original", "Originale di KDE") : line.marked(line.cell.subtitle ?? "")
                textFormat: line.search ? Text.StyledText : Text.PlainText
            }
        }
    }

    Loader {
        id: tool
        active: line.file || line.parentOfSome
        anchors.right: parent.right
        anchors.rightMargin: Look.px(8)
        anchors.verticalCenter: parent.verticalCenter
        sourceComponent: IconButton {
            owner: line
            raised: line.parentOfSome
            lined: false
            glyph: line.file ? 16 : 13
            symbol: line.file ? "ng:showin" : line.cell.open ? "ng:up" : "ng:down"
            ink: line.file && !line.selected ? Look.accent : line.letters
            text: line.file ? Words.t("Show in the folder", "Mostra nella cartella") : Words.t("Show KDE's original too", "Mostra anche l'originale di KDE")
            onClicked: line.lines.toolWanted(line.cell)
        }
    }

    DragOut {
        page: line.lines.page
        url: line.cell.path ? "file://" + line.cell.path.split("/").map(encodeURIComponent).join("/") : line.cell.url ?? ""
        icon: typeof line.cell.icon === "string" ? line.cell.icon : ""
    }
}
