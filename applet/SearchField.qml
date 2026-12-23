/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

Item {
    id: field

    property alias text: input.text
    readonly property bool live: input.activeFocus
    readonly property alias input: input

    signal keyPressed(var event)

    function take() {
        input.forceActiveFocus(Qt.OtherFocusReason);
    }

    implicitHeight: Look.px(44)

    Rectangle {
        anchors.fill: parent
        anchors.margins: -Look.px(3)
        visible: field.live
        radius: height / 2
        color: "transparent"
        border.width: Look.px(3)
        border.color: Look.ring
    }

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Look.control
        border.width: 1
        border.color: field.live ? Look.accent : Look.line
    }

    Glyph {
        id: lens
        anchors.verticalCenter: parent.verticalCenter
        x: Look.px(16)
        size: 17
        symbol: "ng:find"
        fallback: "edit-find"
    }

    TextInput {
        id: input
        anchors.left: lens.right
        anchors.leftMargin: Look.px(11)
        anchors.right: wipe.visible ? wipe.left : parent.right
        anchors.rightMargin: Look.px(8)
        anchors.verticalCenter: parent.verticalCenter
        height: Look.px(38)
        verticalAlignment: TextInput.AlignVCenter
        focus: true
        clip: true
        // (as much as the engine looks at)
        maximumLength: 300
        color: Look.ink
        selectionColor: Look.first
        selectedTextColor: "white"
        selectByMouse: true
        font.family: Look.family
        font.pixelSize: Look.px(14)
        renderType: Screen.devicePixelRatio % 1 === 0 ? TextInput.NativeRendering : TextInput.QtRendering
        inputMethodHints: Qt.ImhNoPredictiveText

        Accessible.role: Accessible.EditableText
        Accessible.name: Words.t("Search", "Cerca")
        Accessible.description: placeholder.text
        Accessible.searchEdit: true

        Keys.onPressed: event => field.keyPressed(event)

        Label {
            id: placeholder
            anchors.fill: parent
            anchors.leftMargin: Look.px(4)
            visible: input.text.length === 0 && input.preeditText.length === 0
            text: Words.t("Search programs, files, settings, or do a sum", "Cerca programmi, file, impostazioni, o fai un conto")
            color: Look.soft
            font.pixelSize: Look.px(14)
            Accessible.ignored: true
        }
    }

    HoverHandler {
        cursorShape: Qt.IBeamCursor
    }
    TapHandler {
        onTapped: field.take()
    }

    IconButton {
        id: wipe
        anchors.right: parent.right
        anchors.rightMargin: Look.px(8)
        anchors.verticalCenter: parent.verticalCenter
        navigable: false
        visible: input.text.length > 0
        symbol: "ng:close"
        glyph: 15
        text: Words.t("Clear the search", "Cancella la ricerca")
        onClicked: {
            input.clear();
            field.take();
        }
    }
}
