/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// How the programs are arranged, at the head of their list: in groups, or by name. Kept in the settings of the widget.

import QtQuick
import org.kde.plasma.plasmoid

Rectangle {
    id: order

    required property MenuEngine engine
    readonly property bool navArea: true
    // Where Tab comes in: on the one that is chosen, not always on the first
    readonly property Item entrance: engine.programs.byName ? letters : groups

    implicitWidth: both.implicitWidth + Look.px(4)
    implicitHeight: both.implicitHeight + Look.px(4)
    radius: height / 2
    color: Look.keyGround
    border.width: 1
    border.color: Look.line
    Accessible.role: Accessible.Grouping
    Accessible.name: Words.t("Arrange the programs", "Disponi i programmi")

    Row {
        id: both
        anchors.centerIn: parent

        Choice {
            id: groups
            text: Words.t("Categories", "Categorie")
            on: !order.engine.programs.byName
            onClicked: Plasmoid.configuration.byName = false
        }
        Choice {
            id: letters
            text: "A-Z"
            on: order.engine.programs.byName
            Accessible.name: Words.t("By name, A to Z", "Per nome, dalla A alla Z")
            onClicked: Plasmoid.configuration.byName = true
        }
    }

    component Choice: Pill {
        choice: true
        size: 22
        raised: false
        font.pixelSize: Look.px(12)
    }
}
