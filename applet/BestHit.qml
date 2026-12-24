/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// What Enter opens, larger than the rest. Of a sum, the result.

import QtQuick
import QtQuick.Layouts

NavButton {
    id: best

    required property var lines
    required property var cell
    readonly property string key: cell.key ?? ""
    readonly property bool file: cell.kind === "files"
    readonly property bool answer: cell.kind === "answers"
    readonly property bool program: (cell.id ?? "").length > 0
    readonly property var search: lines.search

    corner: Look.px(22)
    text: cell.name ?? ""
    glass: true
    Accessible.description: cell.subtitle ?? ""
    hint: title.truncated ? text : ""
    hasMenu: program || file
    held: program && lines.page.menuOf === cell.id
    suggested: lines.page.fieldLive && lines.currentKey === key
    inner: second.visible ? second : null
    innerFirst: true
    onActiveFocusChanged: if (activeFocus) {
        lines.currentKey = key;
    }
    onClicked: lines.activated(key, cell)
    onMenuWanted: lines.menuWanted(cell, best)
    Component.onCompleted: lines.page.takeBack(best, lines)

    contentItem: RowLayout {
        spacing: Look.px(13)

        Loader {
            Layout.leftMargin: Look.px(13)
            sourceComponent: best.file ? thumb : tile
            Component {
                id: tile
                Tile {
                    size: 46
                    corner: 14
                    glyph: 25
                    icon: best.answer ? "accessories-calculator" : best.cell.icon ?? ""
                    tint: best.cell.tint ?? Look.first
                }
            }
            Component {
                id: thumb
                Thumb {
                    implicitWidth: Look.px(66)
                    implicitHeight: Look.px(47)
                    small: true
                    source: best.cell.picture ?? ""
                    mimeType: best.cell.mimeType ?? ""
                    badge: best.cell.badge ?? ""
                    badgeColour: best.cell.badgeColour ?? Look.soft
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            Label {
                visible: best.answer
                Layout.fillWidth: true
                color: Look.ink
                text: best.search.text.trim().replace(/=$/, "") + " ="
            }
            Label {
                id: title
                Layout.fillWidth: true
                text: best.answer ? best.text : best.search.mark(best.text, best.search.text, best.selected ? Look.ink : Look.accent, best.selected)
                textFormat: best.answer ? Text.PlainText : Text.StyledText
                font.pixelSize: Look.px(best.answer ? 26 : 16)
                font.weight: Font.DemiBold
            }
            Label {
                Layout.fillWidth: true
                visible: !best.answer && text.length > 0
                small: true
                font.pixelSize: Look.px(12.5)
                color: best.selected ? Look.ink : Look.soft
                text: best.search.mark(best.cell.subtitle ?? "", best.search.text, best.selected ? Look.ink : Look.accent, best.selected)
                textFormat: Text.StyledText
            }
        }
        // (what a press anywhere on the card does: not a button of its own)
        Rectangle {
            Layout.preferredHeight: Look.px(32)
            Layout.preferredWidth: Math.ceil(go.implicitWidth)
            Layout.rightMargin: Look.px(second.visible ? 7 : 13)
            radius: height / 2
            color: Look.control
            border.width: 1
            border.color: best.selected ? Qt.alpha(Look.accent, 0.5) : Look.rim
            // (bright only while Enter opens it)
            gradient: best.selected ? bright : null
            Gradient {
                id: bright
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0
                    color: Look.dark ? Qt.hsla(Look.hue, Look.strength, 0.44, 1) : Qt.hsla(Look.hue, Look.strength, 0.75, 1)
                }
                GradientStop {
                    position: 1
                    color: Look.dark ? Qt.hsla((Look.hue + 0.12) % 1, Look.strength * 0.6, 0.48, 1) : Qt.hsla((Look.hue + 0.12) % 1, Look.strength, 0.8, 1)
                }
            }
            RowLayout {
                id: go
                height: parent.height
                spacing: Look.px(9)
                Label {
                    Layout.leftMargin: Look.px(15)
                    Layout.rightMargin: best.selected ? 0 : Look.px(15)
                    text: best.answer ? Words.t("Copy", "Copia") : Words.t("Open", "Apri")
                    font.weight: Font.DemiBold
                }
                Rectangle {
                    visible: best.selected
                    Layout.rightMargin: Look.px(6)
                    implicitWidth: Math.ceil(enter.implicitWidth) + Look.px(14)
                    implicitHeight: Look.px(18)
                    radius: height / 2
                    color: Look.keyGround
                    Label {
                        id: enter
                        anchors.centerIn: parent
                        text: Words.t("Enter", "Invio")
                        font.pixelSize: Look.px(11)
                    }
                }
            }
        }
        Item {
            visible: second.visible
            Layout.preferredWidth: second.width
            Layout.rightMargin: Look.px(13)
        }
    }

    Pill {
        id: second
        // (asked again when the last files arrive)
        readonly property bool files: best.program && best.lines.page.engine.recent.total > 0 && best.lines.page.engine.recent.has(best.cell.id)
        readonly property var act: (best.cell.actions ?? [])[0] ?? null
        owner: best
        visible: best.program || act !== null
        anchors.right: parent.right
        anchors.rightMargin: Look.px(13)
        anchors.verticalCenter: parent.verticalCenter
        size: 32
        symbol: best.program ? files ? "ng:clock" : "ng:more" : best.file ? "ng:showin" : act?.icon ?? ""
        text: best.program ? files ? Words.t("Recent files", "File recenti") : Words.t("More", "Altro") : best.file ? Words.t("In the folder", "Nella cartella") : act?.text ?? ""
        onClicked: best.program ? best.menuWanted() : best.lines.toolWanted(best.cell)
    }
}
